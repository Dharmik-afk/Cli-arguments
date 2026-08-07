#pragma once

#include <array>
#include <cstddef>
#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>

#include "cli_types.hpp"
#include "parsed_args.hpp"

namespace Cli {

// ------------------------------------------------------------
// Compile-time option schema
// ------------------------------------------------------------

struct OptionSpec {
  static constexpr std::size_t MaxAliases = 8;

  std::string_view short_flag = "";
  std::string_view long_flag = "";

  std::array<std::string_view, MaxAliases> aliases{};
  std::size_t alias_count = 0;

  std::string_view description = "";
  std::string_view default_value = "";
  std::string_view env_var = "";
  std::string_view value_name = "value";

  bool has_value = false;
  bool is_required = false;

  ValueType value_type = ValueType::String;
};

class OptionBuilder {
  OptionSpec spec_{};

  constexpr void add_alias(std::string_view alias) {
    if (spec_.alias_count < OptionSpec::MaxAliases) {
      spec_.aliases[spec_.alias_count++] = alias;
    }
  }

public:
  constexpr OptionBuilder() = default;

  constexpr OptionBuilder(std::string_view long_flag) {
    spec_.long_flag = long_flag;
  }

  constexpr OptionBuilder(std::string_view short_flag,
                          std::string_view long_flag) {
    spec_.short_flag = short_flag;
    spec_.long_flag = long_flag;
  }

  [[nodiscard]] constexpr OptionBuilder
  description(std::string_view text) const {
    OptionBuilder builder = *this;
    builder.spec_.description = text;
    return builder;
  }

  [[nodiscard]] constexpr OptionBuilder
  value(std::string_view name = "value") const {
    OptionBuilder builder = *this;
    builder.spec_.has_value = true;
    builder.spec_.value_name = name;
    return builder;
  }

  [[nodiscard]] constexpr OptionBuilder
  default_value(std::string_view value) const {
    OptionBuilder builder = *this;
    builder.spec_.default_value = value;
    builder.spec_.has_value = true;
    return builder;
  }

  [[nodiscard]] constexpr OptionBuilder env(std::string_view name) const {
    OptionBuilder builder = *this;
    builder.spec_.env_var = name;
    return builder;
  }

  [[nodiscard]] constexpr OptionBuilder
  required(bool is_required = true) const {
    OptionBuilder builder = *this;
    builder.spec_.is_required = is_required;
    return builder;
  }

  [[nodiscard]] constexpr OptionBuilder boolean() const {
    OptionBuilder builder = *this;
    builder.spec_.value_type = ValueType::Boolean;
    return builder;
  }

  [[nodiscard]] constexpr OptionBuilder integer() const {
    OptionBuilder builder = *this;
    builder.spec_.value_type = ValueType::Integer;
    builder.spec_.has_value = true;
    return builder;
  }

  [[nodiscard]] constexpr OptionBuilder floating() const {
    OptionBuilder builder = *this;
    builder.spec_.value_type = ValueType::Floating;
    builder.spec_.has_value = true;
    return builder;
  }

  [[nodiscard]] constexpr OptionBuilder string() const {
    OptionBuilder builder = *this;
    builder.spec_.value_type = ValueType::String;
    builder.spec_.has_value = true;
    return builder;
  }

  [[nodiscard]] constexpr OptionBuilder alias(std::string_view alias) const {
    OptionBuilder builder = *this;
    builder.add_alias(alias);
    return builder;
  }

  template <class... Aliases>
  [[nodiscard]] constexpr OptionBuilder aliases(Aliases... aliases) const {
    static_assert(
        (std::is_convertible_v<Aliases, std::string_view> && ...),
        "aliases() arguments must be convertible to std::string_view");

    OptionBuilder builder = *this;
    (builder.add_alias(std::string_view(aliases)), ...);
    return builder;
  }

  constexpr operator OptionSpec() const { return spec_; }
};

constexpr OptionBuilder option(std::string_view long_flag) {
  return OptionBuilder{long_flag};
}

constexpr OptionBuilder option(std::string_view short_flag,
                               std::string_view long_flag) {
  return OptionBuilder{short_flag, long_flag};
}

// ------------------------------------------------------------
// Compile-time command schema
// ------------------------------------------------------------

struct CommandSpec {
  static constexpr std::size_t MaxOptions = 32;
  static constexpr std::size_t MaxSubcommands = 32;
  static constexpr std::size_t MaxPositionalNames = 8;

  std::string_view name = "";
  std::string_view description = "";
  std::string_view category = "";
  std::string_view default_subcommand = "";

  std::size_t required_positionals = 0;

  std::array<OptionSpec, MaxOptions> options{};
  std::size_t option_count = 0;

  std::array<const CommandSpec *, MaxSubcommands> subcommands{};
  std::size_t subcommand_count = 0;

  std::array<std::string_view, MaxPositionalNames> positional_names{};
  std::size_t positional_name_count = 0;

  void (*handler)(const ParsedArgs &) = nullptr;

  constexpr void add_option(const OptionSpec &option) {
    if (option_count < MaxOptions) {
      options[option_count++] = option;
    }
  }

  constexpr void add_subcommand(const CommandSpec *command) {
    if (subcommand_count < MaxSubcommands) {
      subcommands[subcommand_count++] = command;
    }
  }

  constexpr void add_positional_name(std::string_view name) {
    if (positional_name_count < MaxPositionalNames) {
      positional_names[positional_name_count++] = name;
    }
  }
};

class CommandBuilder {
  CommandSpec spec_{};

public:
  constexpr CommandBuilder(std::string_view name,
                           std::string_view description) {
    spec_.name = name;
    spec_.description = description;
  }

  [[nodiscard]] constexpr CommandBuilder
  category(std::string_view category) const {
    CommandBuilder builder = *this;
    builder.spec_.category = category;
    return builder;
  }

  [[nodiscard]] constexpr CommandBuilder
  default_subcommand(std::string_view name) const {
    CommandBuilder builder = *this;
    builder.spec_.default_subcommand = name;
    return builder;
  }

  [[nodiscard]] constexpr CommandBuilder
  required_positionals(std::size_t count) const {
    CommandBuilder builder = *this;
    builder.spec_.required_positionals = count;
    return builder;
  }

  [[nodiscard]] constexpr CommandBuilder
  required_positional(std::size_t count) const {
    return required_positionals(count);
  }

  [[nodiscard]] constexpr CommandBuilder
  positional_name(std::string_view name) const {
    CommandBuilder builder = *this;
    builder.spec_.add_positional_name(name);
    return builder;
  }

  template <class... Names>
  [[nodiscard]] constexpr CommandBuilder
  positional_names(Names... names) const {
    static_assert(
        (std::is_convertible_v<Names, std::string_view> && ...),
        "positional_names() arguments must be convertible to std::string_view");

    CommandBuilder builder = *this;
    (builder.spec_.add_positional_name(std::string_view(names)), ...);
    return builder;
  }

  [[nodiscard]] constexpr CommandBuilder
  option(const OptionSpec &option) const {
    CommandBuilder builder = *this;
    builder.spec_.add_option(option);
    return builder;
  }

  template <class... Options>
  [[nodiscard]] constexpr CommandBuilder options(Options... options) const {
    static_assert(
        (std::is_convertible_v<Options, OptionSpec> && ...),
        "options() arguments must be OptionSpec or convertible to OptionSpec");

    CommandBuilder builder = *this;
    (builder.spec_.add_option(options), ...);
    return builder;
  }

  template <class Cmd>
  [[nodiscard]] constexpr CommandBuilder subcommand(Cmd &&command) const {
    static_assert(
        std::is_lvalue_reference_v<Cmd &&>,
        "subcommand() requires an existing constexpr CommandSpec object. "
        "Define it first: constexpr CommandSpec build = cmd(...);");

    static_assert(std::is_same_v<std::remove_cvref_t<Cmd>, CommandSpec>,
                  "subcommand() requires a CommandSpec object");

    CommandBuilder builder = *this;
    builder.spec_.add_subcommand(std::addressof(command));
    return builder;
  }

  template <class... Commands>
  [[nodiscard]] constexpr CommandBuilder
  subcommands(Commands &&...commands) const {
    static_assert(
        (std::is_lvalue_reference_v<Commands &&> && ...),
        "subcommands() requires existing constexpr CommandSpec objects. "
        "Define them first and pass them by name.");

    static_assert(
        (std::is_same_v<std::remove_cvref_t<Commands>, CommandSpec> && ...),
        "subcommands() requires CommandSpec objects");

    CommandBuilder builder = *this;
    (builder.spec_.add_subcommand(std::addressof(commands)), ...);
    return builder;
  }

  [[nodiscard]] constexpr CommandBuilder
  handler(void (*handler_function)(const ParsedArgs &)) const {
    CommandBuilder builder = *this;
    builder.spec_.handler = handler_function;
    return builder;
  }

  constexpr operator CommandSpec() const { return spec_; }
};

constexpr CommandBuilder cmd(std::string_view name,
                             std::string_view description) {
  return CommandBuilder{name, description};
}

// ------------------------------------------------------------
// Convert compile-time schema to runtime Command
// ------------------------------------------------------------

inline Option to_option(const OptionSpec &spec) {
  Option option;

  option.short_flag = spec.short_flag;
  option.long_flag = spec.long_flag;
  option.description = spec.description;
  option.default_value = spec.default_value;
  option.env_var = spec.env_var;
  option.value_name = spec.value_name;
  option.has_value = spec.has_value;
  option.is_required = spec.is_required;
  option.value_type = spec.value_type;

  option.aliases.clear();

  for (std::size_t i = 0; i < spec.alias_count; ++i) {
    option.aliases.push_back(spec.aliases[i]);
  }

  return option;
}

inline Command to_command(const CommandSpec &spec) {
  Command command;

  command.name = spec.name;
  command.description = spec.description;
  command.category = spec.category;
  command.default_subcommand = spec.default_subcommand;
  command.required_positionals = spec.required_positionals;
  command.handler = spec.handler;

  command.positional_names.clear();

  for (std::size_t i = 0; i < spec.positional_name_count; ++i) {
    command.positional_names.push_back(spec.positional_names[i]);
  }

  command.options.clear();

  for (std::size_t i = 0; i < spec.option_count; ++i) {
    command.options.push_back(to_option(spec.options[i]));
  }

  command.subcommands.clear();

  for (std::size_t i = 0; i < spec.subcommand_count; ++i) {
    if (spec.subcommands[i] != nullptr) {
      command.subcommands.push_back(to_command(*spec.subcommands[i]));
    }
  }

  return command;
}

} // namespace Cli
