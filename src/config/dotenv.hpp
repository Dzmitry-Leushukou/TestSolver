#pragma once

#include <filesystem>
#include <map>
#include <string>

namespace ts {

// Parses a `.env` file into key/value pairs.
//
// Supported syntax:
//   KEY=value             surrounding whitespace is trimmed
//   KEY="value"           escapes \n, \t, \", \\ are expanded
//   KEY='value'           taken literally
//   # comment             whole-line comments and empty lines are skipped
//   export KEY=value      the `export` prefix is ignored
//
// Throws std::runtime_error if the file cannot be read or a line is malformed.
std::map<std::string, std::string> parseDotEnvFile(const std::filesystem::path& path);

}  // namespace ts
