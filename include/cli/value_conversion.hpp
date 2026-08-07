#pragma once

#include <charconv>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace Cli {

inline bool is_true_like(std::string_view value) {
  return value == "1" || value == "true" || value == "TRUE" || value == "yes" ||
         value == "YES" || value == "on" || value == "ON";
}

inline bool is_false_like(std::string_view value) {
  return value == "0" || value == "false" || value == "FALSE" ||
         value == "no" || value == "NO" || value == "off" || value == "OFF";
}

inline std::optional<long long> parse_integer(std::string_view value) {
  if (value.empty()) {
    return std::nullopt;
  }

  long long result = 0;

  const char *begin = value.data();
  const char *end = value.data() + value.size();

  auto parsed = std::from_chars(begin, end, result);

  if (parsed.ec != std::errc{} || parsed.ptr != end) {
    return std::nullopt;
  }

  return result;
}

inline std::optional<double> parse_floating(std::string_view value) {
  if (value.empty()) {
    return std::nullopt;
  }

  std::string temp(value);
  char *finish = nullptr;

  const double result = std::strtod(temp.c_str(), &finish);

  if (finish == temp.c_str() || *finish != '\0') {
    return std::nullopt;
  }

  return result;
}

} // namespace Cli
