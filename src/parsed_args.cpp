#include "parsed_args.hpp"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <limits>
#include <string>

namespace Cli {

namespace {
bool is_true_like(std::string_view value) {
  return value == "1" || value == "true" || value == "TRUE" || value == "yes" ||
         value == "YES" || value == "on" || value == "ON";
}

bool is_false_like(std::string_view value) {
  return value == "0" || value == "false" || value == "FALSE" ||
         value == "no" || value == "NO" || value == "off" || value == "OFF";
}
} // namespace

std::optional<std::string_view>
ParsedArgs::resolve_flag(std::string_view flag) const {
  auto it = flags_.find(flag);
  if (it != flags_.end()) {
    return it->second;
  }
  return std::nullopt;
}

std::optional<long long> ParsedArgs::parse_integer(std::string_view value) {
  long long result = 0;
  const char *begin = value.data();
  const char *end = value.data() + value.size();
  auto parsed = std::from_chars(begin, end, result);
  if (parsed.ec != std::errc{} || parsed.ptr != end) {
    return std::nullopt;
  }
  return result;
}

std::optional<double> ParsedArgs::parse_floating(std::string_view value) {
  std::string temp(value);
  char *finish = nullptr;
  const double result = std::strtod(temp.c_str(), &finish);
  if (finish == temp.c_str() || *finish != '\0') {
    return std::nullopt;
  }
  return result;
}

std::optional<bool> ParsedArgs::get_bool(std::string_view flag) const {
  auto value = resolve_flag(flag);
  if (!value) {
    return std::nullopt;
  }
  if (is_true_like(*value)) {
    return true;
  }
  if (is_false_like(*value)) {
    return false;
  }
  return std::nullopt;
}

std::optional<int> ParsedArgs::get_int(std::string_view flag) const {
  auto value = resolve_flag(flag);
  if (!value) {
    return std::nullopt;
  }
  auto parsed = parse_integer(*value);
  if (!parsed || *parsed < std::numeric_limits<int>::min() ||
      *parsed > std::numeric_limits<int>::max()) {
    return std::nullopt;
  }
  return static_cast<int>(*parsed);
}

std::optional<double> ParsedArgs::get_double(std::string_view flag) const {
  auto value = resolve_flag(flag);
  if (!value) {
    return std::nullopt;
  }
  return parse_floating(*value);
}

std::optional<std::string_view>
ParsedArgs::get_positional_named(std::string_view name) const {
  auto it = std::find(positional_names_.begin(), positional_names_.end(), name);
  if (it == positional_names_.end()) {
    return std::nullopt;
  }
  const std::size_t index =
      static_cast<std::size_t>(it - positional_names_.begin());
  if (index >= positionals_.size()) {
    return std::nullopt;
  }
  return positionals_[index];
}

bool ParsedArgs::is(std::string_view command) const {
  return command_path_.size() == 1 && command_path_.front() == command;
}

bool ParsedArgs::is(std::initializer_list<std::string_view> path) const {
  return is(std::vector<std::string_view>(path));
}

bool ParsedArgs::is(const std::vector<std::string_view> &path) const {
  return command_path_ == path;
}

} // namespace Cli
