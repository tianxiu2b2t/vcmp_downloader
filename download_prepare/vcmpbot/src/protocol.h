// VC:MP application protocol constants.
// Default:              0.4.7.1 (SLikeNet protocol 47, VC:MP message id order)
// VCMP_0470:            0.4.7.0 (SLikeNet protocol 47, VC:MP message id order + UDP compression)
// VCMP_OLD_PROTOCOL:    04rel004 (protocol 6, standard transport ids, old app protocol)
// VCMP_OLD_REL006:     04rel006 (same transport as rel004, different client->server ids)
#pragma once
#include <cstdint>

namespace vcmpbot {

#if defined(VCMP_OLD_PROTOCOL)
// VC:MP 04rel004 / 04rel006
constexpr uint8_t MSG_CLIENT_JOIN = 0x98;
constexpr uint8_t MSG_JOIN = 0xAF;
constexpr uint8_t MSG_SPECIAL_SIGNAL = 0xB2;
constexpr uint8_t MSG_SPAWN_GRANTED = 0xB6;
constexpr uint8_t MSG_CLIENT_MESSAGE = 0xCB;
constexpr uint8_t MSG_PLAYER_TEXT = 0xCD;
constexpr uint8_t MSG_SERVER_DATA = 0xCF;

#if defined(VCMP_OLD_REL006)
// 04rel006
constexpr uint8_t MSG_REQUEST_CLASS = 0xA5;
constexpr uint8_t MSG_REQUEST_SPAWN = 0xA6;
constexpr uint8_t MSG_SPAWN = 0xA7;
constexpr uint8_t MSG_STOREFILES_NEEDED = 0xB9;
constexpr uint32_t JOIN_NET_VERSION = 67400; // REL006
#else
// 04rel004
constexpr uint8_t MSG_REQUEST_CLASS = 0xA4;
constexpr uint8_t MSG_REQUEST_SPAWN = 0xA5;
constexpr uint8_t MSG_SPAWN = 0xA6;
constexpr uint8_t MSG_STOREFILES_NEEDED = 0xB8;
constexpr uint32_t JOIN_NET_VERSION = 67000; // REL004
#endif

#elif defined(VCMP_0470)
// VC:MP 0.4.7.0
constexpr uint8_t MSG_CLIENT_JOIN = 0x35;
constexpr uint8_t MSG_REQUEST_CLASS = 0x45;
constexpr uint8_t MSG_REQUEST_SPAWN = 0x46;
constexpr uint8_t MSG_SPAWN = 0x47;
constexpr uint8_t MSG_STOREFILES_NEEDED = 0x5B;

constexpr uint8_t MSG_JOIN = 0x4C;
constexpr uint8_t MSG_SPECIAL_SIGNAL = 0x4F;
constexpr uint8_t MSG_SPAWN_GRANTED = 0x53;
constexpr uint8_t MSG_CLIENT_MESSAGE = 0x6B;
constexpr uint8_t MSG_PLAYER_TEXT = 0x6D;
constexpr uint8_t MSG_SERVER_DATA = 0x6F;

constexpr uint32_t JOIN_NET_VERSION = 67700;      // VER047
constexpr uint32_t JOIN_BUILD_VERSION = 0x66883FEA;
#else
// VC:MP 0.4.7.1
constexpr uint8_t MSG_CLIENT_JOIN = 0x35;
constexpr uint8_t MSG_REQUEST_CLASS = 0x42;
constexpr uint8_t MSG_REQUEST_SPAWN = 0x43;
constexpr uint8_t MSG_SPAWN = 0x44;
constexpr uint8_t MSG_STOREFILES_NEEDED = 0x58;

constexpr uint8_t MSG_JOIN = 0x4B;
constexpr uint8_t MSG_SPECIAL_SIGNAL = 0x4E;
constexpr uint8_t MSG_SPAWN_GRANTED = 0x52;
constexpr uint8_t MSG_CLIENT_MESSAGE = 0x6A;
constexpr uint8_t MSG_PLAYER_TEXT = 0x6C;
constexpr uint8_t MSG_SERVER_DATA = 0x6E;

constexpr uint32_t JOIN_NET_VERSION = 67710;      // VER0471
constexpr uint32_t JOIN_BUILD_VERSION = 0x66B660F1;
#endif

} // namespace vcmpbot
