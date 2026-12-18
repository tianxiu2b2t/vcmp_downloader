#pragma once
#include <string>

namespace vcmpbot {
bool is_valid_utf8(const std::string& s);
// Converts raw VC:MP text (UTF-8 first, then GBK/CP936) to UTF-8.
// Undecodable bytes are rendered as \xNN.
std::string to_utf8_lossy(const std::string& raw);
// Escapes control characters for a single line of terminal output.
std::string escape_for_log(const std::string& utf8);
std::string json_escape(const std::string& utf8);
} // namespace vcmpbot
