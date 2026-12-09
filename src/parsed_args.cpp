module;

#include <algorithm>
#include <charconv>
#include <expected>
#include <initializer_list>
#include <limits>
#include <optional>
#include <ranges>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

module cli;

namespace Cli {

namespace {

bool is_true_like(std::string_view value) noexcept {
  return value == "1" || value == "true" || value == "TRUE" || value == "yes" ||
         value == "YES" || value == "on" || value == "ON";
}

bool is_false_like(std::string_view value) noexcept {
  return value == "0" || value == "false" || value == "FALSE" ||
         value == "no" || value == "NO" || value == "off" || value == "OFF";
}

std::string_view option_label(const Option &opt) noexcept {
  if (!opt.long_flag.empty()) {
    return opt.long_flag;
  }
  if (!opt.short_flag.empty()) {
    return opt.short_flag;
  }
  if (!opt.aliases.empty()) {
    return opt.aliases.front();
  }
  return "<option>";
}

std::expected<std::string_view, ValidationError>
expect_raw(std::optional<std::string_view> val, std::string_view flag_name) {
  if (!val) {
    return std::unexpected(ValidationError{
        .type = ErrorType::Generic,
        .flag = flag_name,
        .context = "option was not provided",
    });
  }
  return *val;
}

std::expected<bool, ValidationError>
parse_bool_value(std::string_view value, std::string_view flag_name) {
  if (is_true_like(value)) {
    return true;
  }
  if (is_false_like(value)) {
    return false;
  }
  return std::unexpected(ValidationError{
      .type = ErrorType::InvalidType,
      .flag = flag_name,
      .value = value,
      .context = "boolean",
  });
}

std::expected<int, ValidationError>
parse_int_value(std::string_view value, std::string_view flag_name) {
  if (value.empty()) {
    return std::unexpected(ValidationError{
        .type = ErrorType::InvalidType,
        .flag = flag_name,
        .value = value,
        .context = "integer",
    });
  }

  long long parsed = 0;
  const char *begin = value.data();
  const char *end = value.data() + value.size();
  const auto [ptr, ec] = std::from_chars(begin, end, parsed);

  if (ptr != end || (ec != std::errc{} && ec != std::errc::result_out_of_range)) {
    return std::unexpected(ValidationError{
        .type = ErrorType::InvalidType,
        .flag = flag_name,
        .value = value,
        .context = "integer",
    });
  }

  if (ec == std::errc::result_out_of_range ||
      parsed < std::numeric_limits<int>::min() ||
      parsed > std::numeric_limits<int>::max()) {
    return std::unexpected(ValidationError{
        .type = ErrorType::OutOfRange,
        .flag = flag_name,
        .value = value,
        .context = "int",
    });
  }

  return static_cast<int>(parsed);
}

std::expected<double, ValidationError>
parse_double_value(std::string_view value, std::string_view flag_name) {
  if (value.empty()) {
    return std::unexpected(ValidationError{
        .type = ErrorType::InvalidType,
        .flag = flag_name,
        .value = value,
        .context = "floating-point number",
    });
  }

  double parsed = 0.0;
  const char *begin = value.data();
  const char *end = value.data() + value.size();
  const auto [ptr, ec] = std::from_chars(begin, end, parsed);

  if (ptr != end || (ec != std::errc{} && ec != std::errc::result_out_of_range)) {
    return std::unexpected(ValidationError{
        .type = ErrorType::InvalidType,
        .flag = flag_name,
        .value = value,
        .context = "floating-point number",
    });
  }

  if (ec == std::errc::result_out_of_range) {
    return std::unexpected(ValidationError{
        .type = ErrorType::OutOfRange,
        .flag = flag_name,
        .value = value,
        .context = "double",
    });
  }

  return parsed;
}

template <typename T>
std::optional<T> to_optional(std::expected<T, ValidationError> &&res) noexcept {
  if (res) {
    return *res;
  }
  return std::nullopt;
}

} // namespace

ParsedArgs::ParsedArgs(
    std::string_view program_name, std::vector<std::string_view> command_path,
    std::unordered_map<std::string_view, std::string_view> flags,
    std::vector<std::string_view> positionals,
    std::vector<std::string_view> positional_names)
    : program_name_(program_name), command_path_(std::move(command_path)),
      flags_(std::move(flags)), positionals_(std::move(positionals)),
      positional_names_(std::move(positional_names)) {}

std::optional<std::string_view>
ParsedArgs::resolve_flag(std::string_view flag) const {
  if (auto it = flags_.find(flag); it != flags_.end()) {
    return it->second;
  }
  if (flag.starts_with("--")) {
    if (auto it = flags_.find(flag.substr(2)); it != flags_.end()) {
      return it->second;
    }
  } else if (flag.starts_with('-')) {
    if (auto it = flags_.find(flag.substr(1)); it != flags_.end()) {
      return it->second;
    }
  }
  return std::nullopt;
}

std::optional<std::string_view>
ParsedArgs::resolve_option(const Option &opt) const {
  if (!opt.long_flag.empty()) {
    if (auto val = resolve_flag(opt.long_flag)) {
      return val;
    }
  }
  if (!opt.short_flag.empty()) {
    if (auto val = resolve_flag(opt.short_flag)) {
      return val;
    }
  }
  for (std::string_view alias : opt.aliases) {
    if (auto val = resolve_flag(alias)) {
      return val;
    }
  }
  return std::nullopt;
}

std::optional<std::string_view> ParsedArgs::get(std::string_view flag) const {
  return resolve_flag(flag);
}

std::optional<std::string_view> ParsedArgs::get(const Option &opt) const {
  return resolve_option(opt);
}

std::optional<std::string_view>
ParsedArgs::get_string(std::string_view flag) const {
  return resolve_flag(flag);
}

std::optional<std::string_view>
ParsedArgs::get_string(const Option &opt) const {
  return resolve_option(opt);
}

std::expected<std::string_view, ValidationError>
ParsedArgs::expect_string(std::string_view flag) const {
  return expect_raw(resolve_flag(flag), flag);
}

std::expected<std::string_view, ValidationError>
ParsedArgs::expect_string(const Option &opt) const {
  return expect_raw(resolve_option(opt), option_label(opt));
}

std::expected<bool, ValidationError>
ParsedArgs::expect_bool(std::string_view flag) const {
  return expect_string(flag).and_then(
      [&](std::string_view v) { return parse_bool_value(v, flag); });
}

std::expected<bool, ValidationError>
ParsedArgs::expect_bool(const Option &opt) const {
  const auto label = option_label(opt);
  return expect_string(opt).and_then(
      [&](std::string_view v) { return parse_bool_value(v, label); });
}

std::expected<int, ValidationError>
ParsedArgs::expect_int(std::string_view flag) const {
  return expect_string(flag).and_then(
      [&](std::string_view v) { return parse_int_value(v, flag); });
}

std::expected<int, ValidationError>
ParsedArgs::expect_int(const Option &opt) const {
  const auto label = option_label(opt);
  return expect_string(opt).and_then(
      [&](std::string_view v) { return parse_int_value(v, label); });
}

std::expected<double, ValidationError>
ParsedArgs::expect_double(std::string_view flag) const {
  return expect_string(flag).and_then(
      [&](std::string_view v) { return parse_double_value(v, flag); });
}

std::expected<double, ValidationError>
ParsedArgs::expect_double(const Option &opt) const {
  const auto label = option_label(opt);
  return expect_string(opt).and_then(
      [&](std::string_view v) { return parse_double_value(v, label); });
}

bool ParsedArgs::has(std::string_view flag) const {
  return resolve_flag(flag).has_value();
}

bool ParsedArgs::has(const Option &opt) const {
  return resolve_option(opt).has_value();
}

std::optional<bool> ParsedArgs::get_bool(std::string_view flag) const {
  return to_optional(expect_bool(flag));
}

std::optional<bool> ParsedArgs::get_bool(const Option &opt) const {
  return to_optional(expect_bool(opt));
}

std::optional<int> ParsedArgs::get_int(std::string_view flag) const {
  return to_optional(expect_int(flag));
}

std::optional<int> ParsedArgs::get_int(const Option &opt) const {
  return to_optional(expect_int(opt));
}

std::optional<double> ParsedArgs::get_double(std::string_view flag) const {
  return to_optional(expect_double(flag));
}

std::optional<double> ParsedArgs::get_double(const Option &opt) const {
  return to_optional(expect_double(opt));
}

std::optional<std::string_view>
ParsedArgs::get_positional(std::size_t index) const {
  if (index < positionals_.size()) {
    return positionals_[index];
  }
  return std::nullopt;
}

std::optional<std::string_view>
ParsedArgs::get_positional_named(std::string_view name) const {
  auto it = std::ranges::find(positional_names_, name);
  if (it == positional_names_.end()) {
    return std::nullopt;
  }
  const std::size_t index =
      static_cast<std::size_t>(std::distance(positional_names_.begin(), it));
  if (index >= positionals_.size()) {
    return std::nullopt;
  }
  return positionals_[index];
}

bool ParsedArgs::is(std::string_view command) const {
  return command_path_.size() == 1 && command_path_.front() == command;
}

bool ParsedArgs::is(std::initializer_list<std::string_view> path) const {
  return is(std::span<const std::string_view>(path.begin(), path.size()));
}

bool ParsedArgs::is(std::span<const std::string_view> path) const {
  return std::ranges::equal(command_path_, path);
}

bool ParsedArgs::is(const std::vector<std::string_view> &path) const {
  return command_path_ == path;
}

} // namespace Cli
