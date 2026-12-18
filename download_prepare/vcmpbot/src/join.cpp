#include "join.h"
#include "protocol.h"

#include <slikenet/BitStream.h>
#include <slikenet/MessageIdentifiers.h>
#include <slikenet/StringCompressor.h>
#include <slikenet/peerinterface.h>

#include <cstring>
#include <zlib.h>

using namespace SLNet;

namespace vcmpbot {

std::string hex_encode(const uint8_t* data, size_t len) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    out.resize(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out[i * 2] = digits[data[i] >> 4];
        out[i * 2 + 1] = digits[data[i] & 15];
    }
    return out;
}

static void write_one_bit(BitStream& bs, bool value) {
    // SLikeNet's WriteBits takes the left-aligned byte when rightAlignedBits=false.
    unsigned char b = value ? 0x80 : 0x00;
    bs.WriteBits(&b, 1, false);
}

bool send_join(RakPeerInterface* peer, const SystemAddress& server,
               const std::string& name, std::string& error) {
#if defined(VCMP_OLD_PROTOCOL) || defined(VCMP_0470)
    // 04rel004, 04rel006 and 0.4.7.0 use the old join body:
    //   id + magic(03 0d c5 32) + u32 version + u8 nameLen + name
    //   + zero bit (byte aligned) + fixed block
    // 04rel004 uses an 83-byte block (version 67000); 04rel006 and 0.4.7.0 use
    // 91 bytes (8 extra trailing zero bytes; versions 67400 and 67700).
    if (name.empty() || name.size() > 255) {
        error = "name must be 1..255 bytes";
        return false;
    }
    BitStream bs;
    unsigned char id = MSG_CLIENT_JOIN;
    bs.WriteBits(&id, 8, true);
    unsigned char hdr[9] = {
        0x03, 0x0D, 0xC5, 0x32,
        (unsigned char)((JOIN_NET_VERSION >> 24) & 0xFF),
        (unsigned char)((JOIN_NET_VERSION >> 16) & 0xFF),
        (unsigned char)((JOIN_NET_VERSION >> 8) & 0xFF),
        (unsigned char)(JOIN_NET_VERSION & 0xFF),
        (unsigned char)name.size()
    };
    bs.WriteAlignedBytes(hdr, 9);
    bs.WriteAlignedBytes((const unsigned char*)name.data(), (unsigned int)name.size());
    unsigned char zero = 0;
    bs.WriteBits(&zero, 1, false);

    unsigned char block[91] = {};
    int p = 0;
    block[p++] = 0x94;
    for (int i = 0; i < 40; ++i) block[p++] = 0x18;
    block[p++] = 0xCA;
    for (int i = 0; i < 40; ++i) block[p++] = 0x0C;
    // p is 83 here. 04rel006 / 0.4.7.0 keep the remaining 8 bytes zero.
    unsigned int block_len = (JOIN_NET_VERSION > 0x10747u) ? 91u : 83u;
    bs.WriteAlignedBytes(block, block_len);
    peer->Send(&bs, HIGH_PRIORITY, RELIABLE, 0, server, false);
    return true;
#else
    if (name.empty() || name.size() > 31) {
        error = "name must be 1..31 bytes";
        return false;
    }
    BitStream bs;
    bs.Write((MessageID)MSG_CLIENT_JOIN);
    // The version field is stored as (value >> 1) in 32 bits plus the low bit.
    bs.Write((uint32_t)(JOIN_NET_VERSION >> 1));
    write_one_bit(bs, (JOIN_NET_VERSION & 1u) != 0);
    bs.Write((uint32_t)(JOIN_BUILD_VERSION >> 1));
    write_one_bit(bs, (JOIN_BUILD_VERSION & 1u) != 0);

    StringCompressor sc;
    sc.EncodeString(name.c_str(), 0, &bs, 0);
    bs.Write((uint8_t)0xF0);
    write_one_bit(bs, true);
    sc.EncodeString("0000000000000000000000000000000000000001", 0, &bs, 0);
    write_one_bit(bs, true);
    sc.EncodeString("0000000000000000000000000000000000000000", 0, &bs, 0);

    peer->Send(&bs, IMMEDIATE_PRIORITY, RELIABLE, 0, server, false);
    return true;
#endif
}

bool parse_join(const uint8_t* data, int length, JoinInfo& out, std::string& error) {
    if (length < 8) {
        error = "short JOIN packet";
        return false;
    }
    BitStream bs((unsigned char*)data, length, false);
    bs.IgnoreBytes(1);   // message id
    bs.IgnoreBytes(3);   // unknown bytes (one of them looks like a connection counter)
    unsigned char player_id = 0;
    if (!bs.ReadAlignedBytes(&player_id, 1)) {
        error = "JOIN: unable to read player id";
        return false;
    }
    out.player_id = player_id;
    for (int i = 0; i < 4; ++i) {
        if (!bs.Read(out.bounds[i])) {
            error = "JOIN: unable to read bounds";
            return false;
        }
    }
    unsigned char host_len = 0;
    if (!bs.ReadAlignedBytes(&host_len, 1)) {
        error = "JOIN: unable to read host name length";
        return false;
    }
    out.hostname.assign(host_len, '\0');
    if (host_len && !bs.ReadAlignedBytes((unsigned char*)&out.hostname[0], host_len)) {
        error = "JOIN: unable to read host name";
        return false;
    }
    unsigned char name_len = 0;
    if (!bs.ReadAlignedBytes(&name_len, 1)) {
        error = "JOIN: unable to read name length";
        return false;
    }
    out.name.assign(name_len, '\0');
    if (name_len && !bs.ReadAlignedBytes((unsigned char*)&out.name[0], name_len)) {
        error = "JOIN: unable to read name";
        return false;
    }
    out.files.clear();
    out.store_url.clear();
    out.has_store_url = false;

#if defined(VCMP_OLD_PROTOCOL)
    // 04rel004 / 04rel006: uncompressed u8 file count, SHA1 + u8 nameLen + name.
    unsigned char count = 0;
    if (!bs.ReadAlignedBytes(&count, 1)) {
        error = "JOIN: unable to read file count";
        return false;
    }
    out.files.reserve(count);
    for (unsigned int i = 0; i < count; ++i) {
        StoreFile file;
        if (!bs.Read((char*)file.sha1.data(), 20)) {
            error = "JOIN: truncated file hash";
            return false;
        }
        unsigned char name_size = 0;
        if (!bs.ReadAlignedBytes(&name_size, 1)) {
            error = "JOIN: truncated file name length";
            return false;
        }
        file.name.assign(name_size, '\0');
        if (name_size && !bs.Read(&file.name[0], name_size)) {
            error = "JOIN: truncated file name";
            return false;
        }
        file.has_size = false;
        file.size = 0;
        out.files.push_back(std::move(file));
    }
    return true;
#elif defined(VCMP_0470)
    // 0.4.7.0: uncompressed list with u16 count. Each entry is
    // SHA1[20] + u32 size + u16 nameLen + name, followed by one padding bit.
    unsigned short count = 0;
    if (!bs.Read(count)) {
        error = "JOIN: unable to read file count";
        return false;
    }
    out.files.reserve(count);
    for (unsigned int i = 0; i < count; ++i) {
        StoreFile file;
        if (!bs.Read((char*)file.sha1.data(), 20)) {
            error = "JOIN: truncated file hash";
            return false;
        }
        if (!bs.Read(file.size)) {
            error = "JOIN: truncated file size";
            return false;
        }
        file.has_size = true;
        unsigned short name_size = 0;
        if (!bs.Read(name_size)) {
            error = "JOIN: truncated file name length";
            return false;
        }
        file.name.assign(name_size, '\0');
        if (name_size && !bs.Read(&file.name[0], name_size)) {
            error = "JOIN: truncated file name";
            return false;
        }
        bs.ReadBit(); // padding bit used by the server
        out.files.push_back(std::move(file));
    }
    return true;
#else
    // 0.4.7.1: compressed store payload
    // bit0, uint32 sourceLen, bit0, uint32 compLen, bytes...
    bool bit = bs.ReadBit();
    if (bit) {
        error = "JOIN: unexpected compressed-stream flag";
        return false;
    }
    uint32_t source_len = 0;
    if (!bs.Read(source_len)) {
        error = "JOIN: unable to read source length";
        return false;
    }
    bit = bs.ReadBit();
    if (bit) {
        error = "JOIN: unexpected compressed-stream flag (2)";
        return false;
    }
    uint32_t comp_len = 0;
    if (!bs.Read(comp_len)) {
        error = "JOIN: unable to read compressed length";
        return false;
    }
    if (source_len > 64u * 1024u * 1024u || comp_len > 64u * 1024u * 1024u) {
        error = "JOIN: store payload too large";
        return false;
    }
    std::vector<unsigned char> compressed(comp_len);
    for (uint32_t i = 0; i < comp_len; ++i) {
        unsigned char c = 0;
        if (!bs.Read(c)) {
            error = "JOIN: truncated compressed payload";
            return false;
        }
        compressed[i] = c;
    }
    std::vector<unsigned char> plain(source_len + 1);
    uLongf plain_len = source_len;
    int rc = uncompress(plain.data(), &plain_len, compressed.data(), comp_len);
    if (rc != Z_OK || plain_len != source_len) {
        error = "JOIN: zlib decompression failed";
        return false;
    }

    BitStream us(plain.data(), (int)plain_len, false);
    unsigned short count = 0;
    if (!us.Read(count)) {
        error = "JOIN: unable to read file count";
        return false;
    }
    out.files.reserve(count);
    for (unsigned int i = 0; i < count; ++i) {
        StoreFile file;
        if (!us.Read((char*)file.sha1.data(), 20)) {
            error = "JOIN: truncated file hash";
            return false;
        }
        if (!us.Read(file.size)) {
            error = "JOIN: truncated file size";
            return false;
        }
        file.has_size = true;
        unsigned short name_size = 0;
        if (!us.Read(name_size)) {
            error = "JOIN: truncated file name length";
            return false;
        }
        file.name.assign(name_size, '\0');
        if (name_size && !us.Read(&file.name[0], name_size)) {
            error = "JOIN: truncated file name";
            return false;
        }
        us.ReadBit(); // padding bit used by the server
        out.files.push_back(std::move(file));
    }
    unsigned char has_url = 0;
    if (!us.Read(has_url)) {
        error = "JOIN: unable to read store-url flag";
        return false;
    }
    out.has_store_url = has_url != 0;
    if (out.has_store_url) {
        unsigned short url_len = 0;
        if (!us.Read(url_len)) {
            error = "JOIN: unable to read store-url length";
            return false;
        }
        out.store_url.assign(url_len, '\0');
        if (url_len && !us.Read(&out.store_url[0], url_len)) {
            error = "JOIN: truncated store-url";
            return false;
        }
    }
    return true;
#endif
}

} // namespace vcmpbot
