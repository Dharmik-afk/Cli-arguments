module;

#include <algorithm>
#include <cstdlib>
#include <expected>
#include <format>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

module cli;

namespace Cli {

namespace {

struct FlagToken {
  std::string_view name;
  std::string_view value;
  bool has_inline_value = false;
};

constexpr std::string_view strip_leading_dashes(std::string_view s) noexcept {
  while (s.starts_with('-')) {
    s.remove_prefix(1);
  }
  return s;
}

constexpr bool is_short_flag_spec(std::string_view name) noexcept {
  return name.length() == 1 || (name.length() == 2 && name.front() == '-');
}

std::optional<FlagToken> split_flag_assignment(std::string_view arg) {
  const auto eq = arg.find('=');
  if (eq == std::string_view::npos) {
    return FlagToken{arg, {}, false};
  }
  if (eq == 0) {
    return std::nullopt;
  }
  return FlagToken{arg.substr(0, eq), arg.substr(eq + 1), true};
}

std::string join_command_path(std::span<const std::string_view> path) {
  std::string out;
  for (std::size_t i = 0; i < path.size(); ++i) {
    if (i != 0) {
      out += ' ';
    }
    out += path[i];
  }
  return out;
}

std::string join_positional_usage(std::span<const std::string_view> names) {
  std::string out;
  for (const auto name : names) {
    std::format_to(std::back_inserter(out), " <{}>", name);
  }
  return out;
}

std::string format_flag_name(std::string_view name, bool is_short) {
  if (name.empty()) {
    return "";
  }
  if (is_short) {
    if (name.starts_with('-')) {
      return std::string(name);
    }
    return std::format("-{}", name);
  }
  if (name.starts_with("--")) {
    return std::string(name);
  }
  if (name.starts_with('-')) {
    return std::format("-{}", name);
  }
  return std::format("--{}", name);
}

std::string_view primary_option_name(const Option &opt) noexcept {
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

std::string option_usage(const Option &opt) {
  std::vector<std::string> names;
  names.reserve(2 + opt.aliases.size());
  if (!opt.short_flag.empty()) {
    names.push_back(format_flag_name(opt.short_flag, true));
  }
  if (!opt.long_flag.empty()) {
    names.push_back(format_flag_name(opt.long_flag, false));
  }
  for (std::string_view alias : opt.aliases) {
    names.push_back(format_flag_name(alias, is_short_flag_spec(alias)));
  }

  std::string out;
  for (std::size_t i = 0; i < names.size(); ++i) {
    if (i != 0) {
      out += ", ";
    }
    out += names[i];
  }
  if (opt.has_value) {
    std::format_to(std::back_inserter(out), " <{}>",
                   opt.value_name.empty() ? "value" : opt.value_name);
  }
  return out;
}

void append_option_line(std::string &out, const Option &opt) {
  const std::string flag_col = std::format("  {}", option_usage(opt));
  out += flag_col;
  if (flag_col.length() < 34) {
    out.append(34 - flag_col.length(), ' ');
  } else {
    out += "  ";
  }

  out += opt.description;
  if (!opt.env_var.empty()) {
    std::format_to(std::back_inserter(out), " [env: {}]", opt.env_var);
  }
  if (!opt.default_value.empty()) {
    std::format_to(std::back_inserter(out), " [default: {}]",
                   opt.default_value);
  }
  if (opt.is_required) {
    out += " [required]";
  }
  out += '\n';
}

const Command *resolve_by_path(const Command &root,
                               std::span<const std::string_view> path) {
  const Command *scope = &root;
  for (std::string_view name : path) {
    auto it = std::ranges::find_if(
        scope->subcommands,
        [&](const Command &cmd) { return cmd.name == name; });
    if (it == scope->subcommands.end()) {
      return &root;
    }
    scope = &(*it);
  }
  return scope;
}

std::string format_help_menu(const Command &root,
                             std::string_view program_name,
                             std::span<const std::string_view> help_path,
                             const Command *scope) {
  const bool scoped = scope && scope != &root;
  const std::string_view prog = program_name.empty() ? "<program>" : program_name;

  std::string out;
  if (scoped) {
    std::format_to(std::back_inserter(out), "Usage: {} {} [options]{}\n\n",
                   prog, join_command_path(help_path),
                   join_positional_usage(scope->positional_names));
  } else if (!root.subcommands.empty()) {
    std::format_to(std::back_inserter(out),
                   "Usage: {} [global options] <command> [options]{}\n\n", prog,
                   join_positional_usage(root.positional_names));
  } else {
    std::format_to(std::back_inserter(out), "Usage: {} [options]{}\n\n", prog,
                   join_positional_usage(root.positional_names));
  }

  if (!root.options.empty()) {
    out += "Global Options:\n";
    std::format_to(std::back_inserter(out), "  {:<32}{}\n", "--help",
                   "Display this help menu");
    for (const auto &opt : root.options) {
      append_option_line(out, opt);
    }
    out += '\n';
  } else {
    out += "Options:\n";
    std::format_to(std::back_inserter(out), "  {:<32}{}\n\n", "--help",
                   "Display this help menu");
  }

  if (scoped && !scope->options.empty()) {
    out += "Command Options:\n";
    for (const auto &opt : scope->options) {
      append_option_line(out, opt);
    }
    out += '\n';
  }

  const Command *commands_scope = scoped ? scope : &root;
  if (commands_scope && !commands_scope->subcommands.empty()) {
    out += "Commands:\n";

    std::vector<std::string_view> categories;
    categories.reserve(commands_scope->subcommands.size());
    for (const auto &cmd : commands_scope->subcommands) {
      if (std::ranges::find(categories, cmd.category) == categories.end()) {
        categories.push_back(cmd.category);
      }
    }

    for (const auto &category : categories) {
      if (!category.empty()) {
        std::format_to(std::back_inserter(out), "{}:\n", category);
      }
      for (const auto &cmd : commands_scope->subcommands) {
        if (cmd.category != category) {
          continue;
        }
        out += "  ";
        out += cmd.name;
        if (cmd.name.length() < 22) {
          out.append(22 - cmd.name.length(), ' ');
        } else {
          out += "  ";
        }
        out += cmd.description;
        if (!cmd.default_subcommand.empty()) {
          std::format_to(std::back_inserter(out), " [default: {}]",
                         cmd.default_subcommand);
        }
        out += '\n';
      }
      out += '\n';
    }
  }

  return out;
}

std::string_view missing_positional_name(const Command &scope,
                                         std::size_t index) noexcept {
  if (index < scope.positional_names.size()) {
    return scope.positional_names[index];
  }
  return "positional";
}

std::string format_parse_error_text(ParseStatus status,
                                    std::string_view ctx,
                                    std::string_view program_name) {
  const std::string_view prog =
      program_name.empty() ? "<program>" : program_name;

  switch (status) {
  case ParseStatus::MissingCommand:
    return std::format(
        "error: missing command\nTry '{} --help' for more information.\n",
        prog);
  case ParseStatus::UnknownCommand:
    return std::format(
        "error: unknown command '{}'\nTry '{} --help' for more information.\n",
        ctx, prog);
  case ParseStatus::UnknownArgument:
    return std::format(
        "error: unrecognized option '{}'\nTry '{} --help' for more "
        "information.\n",
        ctx, prog);
  case ParseStatus::MissingValue:
    return std::format(
        "error: option '{}' requires an argument\nTry '{} --help' for more "
        "information.\n",
        ctx, prog);
  case ParseStatus::MissingRequired:
    return std::format(
        "error: missing required '{}'\nTry '{} --help' for more "
        "information.\n",
        ctx, prog);
  case ParseStatus::InvalidValue:
    return std::format(
        "error: invalid value '{}'\nTry '{} --help' for more information.\n",
        ctx, prog);
  case ParseStatus::HelpRequested:
  case ParseStatus::None:
  default:
    return "";
  }
}

std::string format_help_for_error(const Command &root, const ParseError &err) {
  const Command *scope = resolve_by_path(root, err.help_path);
  if (err.help_path.empty() && !root.default_subcommand.empty()) {
    const std::string_view def_path[] = {root.default_subcommand};
    scope = resolve_by_path(root, def_path);
  }
  return format_help_menu(root, err.program_name, err.help_path, scope);
}

} // namespace

std::string formatError(const ValidationError &err) {
  std::string out;

  switch (err.type) {
  case ErrorType::OutOfRange:
    out = std::format("error: option '{}': '{}' is out of range", err.flag,
                      err.value);
    if (!err.context.empty()) {
      std::format_to(std::back_inserter(out), " ({})", err.context);
    }
    break;

  case ErrorType::InvalidType:
    out = std::format("error: option '{}': '{}' is not a valid {}", err.flag,
                      err.value, err.context);
    break;

  case ErrorType::Conflict:
    out = std::format("error: option '{}' cannot be used with option '{}'",
                      err.flag, err.context);
    break;

  case ErrorType::Generic:
  default:
    out = std::format("error: option '{}': {}", err.flag, err.context);
    break;
  }

  out += "\n\tTry '--help' for more information.\n";
  return out;
}

std::string formatError(const ParseError &err) {
  if (!err.message.empty()) {
    return err.message;
  }
  return format_parse_error_text(err.status, err.context, err.program_name);
}

ArgsParser::ArgsParser(std::vector<Option> schema)
    : root_{"", "", "", "", {}, 0, {}, std::move(schema), {}} {}

ArgsParser::ArgsParser(Command root_command) : root_(std::move(root_command)) {}

bool ArgsParser::is_flag(std::string_view arg) const {
  return arg.starts_with('-');
}

const Option *ArgsParser::find_option(const std::vector<Option> &options,
                                      std::string_view arg) const {
  auto matches = [](std::string_view schema_flag, std::string_view input,
                    bool is_short) {
    const std::string_view bare_schema = strip_leading_dashes(schema_flag);
    if (bare_schema.empty() || input.empty()) {
      return false;
    }
    if (is_short) {
      return input.starts_with('-') && !input.starts_with("--") &&
             input.length() == 2 && bare_schema == input.substr(1);
    }
    return input.starts_with("--") && input.length() > 2 &&
           bare_schema == input.substr(2);
  };

  auto it = std::ranges::find_if(options, [&](const Option &opt) {
    if (matches(opt.short_flag, arg, true) ||
        matches(opt.long_flag, arg, false)) {
      return true;
    }
    return std::ranges::any_of(opt.aliases, [&](std::string_view alias) {
      return matches(alias, arg, is_short_flag_spec(alias));
    });
  });
  return it == options.end() ? nullptr : &(*it);
}

const Command *ArgsParser::find_subcommand(const Command &scope,
                                           std::string_view arg) const {
  auto it = std::ranges::find_if(
      scope.subcommands, [&](const Command &cmd) { return cmd.name == arg; });
  return it == scope.subcommands.end() ? nullptr : &(*it);
}

const Command *
ArgsParser::resolve_command(const std::vector<std::string_view> &path) const {
  return resolve_by_path(root_, path);
}

std::vector<const Option *> ArgsParser::collect_effective_options(
    std::span<const Command *const> scope_chain) const {
  std::vector<const Option *> result;
  std::size_t total = 0;
  for (const Command *cmd : scope_chain) {
    total += cmd->options.size();
  }
  result.reserve(total);

  for (const Command *cmd : scope_chain) {
    for (const auto &opt : cmd->options) {
      result.push_back(&opt);
    }
  }

  return result;
}

void ArgsParser::record_flag(
    std::unordered_map<std::string_view, std::string_view> &flags,
    const Option &opt, std::string_view value) const {
  auto store = [&](std::string_view name) {
    if (name.empty()) {
      return;
    }
    flags[name] = value;
    const std::string_view bare = strip_leading_dashes(name);
    if (!bare.empty()) {
      flags[bare] = value;
    }
  };

  store(opt.short_flag);
  store(opt.long_flag);
  for (std::string_view alias : opt.aliases) {
    store(alias);
  }
}

bool ArgsParser::is_option_missing(
    const Option &opt,
    const std::unordered_map<std::string_view, std::string_view> &flags) const {
  auto check = [&](std::string_view name) {
    if (name.empty()) {
      return false;
    }
    if (flags.contains(name)) {
      return true;
    }
    const std::string_view bare = strip_leading_dashes(name);
    return !bare.empty() && flags.contains(bare);
  };

  if (check(opt.short_flag) || check(opt.long_flag)) {
    return false;
  }
  return std::ranges::none_of(opt.aliases, check);
}

void ArgsParser::apply_fallbacks(
    std::span<const Command *const> scope_chain,
    std::unordered_map<std::string_view, std::string_view> &flags) const {
  for (const auto *opt : collect_effective_options(scope_chain)) {
    if (!is_option_missing(*opt, flags)) {
      continue;
    }

    if (!opt->env_var.empty()) {
      if (const char *env = std::getenv(std::string(opt->env_var).c_str());
          env && *env) {
        record_flag(flags, *opt, std::string_view(env));
        continue;
      }
    }

    if (!opt->default_value.empty()) {
      record_flag(flags, *opt, opt->default_value);
    }
  }
}

std::vector<std::string_view>
ArgsParser::positional_names_for(const Command &scope) const {
  return scope.positional_names;
}

std::expected<ParsedArgs, ParseError>
ArgsParser::parse_internal(std::string_view prog_name,
                           std::span<const std::string_view> tokens) const {
  auto make_error = [&](ParseStatus st, std::string_view ctx = "",
                        std::vector<std::string_view> help_path = {}) {
    return std::unexpected(ParseError{
        .status = st,
        .context = ctx,
        .program_name = prog_name,
        .help_path = std::move(help_path),
    });
  };

  if (tokens.empty()) {
    const Command *fallback = nullptr;
    if (!root_.default_subcommand.empty()) {
      fallback = find_subcommand(root_, root_.default_subcommand);
    }

    if (!fallback && !root_.subcommands.empty()) {
      return make_error(ParseStatus::MissingCommand);
    }

    std::vector<const Command *> scope_chain{&root_};
    std::vector<std::string_view> selected_path;
    const Command *final_scope = &root_;
    if (fallback) {
      scope_chain.push_back(fallback);
      selected_path.push_back(fallback->name);
      final_scope = fallback;
      while (!final_scope->default_subcommand.empty()) {
        const Command *nested_default =
            find_subcommand(*final_scope, final_scope->default_subcommand);
        if (!nested_default) {
          break;
        }
        scope_chain.push_back(nested_default);
        selected_path.push_back(nested_default->name);
        final_scope = nested_default;
      }
    }

    std::unordered_map<std::string_view, std::string_view> flags;
    apply_fallbacks(scope_chain, flags);

    for (const Option *opt : collect_effective_options(scope_chain)) {
      if (is_option_missing(*opt, flags) && opt->is_required) {
        return make_error(ParseStatus::MissingRequired,
                          primary_option_name(*opt));
      }
    }

    if (final_scope->required_positionals > 0) {
      return make_error(ParseStatus::MissingRequired,
                        missing_positional_name(*final_scope, 0));
    }

    return ParsedArgs(prog_name, std::move(selected_path), std::move(flags), {},
                      positional_names_for(*final_scope));
  }

  std::unordered_map<std::string_view, std::string_view> accumulated_flags;
  std::vector<std::string_view> accumulated_positionals;
  std::vector<std::string_view> selected_command_path;
  std::vector<const Command *> scope_chain{&root_};

  const Command *explicit_scope = &root_;
  bool explicit_command_selected = false;
  const Command *default_scope = nullptr;
  if (!root_.default_subcommand.empty()) {
    default_scope = find_subcommand(root_, root_.default_subcommand);
  }

  for (std::size_t i = 0; i < tokens.size(); ++i) {
    const std::string_view current_arg = tokens[i];

    if (current_arg == "--help") {
      std::vector<std::string_view> help_path;
      if (explicit_command_selected) {
        help_path = selected_command_path;
      } else if (default_scope) {
        help_path = {default_scope->name};
      }
      return make_error(ParseStatus::HelpRequested, "", std::move(help_path));
    }

    if (is_flag(current_arg)) {
      auto token = split_flag_assignment(current_arg);
      if (!token) {
        return make_error(ParseStatus::UnknownArgument, current_arg);
      }

      const Option *opt = nullptr;
      for (const Command *cmd : scope_chain | std::views::reverse) {
        opt = find_option(cmd->options, token->name);
        if (opt) {
          break;
        }
      }
      if (!opt && !explicit_command_selected && default_scope) {
        opt = find_option(default_scope->options, token->name);
      }

      if (!opt) {
        return make_error(ParseStatus::UnknownArgument, token->name);
      }

      if (opt->has_value) {
        if (token->has_inline_value) {
          record_flag(accumulated_flags, *opt, token->value);
        } else {
          if (i + 1 >= tokens.size()) {
            return make_error(ParseStatus::MissingValue, token->name);
          }
          const std::string_view value = tokens[++i];
          record_flag(accumulated_flags, *opt, value);
        }
      } else {
        if (token->has_inline_value) {
          return make_error(ParseStatus::UnknownArgument, current_arg);
        }
        record_flag(accumulated_flags, *opt, "true");
      }
      continue;
    }

    const Command *next = find_subcommand(*explicit_scope, current_arg);
    if (next) {
      explicit_scope = next;
      explicit_command_selected = true;
      selected_command_path.push_back(next->name);
      scope_chain.push_back(next);
      continue;
    }

    if (!explicit_command_selected && !root_.subcommands.empty() &&
        !default_scope) {
      return make_error(ParseStatus::UnknownCommand, current_arg);
    }

    accumulated_positionals.push_back(current_arg);
  }

  const Command *final_scope = explicit_command_selected
                                   ? explicit_scope
                                   : (default_scope ? default_scope : &root_);
  if (!explicit_command_selected && default_scope) {
    selected_command_path.push_back(default_scope->name);
    scope_chain.push_back(default_scope);
  }

  while (!final_scope->default_subcommand.empty()) {
    const Command *nested_default =
        find_subcommand(*final_scope, final_scope->default_subcommand);
    if (!nested_default) {
      break;
    }
    scope_chain.push_back(nested_default);
    selected_command_path.push_back(nested_default->name);
    final_scope = nested_default;
  }

  apply_fallbacks(scope_chain, accumulated_flags);

  for (const Option *opt : collect_effective_options(scope_chain)) {
    if (is_option_missing(*opt, accumulated_flags) && opt->is_required) {
      return make_error(ParseStatus::MissingRequired,
                        primary_option_name(*opt));
    }
  }

  if (accumulated_positionals.size() < final_scope->required_positionals) {
    return make_error(
        ParseStatus::MissingRequired,
        missing_positional_name(*final_scope, accumulated_positionals.size()));
  }

  return ParsedArgs(prog_name, std::move(selected_command_path),
                    std::move(accumulated_flags),
                    std::move(accumulated_positionals),
                    positional_names_for(*final_scope));
}

std::optional<ParsedArgs> ArgsParser::sync_legacy_result(
    std::expected<ParsedArgs, ParseError> &&result) const {
  if (result) {
    status_ = ParseStatus::None;
    problem_context_ = "";
    program_name_ = result->program_name();
    help_path_.clear();
    return std::move(*result);
  }

  const auto &err = result.error();
  status_ = err.status;
  problem_context_ = err.context;
  program_name_ = err.program_name;
  help_path_ = err.help_path;
  return std::nullopt;
}

std::expected<ParsedArgs, ParseError> ArgsParser::finalize_expected(
    std::expected<ParsedArgs, ParseError> &&result) const {
  if (!result) {
    auto &err = result.error();
    if (err.is_help()) {
      err.message = format_help_for_error(root_, err);
    } else {
      err.message =
          format_parse_error_text(err.status, err.context, err.program_name);
    }
  }
  return std::move(result);
}

std::expected<ParsedArgs, ParseError>
ArgsParser::parse_expected(int argc, char **argv) const {
  const std::string_view prog_name =
      (argc > 0 && argv && argv[0]) ? std::string_view(argv[0]) : "";
  std::vector<std::string_view> tokens;
  if (argc > 1 && argv) {
    tokens.reserve(static_cast<std::size_t>(argc - 1));
    for (int i = 1; i < argc; ++i) {
      if (argv[i]) {
        tokens.emplace_back(argv[i]);
      }
    }
  }
  return finalize_expected(parse_internal(prog_name, tokens));
}

std::expected<ParsedArgs, ParseError>
ArgsParser::parse_expected(std::span<const std::string_view> args) const {
  if (args.empty()) {
    return finalize_expected(parse_internal("", {}));
  }
  return finalize_expected(parse_internal(args.front(), args.subspan(1)));
}

std::expected<ParsedArgs, ParseError>
ArgsParser::parse_expected(std::initializer_list<std::string_view> args) const {
  return parse_expected(
      std::span<const std::string_view>(args.begin(), args.size()));
}

std::optional<ParsedArgs> ArgsParser::parse(int argc, char **argv) const {
  const std::string_view prog_name =
      (argc > 0 && argv && argv[0]) ? std::string_view(argv[0]) : "";
  std::vector<std::string_view> tokens;
  if (argc > 1 && argv) {
    tokens.reserve(static_cast<std::size_t>(argc - 1));
    for (int i = 1; i < argc; ++i) {
      if (argv[i]) {
        tokens.emplace_back(argv[i]);
      }
    }
  }
  return sync_legacy_result(parse_internal(prog_name, tokens));
}

std::optional<ParsedArgs>
ArgsParser::parse(std::span<const std::string_view> args) const {
  if (args.empty()) {
    return sync_legacy_result(parse_internal("", {}));
  }
  return sync_legacy_result(parse_internal(args.front(), args.subspan(1)));
}

std::optional<ParsedArgs>
ArgsParser::parse(std::initializer_list<std::string_view> args) const {
  return parse(std::span<const std::string_view>(args.begin(), args.size()));
}

bool ArgsParser::dispatch(const ParsedArgs &args) const {
  const Command *scope = resolve_command(args.command_path());
  if (scope && scope->handler) {
    scope->handler(args);
    return true;
  }
  return false;
}

std::string handleError(const ArgsParser &parser) {
  const ParseError err{
      .status = parser.get_status(),
      .context = parser.get_context(),
      .program_name = parser.get_program_name(),
      .help_path = parser.get_help_path(),
  };

  if (err.is_help()) {
    return format_help_for_error(parser.get_root_command(), err);
  }

  return format_parse_error_text(err.status, err.context, err.program_name);
}

} // namespace Cli
