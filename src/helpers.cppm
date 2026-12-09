module;

#include <functional>
#include <initializer_list>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

export module cli:helpers;

import :types;

namespace Cli::detail {

constexpr std::string_view trim_leading_dashes(std::string_view s) noexcept {
  while (s.starts_with('-')) {
    s.remove_prefix(1);
  }
  return s;
}

constexpr std::string_view trim_spaces(std::string_view s) noexcept {
  while (!s.empty() && s.front() == ' ') {
    s.remove_prefix(1);
  }
  while (!s.empty() && s.back() == ' ') {
    s.remove_suffix(1);
  }
  return s;
}

constexpr bool is_single_long_token(std::string_view s) noexcept {
  return s.starts_with("--") || (!s.starts_with('-') && s.length() >= 2) ||
         (s.starts_with('-') && s.length() > 2);
}

constexpr std::pair<std::string_view, std::string_view>
parse_flag_spec(std::string_view spec) noexcept {
  spec = trim_spaces(spec);
  const auto sep = spec.find_first_of(",| ");
  if (sep == std::string_view::npos) {
    if (is_single_long_token(spec)) {
      return {"", spec};
    }
    return {spec, ""};
  }

  const std::string_view first = trim_spaces(spec.substr(0, sep));
  std::string_view second = spec.substr(sep + 1);
  while (!second.empty() &&
         (second.front() == ' ' || second.front() == ',' ||
          second.front() == '|')) {
    second.remove_prefix(1);
  }
  second = trim_spaces(second);

  if (second.empty()) {
    if (is_single_long_token(first)) {
      return {"", first};
    }
    return {first, ""};
  }

  const auto bare_first = trim_leading_dashes(first);
  const auto bare_second = trim_leading_dashes(second);
  if (first.starts_with("--") ||
      (!second.starts_with("--") && bare_first.length() > bare_second.length())) {
    return {second, first};
  }
  return {first, second};
}

} // namespace Cli::detail

export namespace Cli {

// ============================================================================
// OptionBuilder — Modern C++23 Fluent Builder using Deducing this
// ============================================================================

class OptionBuilder {
private:
  Option opt_{};

public:
  constexpr explicit OptionBuilder(Option opt) : opt_(std::move(opt)) {}

  constexpr auto &&short_flag(this auto &&self, std::string_view s) noexcept {
    self.opt_.short_flag = s;
    return std::forward<decltype(self)>(self);
  }

  constexpr auto &&long_flag(this auto &&self, std::string_view l) noexcept {
    self.opt_.long_flag = l;
    return std::forward<decltype(self)>(self);
  }

  constexpr auto &&description(this auto &&self,
                               std::string_view desc) noexcept {
    self.opt_.description = desc;
    return std::forward<decltype(self)>(self);
  }

  constexpr auto &&default_to(this auto &&self,
                              std::string_view def) noexcept {
    self.opt_.default_value = def;
    return std::forward<decltype(self)>(self);
  }

  constexpr auto &&env(this auto &&self, std::string_view var) noexcept {
    self.opt_.env_var = var;
    return std::forward<decltype(self)>(self);
  }

  constexpr auto &&named(this auto &&self, std::string_view name) noexcept {
    self.opt_.value_name = name;
    return std::forward<decltype(self)>(self);
  }

  constexpr auto &&required(this auto &&self, bool req = true) noexcept {
    self.opt_.is_required = req;
    return std::forward<decltype(self)>(self);
  }

  constexpr auto &&alias(this auto &&self, std::string_view a) {
    self.opt_.aliases.push_back(a);
    return std::forward<decltype(self)>(self);
  }

  constexpr auto &&has_value(this auto &&self, bool v = true) noexcept {
    self.opt_.has_value = v;
    return std::forward<decltype(self)>(self);
  }

  constexpr operator Option() const & { return opt_; }
  constexpr operator Option() && { return std::move(opt_); }
  [[nodiscard]] constexpr Option build(this auto &&self) {
    return std::forward_like<decltype(self)>(self.opt_);
  }
  [[nodiscard]] constexpr const Option &get() const noexcept { return opt_; }
};

// ============================================================================
// Core Factory Helpers: flag() and param()
// ============================================================================

[[nodiscard]] constexpr OptionBuilder flag(std::string_view flag_spec,
                                           std::string_view description = "") {
  auto [s, l] = detail::parse_flag_spec(flag_spec);
  return OptionBuilder(Option{
      .short_flag = s,
      .long_flag = l,
      .description = description,
      .has_value = false,
  });
}

[[nodiscard]] constexpr OptionBuilder param(std::string_view flag_spec,
                                            std::string_view description = "",
                                            std::string_view value_name = "value") {
  auto [s, l] = detail::parse_flag_spec(flag_spec);
  return OptionBuilder(Option{
      .short_flag = s,
      .long_flag = l,
      .description = description,
      .value_name = value_name,
      .has_value = true,
  });
}

// ============================================================================
// Standard Common Flags Presets (namespace flags)
// ============================================================================

namespace flags {

[[nodiscard]] constexpr OptionBuilder
verbose(std::string_view description = "Enable verbose output") {
  return flag("-v, --verbose", description);
}

[[nodiscard]] constexpr OptionBuilder
quiet(std::string_view description = "Suppress non-error output") {
  return flag("-q, --quiet", description);
}

[[nodiscard]] constexpr OptionBuilder
version(std::string_view description = "Print version information") {
  return flag("-V, --version", description);
}

[[nodiscard]] constexpr OptionBuilder
debug(std::string_view description = "Enable debug logging and diagnostics") {
  return flag("--debug", description);
}

[[nodiscard]] constexpr OptionBuilder
dry_run(std::string_view description = "Simulate action without executing changes") {
  return flag("-n, --dry-run", description);
}

[[nodiscard]] constexpr OptionBuilder
force(std::string_view description = "Force operation without prompting for confirmation") {
  return flag("-f, --force", description);
}

[[nodiscard]] constexpr OptionBuilder
yes(std::string_view description = "Automatically answer yes to all prompts") {
  return flag("-y, --yes", description);
}

[[nodiscard]] constexpr OptionBuilder
config(std::string_view default_file = "",
       std::string_view description = "Configuration file path") {
  auto b = param("-c, --config", description, "file");
  if (!default_file.empty()) {
    b.default_to(default_file);
  }
  return b;
}

[[nodiscard]] constexpr OptionBuilder
output(std::string_view default_path = "",
       std::string_view description = "Output file or directory path") {
  auto b = param("-o, --output", description, "path");
  if (!default_path.empty()) {
    b.default_to(default_path);
  }
  return b;
}

[[nodiscard]] constexpr OptionBuilder
port(std::string_view default_port = "",
     std::string_view description = "Network port number") {
  auto b = param("-p, --port", description, "port");
  if (!default_port.empty()) {
    b.default_to(default_port);
  }
  return b;
}

[[nodiscard]] constexpr OptionBuilder
jobs(std::string_view default_jobs = "",
     std::string_view description = "Number of parallel worker jobs") {
  auto b = param("-j, --jobs", description, "count");
  if (!default_jobs.empty()) {
    b.default_to(default_jobs);
  }
  return b;
}

} // namespace flags

// ============================================================================
// CommandBuilder — Modern C++23 Fluent Builder using Deducing this
// ============================================================================

class CommandBuilder {
private:
  Command cmd_{};

public:
  explicit CommandBuilder(Command c) : cmd_(std::move(c)) {}

  auto &&description(this auto &&self, std::string_view desc) noexcept {
    self.cmd_.description = desc;
    return std::forward<decltype(self)>(self);
  }

  auto &&category(this auto &&self, std::string_view cat) noexcept {
    self.cmd_.category = cat;
    return std::forward<decltype(self)>(self);
  }

  auto &&default_subcommand(this auto &&self, std::string_view sub) noexcept {
    self.cmd_.default_subcommand = sub;
    return std::forward<decltype(self)>(self);
  }

  auto &&positional(this auto &&self, std::string_view name) {
    self.cmd_.positional_names.push_back(name);
    return std::forward<decltype(self)>(self);
  }

  auto &&positionals(this auto &&self,
                     std::initializer_list<std::string_view> names) {
    self.cmd_.positional_names.insert(self.cmd_.positional_names.end(),
                                     names.begin(), names.end());
    return std::forward<decltype(self)>(self);
  }

  auto &&positionals(this auto &&self,
                     std::span<const std::string_view> names) {
    self.cmd_.positional_names.insert(self.cmd_.positional_names.end(),
                                     names.begin(), names.end());
    return std::forward<decltype(self)>(self);
  }

  auto &&required_positionals(this auto &&self, std::size_t count) noexcept {
    self.cmd_.required_positionals = count;
    return std::forward<decltype(self)>(self);
  }

  auto &&handler(this auto &&self, std::function<void(const ParsedArgs &)> h) {
    self.cmd_.handler = std::move(h);
    return std::forward<decltype(self)>(self);
  }

  auto &&options(this auto &&self, std::initializer_list<Option> opts) {
    self.cmd_.options.insert(self.cmd_.options.end(), opts.begin(), opts.end());
    return std::forward<decltype(self)>(self);
  }

  auto &&options(this auto &&self, std::span<const Option> opts) {
    self.cmd_.options.insert(self.cmd_.options.end(), opts.begin(), opts.end());
    return std::forward<decltype(self)>(self);
  }

  auto &&subcommands(this auto &&self, std::initializer_list<Command> subs) {
    self.cmd_.subcommands.insert(self.cmd_.subcommands.end(), subs.begin(),
                                 subs.end());
    return std::forward<decltype(self)>(self);
  }

  auto &&subcommands(this auto &&self, std::span<const Command> subs) {
    self.cmd_.subcommands.insert(self.cmd_.subcommands.end(), subs.begin(),
                                 subs.end());
    return std::forward<decltype(self)>(self);
  }

  operator Command() const & { return cmd_; }
  operator Command() && { return std::move(cmd_); }
  [[nodiscard]] Command build(this auto &&self) {
    return std::forward_like<decltype(self)>(self.cmd_);
  }
  [[nodiscard]] const Command &get() const noexcept { return cmd_; }
};

[[nodiscard]] inline CommandBuilder cmd(std::string_view name,
                                        std::string_view description = "") {
  return CommandBuilder(Command{
      .name = name,
      .description = description,
  });
}

} // namespace Cli
