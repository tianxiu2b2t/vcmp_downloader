#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include <slikenet/peerinterface.h>

namespace vcmpbot {

struct StoreFile {
    std::string name;
    std::array<uint8_t, 20> sha1{};
    uint32_t size = 0;
    bool has_size = false; // 04rel004 JOIN carries no file sizes
};

struct JoinInfo {
    uint8_t player_id = 0;
    float bounds[4] = {0, 0, 0, 0};
    std::string hostname;
    std::string name;
    std::vector<StoreFile> files;
    std::string store_url;
    bool has_store_url = false;
};

std::string hex_encode(const uint8_t* data, size_t len);

// Builds and sends the VC:MP join packet (0x35 for 0.4.7.1, 0x98 for 04rel004).
bool send_join(SLNet::RakPeerInterface* peer, const SLNet::SystemAddress& server,
               const std::string& name, std::string& error);

// Parses the server's JOIN packet (0x4B on 0.4.7.1, 0xAF on 04rel004).
bool parse_join(const uint8_t* data, int length, JoinInfo& out, std::string& error);

} // namespace vcmpbot
