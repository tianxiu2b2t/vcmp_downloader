// vcmpbot - headless VC:MP 0.4.7.x client for listening and downloading server resources.
//
// This tool implements the application-layer handshake and store protocol that the real
// client uses on top of SLikeNet/RakNet:
//   * client -> server JOIN      : 0x35 (version/build fields + StringCompressor-encoded name)
//   * server -> client JOIN      : 0x4B (player id, version, zlib-compressed store file list)
//   * client -> server store req : 0x58 (count, 2 zero bytes, 20-byte SHA1s)
//   * server -> client chat      : 0x6A (rgb + 3 zero bytes + u16be length + text)
//   * server -> client stream    : 0x6E (u32be length + arbitrary bytes, SendClientScriptData)
//   * store file contents arrive through SLikeNet's FileListTransfer plugin.

#include "join.h"
#include "protocol.h"
#include "text.h"

#include <slikenet/BitStream.h>
#include <slikenet/DR_SHA1.h>
#include <slikenet/FileListTransfer.h>
#include <slikenet/FileListTransferCBInterface.h>
#include <slikenet/GetTime.h>
#include <slikenet/MessageIdentifiers.h>
#include <slikenet/peerinterface.h>
#include <slikenet/types.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <thread>
#include <vector>

using namespace SLNet;
using namespace vcmpbot;
namespace fs = std::filesystem;

static volatile sig_atomic_t g_stop = 0;
static void on_signal(int) { g_stop = 1; }

struct Options {
    std::string mode;            // listen | download
    std::string host = "127.0.0.1";
    unsigned short port = 8192;
    std::string name = "vcmpbot";
    std::string password;
    std::string out_dir;
    std::string stream_dir;
    std::string manifest;
    std::string jsonl;
    std::string log_file;
    std::vector<std::string> only;
    double timeout_sec = 300.0;
    double duration_sec = 0.0;
    double reconnect_delay = 5.0;
    size_t max_hex = 128;
    bool force = false;
    bool list_files = false;
    bool spawn = false;
    bool verbose = false;
    bool reconnect = false;
};

static FILE* g_log = nullptr;
static FILE* g_jsonl = nullptr;

static void emit_line(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
    fflush(stdout);
    if (g_log) {
        va_start(ap, fmt);
        vfprintf(g_log, fmt, ap);
        va_end(ap);
        fputc('\n', g_log);
        fflush(g_log);
    }
}

static void emit_json(const std::string& payload) {
    if (!g_jsonl) return;
    fputs(payload.c_str(), g_jsonl);
    fputc('\n', g_jsonl);
    fflush(g_jsonl);
}

static long long epoch_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

static std::string json_string(const std::string& raw) {
    return "\"" + json_escape(to_utf8_lossy(raw)) + "\"";
}

static bool glob_match(const std::string& pattern, const std::string& text) {
    size_t pi = 0, ti = 0, star = std::string::npos, match = 0;
    while (ti < text.size()) {
        if (pi < pattern.size() && (pattern[pi] == '?' || pattern[pi] == text[ti])) {
            ++pi; ++ti;
        } else if (pi < pattern.size() && pattern[pi] == '*') {
            star = pi++; match = ti;
        } else if (star != std::string::npos) {
            pi = star + 1; ti = ++match;
        } else {
            return false;
        }
    }
    while (pi < pattern.size() && pattern[pi] == '*') ++pi;
    return pi == pattern.size();
}

// Rejects absolute paths, drive letters and ".." components.
static bool normalize_rel(const std::string& in, std::string& out) {
    if (in.empty() || in.find('\0') != std::string::npos) return false;
    std::string s = in;
    for (char& c : s) if (c == '\\') c = '/';
    if (s[0] == '/') return false;
    if (s.size() >= 2 && s[1] == ':') return false;
    std::string result;
    size_t start = 0;
    while (start <= s.size()) {
        size_t pos = s.find('/', start);
        std::string seg = (pos == std::string::npos) ? s.substr(start) : s.substr(start, pos - start);
        if (!seg.empty() && seg != ".") {
            if (seg == "..") return false;
            if (!result.empty()) result += '/';
            result += seg;
        }
        if (pos == std::string::npos) break;
        start = pos + 1;
    }
    if (result.empty()) return false;
    out = result;
    return true;
}

static bool sha1_of_bytes(const unsigned char* data, size_t len, uint8_t out[20]) {
    CSHA1 sha;
    sha.Reset();
    size_t off = 0;
    while (off < len) {
        size_t chunk = std::min<size_t>(len - off, 65536);
        sha.Update(data + off, (UINT_32)chunk);
        off += chunk;
    }
    sha.Final();
    return sha.GetHash(out);
}

static bool sha1_of_file(const fs::path& path, uint8_t out[20], uint64_t* size_out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    CSHA1 sha;
    sha.Reset();
    char buf[65536];
    uint64_t total = 0;
    while (in) {
        in.read(buf, sizeof(buf));
        std::streamsize n = in.gcount();
        if (n <= 0) break;
        sha.Update((const UINT_8*)buf, (UINT_32)n);
        total += (uint64_t)n;
    }
    sha.Final();
    if (!sha.GetHash(out)) return false;
    if (size_out) *size_out = total;
    return true;
}

static bool equal_sha1(const uint8_t* a, const uint8_t* b) {
    return std::memcmp(a, b, 20) == 0;
}

struct Session : public FileListTransferCBInterface {
    const Options& opt;
    RakPeerInterface* peer = nullptr;
    FileListTransfer* flt = nullptr;
    SystemAddress server;

    JoinInfo join;
    std::map<std::string, StoreFile> expected;   // normalized name -> entry
    std::vector<StoreFile> pending;              // selected files to request, normalized names
    std::vector<StoreFile> selected;             // all files matching --only (for final verification)
    size_t pending_pos = 0;
    size_t batch_requested = 0;
    std::atomic<size_t> batch_received{0};
    std::atomic<size_t> total_requested{0};
    std::atomic<size_t> files_done{0};
    std::atomic<size_t> files_skipped{0};
    std::atomic<size_t> files_failed{0};

    bool connected = false;
    bool join_sent = false;
    bool joined = false;
    bool store_request_sent = false;
    bool list_only = false;
    bool finished = false;
    std::atomic<bool> batch_done{false};
    bool spawn_class_sent = false;
    bool spawn_requested = false;
    bool spawned = false;
    int spawn_retries = 0;
    int join_retries = 0;
    int stream_seq = 0;

    std::chrono::steady_clock::time_point start;
    std::chrono::steady_clock::time_point last_join_send;
    std::chrono::steady_clock::time_point last_packet;
    std::chrono::steady_clock::time_point finish_at;
    std::chrono::steady_clock::time_point spawn_last_send;

    explicit Session(const Options& o) : opt(o) {
        start = std::chrono::steady_clock::now();
        last_packet = start;
        finish_at = start;
    }

    ~Session() override {}

    bool send_join_packet() {
        std::string err;
        if (!send_join(peer, server, opt.name, err)) {
            emit_line("[error] join: %s", err.c_str());
            return false;
        }
        join_sent = true;
        last_join_send = std::chrono::steady_clock::now();
        return true;
    }

    void send_store_request(const std::vector<StoreFile>& list) {
        BitStream bs;
        bs.Write((MessageID)MSG_STOREFILES_NEEDED);
        if (list.empty()) {
            bs.Write((uint8_t)0);
            bs.Write((uint8_t)0);
            bs.Write((uint8_t)0);
#if !defined(VCMP_OLD_PROTOCOL)
            // 0.4.7.1 real client writes count=0, two zero bytes, then a u16 zero.
            bs.Write((uint16_t)0);
#endif
        } else {
            bs.Write((uint8_t)list.size());
            bs.Write((uint8_t)0);
            bs.Write((uint8_t)0);
            for (const StoreFile& f : list) bs.WriteAlignedBytes(f.sha1.data(), 20);
        }
        peer->Send(&bs, IMMEDIATE_PRIORITY, RELIABLE_ORDERED, 0, server, false);
        store_request_sent = true;
    }

    void send_batch() {
        batch_requested = 0;
        batch_received.store(0);
        batch_done.store(false);
        if (pending_pos >= pending.size()) {
            finished = true;
            finish_at = std::chrono::steady_clock::now() + std::chrono::milliseconds(300);
            return;
        }
        size_t take = std::min<size_t>(255, pending.size() - pending_pos);
        std::vector<StoreFile> batch(pending.begin() + (long)pending_pos, pending.begin() + (long)(pending_pos + take));
        pending_pos += take;
        batch_requested = take;
        total_requested += take;
        // New handler registration per set: returns a fresh setID.
        flt->SetupReceive(this, false, server);
        send_store_request(batch);
        emit_line("[store] requesting %zu file(s) (%zu/%zu)", take, pending_pos, pending.size());
    }

    void handle_join(const Packet* p) {
        std::string err;
        JoinInfo info;
        if (!parse_join(p->data, p->length, info, err)) {
            emit_line("[error] %s", err.c_str());
            finished = true;
            finish_at = std::chrono::steady_clock::now();
            return;
        }
        join = std::move(info);
        expected.clear();
        for (const StoreFile& f : join.files) {
            std::string rel;
            if (normalize_rel(f.name, rel)) {
                StoreFile copy = f;
                copy.name = rel;
                expected[rel] = copy;
            } else {
                emit_line("[warn] refusing unsafe store path %s", escape_for_log(f.name).c_str());
            }
        }
        emit_line("[join] pid=%u host=\"%s\" self=\"%s\" files=%zu storeurl=%s",
                  (unsigned)join.player_id,
                  escape_for_log(to_utf8_lossy(join.hostname)).c_str(),
                  escape_for_log(to_utf8_lossy(join.name)).c_str(),
                  join.files.size(),
                  join.has_store_url ? join.store_url.c_str() : "(none)");
        std::string j = "{\"ts\":" + std::to_string(epoch_ms()) +
                        ",\"type\":\"join\",\"pid\":" + std::to_string((unsigned)join.player_id) +
                        ",\"host\":" + json_string(join.hostname) +
                        ",\"name\":" + json_string(join.name) +
                        ",\"files\":" + std::to_string(join.files.size()) +
                        ",\"storeurl\":" + json_string(join.store_url) + "}";
        emit_json(j);

        if (opt.list_files) {
            for (const StoreFile& f : join.files) {
                if (f.has_size) {
                    emit_line("  %10u  %s  %s", (unsigned)f.size, hex_encode(f.sha1.data(), 20).c_str(),
                              escape_for_log(to_utf8_lossy(f.name)).c_str());
                } else {
                    emit_line("           ?  %s  %s", hex_encode(f.sha1.data(), 20).c_str(),
                              escape_for_log(to_utf8_lossy(f.name)).c_str());
                }
            }
        }
        if (!opt.manifest.empty()) write_manifest();

        joined = true;
        store_request_sent = false;

        if (opt.mode == "download" && !opt.list_files) {
            prepare_download();
            if (pending.empty()) {
                send_store_request({});
                finalize_download();
            } else {
                send_batch();
            }
        } else if (opt.mode == "listen") {
            send_store_request({});
            if (opt.spawn) send_class_request();
        } else {
            // list-only or listen-like inspection
            send_store_request({});
            finished = true;
            finish_at = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
        }
        (void)store_request_sent;
    }

    void prepare_download() {
        pending.clear();
        selected.clear();
        pending_pos = 0;
        total_requested.store(0);
        files_done.store(0);
        files_skipped.store(0);
        files_failed.store(0);
        for (const StoreFile& f : join.files) {
            std::string rel;
            if (!normalize_rel(f.name, rel)) {
                ++files_failed;
                continue;
            }
            if (!opt.only.empty()) {
                bool any = false;
                for (const std::string& pat : opt.only) {
                    if (glob_match(pat, rel)) { any = true; break; }
                }
                if (!any) continue;
            }
            {
                StoreFile sel = f;
                sel.name = rel;
                selected.push_back(sel);
            }
            fs::path local = fs::path(opt.out_dir) / rel;
            bool need = true;
            if (!opt.force && fs::exists(local) && fs::is_regular_file(local)) {
                uint8_t digest[20];
                uint64_t size = 0;
                if (sha1_of_file(local, digest, &size) && equal_sha1(digest, f.sha1.data()) &&
                    (!f.has_size || size == f.size)) {
                    need = false;
                }
            }
            if (need) {
                StoreFile copy = f;
                copy.name = rel;
                pending.push_back(copy);
            } else {
                ++files_skipped;
                emit_line("[skip] %s (sha1 matches)", escape_for_log(rel).c_str());
                emit_json("{\"ts\":" + std::to_string(epoch_ms()) + ",\"type\":\"skip\",\"file\":" + json_string(rel) + "}");
            }
        }
        if (pending.empty()) {
            emit_line("[download] nothing to download (%zu file(s) already up to date)", files_skipped.load());
        }
    }

    bool local_matches(const StoreFile& f) const {
        fs::path local = fs::path(opt.out_dir) / f.name;
        std::error_code ec;
        if (!fs::is_regular_file(local, ec)) return false;
        uint8_t digest[20];
        uint64_t size = 0;
        if (!sha1_of_file(local, digest, &size)) return false;
        if (!equal_sha1(digest, f.sha1.data())) return false;
        if (f.has_size && size != f.size) return false;
        return true;
    }

    // Some servers deduplicate store files by SHA1 and only send one file per
    // hash (e.g. Weapon 0.png / Weapon 1.png with identical content). Fill such
    // missing names from an already verified local copy with the same SHA1.
    bool fill_duplicate(const StoreFile& f) {
        for (const auto& kv : expected) {
            const StoreFile& src = kv.second;
            if (src.name == f.name) continue;
            if (!equal_sha1(src.sha1.data(), f.sha1.data())) continue;
            if (!local_matches(src)) continue;
            fs::path sp = fs::path(opt.out_dir) / src.name;
            fs::path dp = fs::path(opt.out_dir) / f.name;
            std::error_code ec;
            if (dp.has_parent_path()) fs::create_directories(dp.parent_path(), ec);
            fs::path part = dp;
            part += ".part";
            fs::remove(part, ec);
            fs::copy_file(sp, part, fs::copy_options::overwrite_existing, ec);
            if (ec) continue;
            uint8_t digest[20];
            uint64_t size = 0;
            if (!sha1_of_file(part, digest, &size) || !equal_sha1(digest, f.sha1.data()) ||
                (f.has_size && size != f.size)) {
                fs::remove(part, ec);
                continue;
            }
            fs::remove(dp, ec);
            fs::rename(part, dp, ec);
            if (ec) continue;
            emit_line("[dup] %s <- %s (same sha1)", escape_for_log(f.name).c_str(),
                      escape_for_log(src.name).c_str());
            emit_json("{\"ts\":" + std::to_string(epoch_ms()) + ",\"type\":\"dup\",\"file\":" +
                      json_string(f.name) + ",\"source\":" + json_string(src.name) + "}");
            return true;
        }
        return false;
    }

    void finalize_download() {
        size_t verified = 0, filled = 0, failed = 0;
        for (const StoreFile& f : selected) {
            if (local_matches(f)) {
                ++verified;
                continue;
            }
            if (fill_duplicate(f)) {
                ++verified;
                ++filled;
                continue;
            }
            ++failed;
            emit_line("[error] missing or unverified: %s", escape_for_log(f.name).c_str());
            emit_json("{\"ts\":" + std::to_string(epoch_ms()) + ",\"type\":\"file_error\",\"file\":" +
                      json_string(f.name) + "}");
        }
        files_done.store(verified);
        files_failed.store(failed);
        emit_line("[download] done: %zu/%zu verified, %zu skipped at start, %zu filled from duplicate sha1, %zu failed",
                  verified, selected.size(), files_skipped.load(), filled, failed);
        emit_json("{\"ts\":" + std::to_string(epoch_ms()) +
                  ",\"type\":\"download_done\",\"ok\":" + std::to_string(verified) +
                  ",\"total\":" + std::to_string(selected.size()) +
                  ",\"skipped\":" + std::to_string(files_skipped.load()) +
                  ",\"filled\":" + std::to_string(filled) +
                  ",\"failed\":" + std::to_string(failed) + "}");
        finished = true;
        finish_at = std::chrono::steady_clock::now() + std::chrono::milliseconds(300);
    }

    void send_class_request() {
        BitStream bs;
        bs.Write((MessageID)MSG_REQUEST_CLASS);
        bs.Write((uint8_t)0); // CLASS_CURRENT
        peer->Send(&bs, IMMEDIATE_PRIORITY, RELIABLE_ORDERED, 5, server, false);
        spawn_class_sent = true;
        spawn_last_send = std::chrono::steady_clock::now();
    }

    void handle_special_signal() {
        if (!opt.spawn || !joined || spawned || spawn_requested) return;
        BitStream bs;
        bs.Write((MessageID)MSG_REQUEST_SPAWN);
        peer->Send(&bs, IMMEDIATE_PRIORITY, RELIABLE_ORDERED, 5, server, false);
        spawn_requested = true;
        emit_line("[spawn] class offer received, requesting spawn");
    }

    void handle_spawn_granted() {
        if (!opt.spawn || spawned) return;
        BitStream bs;
        bs.Write((MessageID)MSG_SPAWN);
        peer->Send(&bs, IMMEDIATE_PRIORITY, RELIABLE, 0, server, false);
        spawned = true;
        emit_line("[spawn] spawn granted");
        emit_json("{\"ts\":" + std::to_string(epoch_ms()) + ",\"type\":\"spawn\"}");
    }

    void handle_chat(const Packet* p) {
        if (p->length < 10) return;
        BitStream bs((unsigned char*)p->data, p->length, false);
        bs.IgnoreBytes(1);
        unsigned char rgb[3] = {0, 0, 0};
        bs.ReadAlignedBytes(rgb, 3);
        bs.IgnoreBytes(3);
        unsigned char lb[2] = {0, 0};
        if (!bs.ReadAlignedBytes(lb, 2)) return;
        size_t len = ((size_t)lb[0] << 8) | lb[1];
        size_t avail = (size_t)(bs.GetNumberOfUnreadBits() / 8);
        if (len > avail) len = avail;
        std::string raw(len, '\0');
        if (len) bs.ReadAlignedBytes((unsigned char*)&raw[0], (unsigned)len);
        std::string text = to_utf8_lossy(raw);
        emit_line("[chat] rgb=#%02X%02X%02X text=\"%s\"", rgb[0], rgb[1], rgb[2],
                  escape_for_log(text).c_str());
        emit_json("{\"ts\":" + std::to_string(epoch_ms()) +
                  ",\"type\":\"chat\",\"r\":" + std::to_string(rgb[0]) +
                  ",\"g\":" + std::to_string(rgb[1]) +
                  ",\"b\":" + std::to_string(rgb[2]) +
                  ",\"text\":" + json_string(text) +
                  ",\"hex\":\"" + hex_encode((const uint8_t*)raw.data(), raw.size()) + "\"}");
    }

    static unsigned char calc_byte(unsigned char h, unsigned char t, unsigned char r) {
        return (unsigned char)(h * 32 + t * 2 + (r >> 3));
    }

    void handle_player_text(const Packet* p) {
        BitStream bs((unsigned char*)p->data, p->length, false);
        bs.IgnoreBytes(1);
        bs.IgnoreBytes(3);
        unsigned char pid = 0;
        if (!bs.ReadAlignedBytes(&pid, 1)) return;
        bs.IgnoreBytes(1);
        unsigned char lb[2] = {0, 0};
        if (!bs.ReadBits(lb, 12)) return;
        unsigned short len = (unsigned short)(calc_byte(lb[0] >> 4, lb[0] & 15, lb[1]));
        if (len > 1024) len = 1024;
        unsigned char rem = lb[1];
        std::string raw;
        for (unsigned short i = 0; i < len; ++i) {
            unsigned char tmp = 0;
            if (!bs.ReadBits(&tmp, 8)) break;
            raw.push_back((char)calc_byte(rem & 7, tmp >> 4, (unsigned char)(tmp & 15)));
            rem = tmp;
        }
        std::string text = to_utf8_lossy(raw);
        emit_line("[player_text] pid=%u text=\"%s\"", (unsigned)pid, escape_for_log(text).c_str());
        emit_json("{\"ts\":" + std::to_string(epoch_ms()) +
                  ",\"type\":\"player_text\",\"pid\":" + std::to_string((unsigned)pid) +
                  ",\"text\":" + json_string(text) + "}");
    }

    void handle_stream(const Packet* p) {
        BitStream bs((unsigned char*)p->data, p->length, false);
        bs.IgnoreBytes(1);
        uint32_t len = 0;
        if (!bs.Read(len)) return;
        size_t avail = (size_t)(bs.GetNumberOfUnreadBits() / 8);
        if (len > avail) {
            emit_line("[warn] stream length %u exceeds packet (%zu bytes available)",
                      (unsigned)len, avail);
            len = (uint32_t)avail;
        }
        std::vector<unsigned char> data(len);
        if (len && !bs.Read((char*)data.data(), len)) return;

        size_t shown = std::min<size_t>(len, opt.max_hex);
        std::string hex = hex_encode(data.data(), shown);
        std::string preview_bytes((const char*)data.data(), len);
        std::string text = escape_for_log(to_utf8_lossy(preview_bytes));

        std::string saved;
        if (!opt.stream_dir.empty()) {
            std::error_code ec;
            fs::create_directories(opt.stream_dir, ec);
            char ts[32];
            std::time_t now = std::time(nullptr);
            std::tm tmv;
#ifdef _WIN32
            localtime_s(&tmv, &now);
#else
            localtime_r(&now, &tmv);
#endif
            std::strftime(ts, sizeof(ts), "%Y%m%d-%H%M%S", &tmv);
            char fname[128];
            snprintf(fname, sizeof(fname), "%s_%04d.bin", ts, stream_seq);
            ++stream_seq;
            fs::path out = fs::path(opt.stream_dir) / fname;
            std::ofstream ofs(out, std::ios::binary);
            if (ofs) {
                ofs.write((const char*)data.data(), (std::streamsize)len);
                ofs.close();
                saved = out.string();
            } else {
                emit_line("[warn] could not write %s", out.string().c_str());
            }
        }

        emit_line("[stream] len=%u%s text=\"%s\" hex=%s%s", (unsigned)len,
                  saved.empty() ? "" : (" saved=" + saved).c_str(),
                  text.c_str(), hex.c_str(), len > shown ? "..." : "");
        std::string j = "{\"ts\":" + std::to_string(epoch_ms()) +
                        ",\"type\":\"stream\",\"len\":" + std::to_string((unsigned)len) +
                        ",\"text\":" + json_string(text) +
                        ",\"hex\":\"" + hex + "\"";
        if (len > shown) j += ",\"hex_truncated\":true";
        if (!saved.empty()) j += ",\"saved\":" + json_string(saved);
        j += "}";
        emit_json(j);
    }

    void write_manifest() {
        std::ofstream out(opt.manifest, std::ios::binary | std::ios::trunc);
        if (!out) {
            emit_line("[warn] cannot open manifest %s", opt.manifest.c_str());
            return;
        }
        out << "{\n";
        out << "  \"server\": " << json_string(opt.host + ":" + std::to_string(opt.port)) << ",\n";
        out << "  \"hostname\": " << json_string(join.hostname) << ",\n";
        out << "  \"storeurl\": " << json_string(join.store_url) << ",\n";
        out << "  \"files\": [\n";
        for (size_t i = 0; i < join.files.size(); ++i) {
            const StoreFile& f = join.files[i];
            out << "    {\"name\": " << json_string(f.name)
                << ", \"size\": ";
            if (f.has_size) out << f.size; else out << "null";
            out << ", \"sha1\": \"" << hex_encode(f.sha1.data(), 20) << "\"}"
                << (i + 1 < join.files.size() ? "," : "") << "\n";
        }
        out << "  ]\n}\n";
        out.close();
        emit_line("[manifest] wrote %s", opt.manifest.c_str());
    }

    void on_connection_accepted(const Packet* p) {
        server = p->systemAddress;
        connected = true;
        emit_line("[connect] accepted by %s", server.ToString(true));
        send_join_packet();
    }

    bool write_downloaded_file(const StoreFile& f, const unsigned char* data, size_t len) {
        fs::path local = fs::path(opt.out_dir) / f.name;
        std::error_code ec;
        if (local.has_parent_path()) fs::create_directories(local.parent_path(), ec);
        fs::path part = local;
        part += ".part";
        std::ofstream ofs(part, std::ios::binary | std::ios::trunc);
        if (!ofs) {
            emit_line("[error] cannot write %s", part.string().c_str());
            return false;
        }
        ofs.write((const char*)data, (std::streamsize)len);
        ofs.close();
        if (!ofs) {
            emit_line("[error] write failed %s", part.string().c_str());
            return false;
        }
        fs::remove(local, ec);
        fs::rename(part, local, ec);
        if (ec) {
            emit_line("[error] rename failed %s: %s", local.string().c_str(), ec.message().c_str());
            return false;
        }
        return true;
    }

    bool OnFile(OnFileStruct* onFileStruct) override {
        std::string raw_name = onFileStruct->fileName;
        std::string rel;
        if (!normalize_rel(raw_name, rel)) {
            ++files_failed;
            emit_line("[error] server sent unsafe file path %s",
                      escape_for_log(raw_name).c_str());
            return true;
        }
        size_t len = (size_t)onFileStruct->byteLengthOfThisFile;
        const unsigned char* data = (const unsigned char*)onFileStruct->fileData;
        auto it = expected.find(rel);
        bool hash_ok = false;
        if (it != expected.end()) {
            uint8_t digest[20];
            if (sha1_of_bytes(data, len, digest) && equal_sha1(digest, it->second.sha1.data()) &&
                (!it->second.has_size || len == it->second.size)) {
                hash_ok = true;
            }
        }
        if (!hash_ok) {
            ++files_failed;
            emit_line("[error] file %s failed size/sha1 verification (got %zu bytes)",
                      escape_for_log(rel).c_str(), len);
            emit_json("{\"ts\":" + std::to_string(epoch_ms()) + ",\"type\":\"file_error\",\"file\":" +
                      json_string(rel) + ",\"size\":" + std::to_string(len) + "}");
            return true;
        }
        if (!write_downloaded_file(it->second, data, len)) {
            ++files_failed;
            return true;
        }
        ++files_done;
        ++batch_received;
        emit_line("[file] %s %zu bytes sha1=OK (%zu/%zu)", escape_for_log(rel).c_str(), len,
                  batch_received.load(), batch_requested);
        emit_json("{\"ts\":" + std::to_string(epoch_ms()) + ",\"type\":\"file\",\"file\":" +
                  json_string(rel) + ",\"size\":" + std::to_string(len) + ",\"status\":\"ok\"}");
        return true;
    }

    void OnFileProgress(FileProgressStruct* fps) override {
        if (!opt.verbose) return;
        OnFileStruct* f = fps->onFileStruct;
        if (!f) return;
        emit_line("[progress] %s %llu/%llu", f->fileName,
                  (unsigned long long)f->bytesDownloadedForThisFile,
                  (unsigned long long)f->byteLengthOfThisFile);
    }

    bool OnDownloadComplete(DownloadCompleteStruct* dcs) override {
        if (opt.verbose && dcs)
            emit_line("[debug] OnDownloadComplete set=%u files=%u", (unsigned)dcs->setID,
                      (unsigned)dcs->numberOfFilesInThisSet);
        batch_done.store(true);
        last_packet = std::chrono::steady_clock::now();
        return false;
    }

    void after_batch_done() {
        batch_done.store(false);
        size_t received = batch_received.load();
        if (received != batch_requested) {
            emit_line("[store] batch: %zu/%zu delivered (verifying duplicates/missing)", received, batch_requested);
        }
        if (pending_pos < pending.size() && !g_stop) {
            send_batch();
        } else {
            finalize_download();
        }
    }

    int run() {
        peer = RakPeerInterface::GetInstance();
        SocketDescriptor sd;
        if (peer->Startup(1, &sd, 1) != RAKNET_STARTED) {
            emit_line("[error] SLikeNet startup failed");
            return 1;
        }
        peer->SetMaximumIncomingConnections(0);
        flt = new FileListTransfer();
        peer->AttachPlugin(flt);

        // VC:MP's RakPeer password is stored with its trailing NUL byte.
        std::string pw = opt.password;
        pw.push_back('\0');
        ConnectionAttemptResult car = peer->Connect(opt.host.c_str(), opt.port, pw.data(), (int)pw.size());
        if (car != CONNECTION_ATTEMPT_STARTED) {
            emit_line("[error] Connect() failed (%d)", (int)car);
            cleanup();
            return 1;
        }
        emit_line("[connect] joining %s:%u as %s", opt.host.c_str(), (unsigned)opt.port, opt.name.c_str());

        int result = 0;
        while (!g_stop) {
            Packet* p = peer->Receive();
            if (p) {
                last_packet = std::chrono::steady_clock::now();
                unsigned char id = p->data[0];
                if (id == ID_CONNECTION_REQUEST_ACCEPTED) {
                    on_connection_accepted(p);
                } else if (id == ID_CONNECTION_ATTEMPT_FAILED) {
                    emit_line("[error] connection attempt failed");
                    peer->DeallocatePacket(p);
                    result = 1;
                    break;
                } else if (id == ID_NO_FREE_INCOMING_CONNECTIONS) {
                    emit_line("[error] server is full");
                    peer->DeallocatePacket(p);
                    result = 1;
                    break;
                } else if (id == ID_INVALID_PASSWORD) {
                    emit_line("[error] wrong server password");
                    peer->DeallocatePacket(p);
                    result = 1;
                    break;
                } else if (id == ID_INCOMPATIBLE_PROTOCOL_VERSION) {
                    emit_line("[error] incompatible SLikeNet protocol version (server=%u)",
                              p->length > 1 ? (unsigned)p->data[1] : 0u);
                    peer->DeallocatePacket(p);
                    result = 1;
                    break;
                } else if (id == ID_DISCONNECTION_NOTIFICATION || id == ID_CONNECTION_LOST) {
                    emit_line("[disconnect] %s", id == ID_CONNECTION_LOST ? "connection lost" : "disconnected by server");
                    peer->DeallocatePacket(p);
                    result = (opt.mode == "listen" && opt.reconnect) ? 2 : 1;
                    break;
                } else if (id == ID_IP_RECENTLY_CONNECTED) {
                    emit_line("[warn] server says this IP connected recently, retrying...");
                } else if (id == MSG_JOIN) {
                    handle_join(p);
                } else if (id == MSG_CLIENT_MESSAGE) {
                    handle_chat(p);
                } else if (id == MSG_PLAYER_TEXT) {
                    handle_player_text(p);
                } else if (id == MSG_SERVER_DATA) {
                    handle_stream(p);
                } else if (id == MSG_SPECIAL_SIGNAL) {
                    handle_special_signal();
                } else if (id == MSG_SPAWN_GRANTED) {
                    handle_spawn_granted();
                } else if (opt.verbose) {
                    emit_line("[packet] id=0x%02X len=%u", (unsigned)id, (unsigned)p->length);
                }
                peer->DeallocatePacket(p);

                if (finished) {
                    result = 0;
                    // Keep processing briefly so callbacks/ACKs can drain.
                }
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }

            if (batch_done.load() && opt.mode == "download" && !opt.list_files) {
                after_batch_done();
            }

            auto now = std::chrono::steady_clock::now();

            // resend JOIN if the server has not answered yet
            if (!joined && connected && !finished) {
                double silent = std::chrono::duration<double>(now - last_join_send).count();
                if (silent > 3.0 && join_retries < 3) {
                    ++join_retries;
                    emit_line("[warn] no JOIN response, resending join (%d/3)", join_retries);
                    last_join_send = now;
                    send_join_packet();
                }
            }

            // optional spawn state machine
            if (opt.spawn && joined && !spawned) {
                if (!spawn_class_sent) {
                    send_class_request();
                } else if (!spawn_requested) {
                    double silent = std::chrono::duration<double>(now - spawn_last_send).count();
                    if (silent > 3.0 && spawn_retries < 3) {
                        ++spawn_retries;
                        spawn_last_send = now;
                        emit_line("[warn] no class offer, resending class request (%d/3)", spawn_retries);
                        send_class_request();
                    }
                }
            }

            if (opt.mode == "download" && opt.timeout_sec > 0.0 && !finished) {
                double elapsed = std::chrono::duration<double>(now - start).count();
                if (elapsed > opt.timeout_sec) {
                    emit_line("[error] timed out after %.0fs (%zu ok, %zu failed)", opt.timeout_sec,
                              files_done.load(), files_failed.load());
                    result = 2;
                    break;
                }
            }
            if (opt.mode == "listen" && opt.duration_sec > 0.0) {
                double elapsed = std::chrono::duration<double>(now - start).count();
                if (elapsed > opt.duration_sec) {
                    emit_line("[exit] duration reached");
                    result = 0;
                    break;
                }
            }
            if (finished && now >= finish_at) {
                result = 0;
                break;
            }
            if (!connected && !joined) {
                double elapsed = std::chrono::duration<double>(now - start).count();
                if (elapsed > 10.0) {
                    emit_line("[error] could not connect (timed out)");
                    result = 1;
                    break;
                }
            }
        }
        if (g_stop) {
            emit_line("[exit] interrupted");
            result = 0;
        }
        cleanup();
        return result;
    }

    void cleanup() {
        if (flt && peer) peer->DetachPlugin(flt);
        delete flt;
        flt = nullptr;
        if (peer) {
            peer->Shutdown(200);
            RakPeerInterface::DestroyInstance(peer);
            peer = nullptr;
        }
    }
};

static void usage(FILE* out) {
    fprintf(out,
            "vcmpbot - headless VC:MP 0.4.7.x client (listen to chat/streams, download server store)\n"
            "\n"
            "Usage:\n"
            "  vcmpbot listen   --host H --port P [options]\n"
            "  vcmpbot download --host H --port P --out DIR [options]\n"
            "\n"
            "Options:\n"
            "  --host H            server IPv4/hostname (default 127.0.0.1)\n"
            "  --port P            server UDP port (default 8192)\n"
            "  --name NAME         player name used for the fake client (default vcmpbot)\n"
            "  --password PW       server password (if any)\n"
            "  --out DIR           download directory (download mode)\n"
            "  --only PATTERN      only download matching store paths (glob, repeatable)\n"
            "  --force             re-download files even if local SHA1 matches\n"
            "  --list-files        print the store file list received in JOIN\n"
            "  --manifest FILE     write the store file list as JSON\n"
            "  --save-streams DIR  save every server script-data packet as DIR/<time>_<n>.bin\n"
            "  --jsonl FILE        append machine-readable events as JSON Lines\n"
            "  --log FILE          append human-readable output to FILE\n"
            "  --duration SEC      listen mode: exit after SEC seconds (0 = forever)\n"
            "  --timeout SEC       download mode: overall timeout (default 300, 0 = off)\n"
            "  --reconnect         listen mode: reconnect when disconnected\n"
            "  --reconnect-delay S seconds between reconnects (default 5)\n"
            "  --spawn             try to select a class and spawn (best effort)\n"
            "  --max-hex N         bytes of stream hex shown on stdout and in JSONL (default 128)\n"
            "  --verbose           log every received packet id and file progress\n"
            "  -h, --help          show this help\n"
            "\n"
#if defined(VCMP_OLD_PROTOCOL)
#if defined(VCMP_OLD_REL006)
            "Protocol target: VC:MP 04rel006 (RakNet protocol 6).\n");
#else
            "Protocol target: VC:MP 04rel004 (RakNet protocol 6).\n");
#endif
#elif defined(VCMP_0470)
            "Protocol target: VC:MP 0.4.7.0 (SLikeNet protocol 47 + UDP compression).\n");
#else
            "Protocol target: VC:MP 0.4.7.1 (SLikeNet protocol 47).\n");
#endif
}

static bool parse_double(const std::string& s, double& out) {
    char* end = nullptr;
    out = std::strtod(s.c_str(), &end);
    return end && *end == '\0';
}

int main(int argc, char** argv) {
    Options opt;
    bool timeout_set = false;
    if (argc >= 2) {
        std::string first = argv[1];
        if (first == "listen" || first == "download") {
            opt.mode = first;
        }
    }
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            usage(stdout);
            return 0;
        }
        if (arg == "--version") {
#if defined(VCMP_OLD_PROTOCOL)
#if defined(VCMP_OLD_REL006)
            printf("vcmpbot (VC:MP 04rel006)\n");
#else
            printf("vcmpbot (VC:MP 04rel004)\n");
#endif
#elif defined(VCMP_0470)
            printf("vcmpbot (VC:MP 0.4.7.0)\n");
#else
            printf("vcmpbot (VC:MP 0.4.7.1)\n");
#endif
            return 0;
        }
        if (arg == "listen" || arg == "download") {
            if (opt.mode.empty()) opt.mode = arg;
            continue;
        }
        std::string key = arg, value;
        bool has_value = false;
        size_t eq = arg.find('=');
        if (arg.rfind("--", 0) == 0 && eq != std::string::npos) {
            key = arg.substr(0, eq);
            value = arg.substr(eq + 1);
            has_value = true;
        }
        auto need_value = [&](std::string& dst) -> bool {
            if (has_value) { dst = value; return true; }
            if (i + 1 < argc) { dst = argv[++i]; return true; }
            fprintf(stderr, "vcmpbot: %s requires a value\n", key.c_str());
            return false;
        };
        bool ok = true;
        if (key == "--host") { ok = need_value(opt.host); }
        else if (key == "--name") { ok = need_value(opt.name); }
        else if (key == "--password") { ok = need_value(opt.password); }
        else if (key == "--out") { ok = need_value(opt.out_dir); }
        else if (key == "--save-streams") { ok = need_value(opt.stream_dir); }
        else if (key == "--manifest") { ok = need_value(opt.manifest); }
        else if (key == "--jsonl") { ok = need_value(opt.jsonl); }
        else if (key == "--log") { ok = need_value(opt.log_file); }
        else if (key == "--only") { std::string v; ok = need_value(v); if (ok) opt.only.push_back(v); }
        else if (key == "--port") {
            std::string v; ok = need_value(v);
            if (ok) opt.port = (unsigned short)std::strtoul(v.c_str(), nullptr, 10);
        } else if (key == "--timeout") {
            std::string v; ok = need_value(v);
            if (ok) { ok = parse_double(v, opt.timeout_sec); timeout_set = true; }
        } else if (key == "--duration") {
            std::string v; ok = need_value(v);
            if (ok) ok = parse_double(v, opt.duration_sec);
        } else if (key == "--reconnect-delay") {
            std::string v; ok = need_value(v);
            if (ok) ok = parse_double(v, opt.reconnect_delay);
        } else if (key == "--max-hex") {
            std::string v; ok = need_value(v);
            if (ok) opt.max_hex = (size_t)std::strtoul(v.c_str(), nullptr, 10);
        } else if (key == "--force") { opt.force = true; }
        else if (key == "--list-files") { opt.list_files = true; }
        else if (key == "--spawn") { opt.spawn = true; }
        else if (key == "--verbose") { opt.verbose = true; }
        else if (key == "--reconnect") { opt.reconnect = true; }
        else {
            fprintf(stderr, "vcmpbot: unknown option %s\n", arg.c_str());
            usage(stderr);
            return 64;
        }
        if (!ok) {
            fprintf(stderr, "vcmpbot: invalid value for %s\n", key.c_str());
            return 64;
        }
    }
    if (opt.mode.empty()) {
        usage(stderr);
        return 64;
    }
    if (opt.mode == "download" && opt.out_dir.empty() && !opt.list_files) {
        fprintf(stderr, "vcmpbot: download mode requires --out DIR\n");
        return 64;
    }
    if (opt.mode != "download") opt.timeout_sec = 0.0;
    (void)timeout_set;

    if (!opt.log_file.empty()) g_log = fopen(opt.log_file.c_str(), "ab");
    if (!opt.jsonl.empty()) g_jsonl = fopen(opt.jsonl.c_str(), "ab");
    if (!opt.log_file.empty() && !g_log) fprintf(stderr, "vcmpbot: cannot open log file\n");
    if (!opt.jsonl.empty() && !g_jsonl) fprintf(stderr, "vcmpbot: cannot open jsonl file\n");

    std::signal(SIGINT, on_signal);
    std::signal(SIGTERM, on_signal);

    int rc = 0;
    for (;;) {
        Session session(opt);
        rc = session.run();
        if (opt.mode == "listen" && opt.reconnect && rc == 2 && !g_stop) {
            emit_line("[reconnect] waiting %.1fs", opt.reconnect_delay);
            for (int i = 0; i < (int)(opt.reconnect_delay * 100.0) && !g_stop; ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            g_stop = 0;
            continue;
        }
        break;
    }
    if (g_log) fclose(g_log);
    if (g_jsonl) fclose(g_jsonl);
    return rc;
}

