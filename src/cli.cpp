#include "cli.hpp"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <limits>
#include <string>

namespace Cli {

namespace {
struct FlagToken {
  std::string_view name;
  std::string_view value;
  bool has_inline_value = false;
};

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

bool is_true_like(std::string_view value) {
  return value == "1" || value == "true" || value == "TRUE" || value == "yes" ||
         value == "YES" || value == "on" || value == "ON";
}

bool is_false_like(std::string_view value) {
  return value == "0" || value == "false" || value == "FALSE" ||
         value == "no" || value == "NO" || value == "off" || value == "OFF";
}

std::string joinCommandPath(const std::vector<std::string_view> &path) {
  std::string out;
  for (size_t i = 0; i < path.size(); ++i) {
    if (i != 0) {
      out += ' ';
    }
    out += std::string(path[i]);
  }
  return out;
}

std::string joinPositionalUsage(const std::vector<std::string_view> &names) {
  std::string out;
  for (const auto name : names) {
    out += ' ';
    out += '<';
    out += std::string(name);
    out += '>';
  }
  return out;
}

std::vector<std::string_view> option_names(const Option &opt) {
  std::vector<std::string_view> names;
  if (!opt.short_flag.empty()) {
    names.push_back(opt.short_flag);
  }
  if (!opt.long_flag.empty()) {
    names.push_back(opt.long_flag);
  }
  names.insert(names.end(), opt.aliases.begin(), opt.aliases.end());
  return names;
}

std::string primary_option_name(const Option &opt) {
  if (!opt.long_flag.empty()) {
    return std::string(opt.long_flag);
  }
  if (!opt.short_flag.empty()) {
    return std::string(opt.short_flag);
  }
  if (!opt.aliases.empty()) {
    return std::string(opt.aliases.front());
  }
  return "<option>";
}

std::string option_usage(const Option &opt) {
  std::string out;
  auto names = option_names(opt);
  for (size_t i = 0; i < names.size(); ++i) {
    if (i != 0) {
      out += ", ";
    }
    out += std::string(names[i]);
  }
  if (opt.has_value) {
    out += " <";
    out += std::string(opt.value_name.empty() ? "value" : opt.value_name);
    out += ">";
  }
  return out;
}

void appendOptionLine(std::string &out, const Option &opt) {
  std::string flag_col = "  " + option_usage(opt);
  out += flag_col;
  if (flag_col.length() < 34) {
    out += std::string(34 - flag_col.length(), ' ');
  } else {
    out += "  ";
  }

  out += opt.description;
  if (!opt.env_var.empty()) {
    out += " [env: ";
    out += std::string(opt.env_var);
    out += ']';
  }
  if (!opt.default_value.empty()) {
    out += " [default: ";
    out += std::string(opt.default_value);
    out += ']';
  }
  if (opt.is_required) {
    out += " [required]";
  }
  out += "\n";
}

std::string format_help_menu(const ArgsParser &parser, const Command *scope) {
  const Command &root = parser.get_root_command();
  const bool scoped = scope && scope != &root;

  std::string out;
  out += "Usage: ";
  out += parser.get_program_name().empty()
             ? "<program>"
             : std::string(parser.get_program_name());

  if (scoped) {
    out += " ";
    out += joinCommandPath(parser.get_help_path());
    out += joinPositionalUsage(scope->positional_names);
    out += " [options]";
  } else if (!root.subcommands.empty()) {
    out += " [global options] <command> [options]";
  } else {
    out += " [options]";
  }

  out += joinPositionalUsage(scoped ? scope->positional_names
                                    : root.positional_names);
  out += "\n\n";

  if (!root.options.empty()) {
    out += "Global Options:\n";
    out += "  --help                       Display this help menu\n";
    for (const auto &opt : root.options) {
      appendOptionLine(out, opt);
    }
    out += "\n";
  } else {
    out += "Options:\n";
    out += "  --help                       Display this help menu\n\n";
  }

  if (scoped && !scope->options.empty()) {
    out += "Command Options:\n";
    for (const auto &opt : scope->options) {
      appendOptionLine(out, opt);
    }
    out += "\n";
  }

  const Command *commands_scope = scoped ? scope : &root;
  if (commands_scope && !commands_scope->subcommands.empty()) {
    out += "Commands:\n";

    std::vector<std::string_view> categories;
    categories.reserve(commands_scope->subcommands.size());
    for (const auto &cmd : commands_scope->subcommands) {
      if (std::find(categories.begin(), categories.end(), cmd.category) ==
          categories.end()) {
        categories.push_back(cmd.category);
      }
    }

    for (const auto &category : categories) {
      if (!category.empty()) {
        out += std::string(category);
        out += ":\n";
      }
      for (const auto &cmd : commands_scope->subcommands) {
        if (cmd.category != category) {
          continue;
        }
        out += "  ";
        out += std::string(cmd.name);
        if (cmd.name.length() < 22) {
          out += std::string(22 - cmd.name.length(), ' ');
        } else {
          out += "  ";
        }
        out += cmd.description;
        if (!cmd.default_subcommand.empty()) {
          out += " [default: ";
          out += std::string(cmd.default_subcommand);
          out += ']';
        }
        out += "\n";
      }
      out += "\n";
    }
  }

  return out;
}

const Command *resolve_by_path(const Command &root,
                               const std::vector<std::string_view> &path) {
  const Command *scope = &root;
  for (std::string_view name : path) {
    auto it =
        std::find_if(scope->subcommands.begin(), scope->subcommands.end(),
                     [&](const Command &cmd) { return cmd.name == name; });
    if (it == scope->subcommands.end()) {
      return &root;
    }
    scope = &(*it);
  }
  return scope;
}

std::vector<std::string_view> command_positional_names(const Command &scope) {
  return scope.positional_names;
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

bool ArgsParser::is_flag(std::string_view arg) const {
  return arg.rfind('-', 0) == 0;
}

const Option *ArgsParser::find_option(const std::vector<Option> &options,
                                      std::string_view arg) const {
  auto it =
      std::find_if(options.begin(), options.end(), [&](const Option &opt) {
        if (opt.short_flag == arg || opt.long_flag == arg) {
          return true;
        }
        return std::find(opt.aliases.begin(), opt.aliases.end(), arg) !=
               opt.aliases.end();
      });
  return it == options.end() ? nullptr : &(*it);
}

const Command *ArgsParser::find_subcommand(const Command &scope,
                                           std::string_view arg) const {
  auto it = std::find_if(scope.subcommands.begin(), scope.subcommands.end(),
                         [&](const Command &cmd) { return cmd.name == arg; });
  return it == scope.subcommands.end() ? nullptr : &(*it);
}

const Command *
ArgsParser::resolve_command(const std::vector<std::string_view> &path) const {
  return resolve_by_path(root_, path);
}

std::vector<const Option *>
ArgsParser::collect_effective_options(const Command &scope) const {
  std::vector<const Option *> result;
  result.reserve(root_.options.size() + scope.options.size());

  for (const auto &opt : root_.options) {
    result.push_back(&opt);
  }

  if (&scope != &root_) {
    for (const auto &opt : scope.options) {
      result.push_back(&opt);
    }
  }

  return result;
}

void ArgsParser::record_flag(
    std::unordered_map<std::string_view, std::string_view> &flags,
    const Option &opt, std::string_view value) const {
  for (std::string_view name : option_names(opt)) {
    flags[name] = value;
  }
}

bool ArgsParser::is_option_missing(
    const Option &opt,
    const std::unordered_map<std::string_view, std::string_view> &flags) const {
  if (!opt.is_required) {
    return false;
  }
  for (std::string_view name : option_names(opt)) {
    if (flags.contains(name)) {
      return false;
    }
  }
  return true;
}

void ArgsParser::apply_fallbacks(
    const Command &scope,
    std::unordered_map<std::string_view, std::string_view> &flags) const {
  for (const auto *opt : collect_effective_options(scope)) {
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
  return command_positional_names(scope);
}

namespace {
std::string missing_positional_name(const Command &scope, std::size_t index) {
  if (index < scope.positional_names.size()) {
    return std::string(scope.positional_names[index]);
  }
  return "positional";
}
} // namespace

std::optional<ParsedArgs> ArgsParser::parse(int argc, char **argv) const {
  status_ = ParseStatus::None;
  problem_context_ = "";
  program_name_ = (argc > 0 && argv[0]) ? std::string_view(argv[0]) : "";
  help_path_.clear();

  if (argc <= 1) {
    const Command *fallback = nullptr;
    if (!root_.default_subcommand.empty()) {
      fallback = find_subcommand(root_, root_.default_subcommand);
    }

    if (!fallback && !root_.subcommands.empty()) {
      status_ = ParseStatus::MissingCommand;
      return std::nullopt;
    }

    const Command *final_scope = fallback ? fallback : &root_;
    std::unordered_map<std::string_view, std::string_view> flags;
    apply_fallbacks(*final_scope, flags);

    std::vector<std::string_view> selected_path;
    if (fallback) {
      selected_path = {fallback->name};
    }

    return ParsedArgs(program_name_, std::move(selected_path), std::move(flags),
                      {}, positional_names_for(*final_scope));
  }

  std::unordered_map<std::string_view, std::string_view> accumulated_flags;
  std::vector<std::string_view> accumulated_positionals;
  std::vector<std::string_view> selected_command_path;

  const Command *explicit_scope = &root_;
  bool explicit_command_selected = false;
  const Command *default_scope = nullptr;
  if (!root_.default_subcommand.empty()) {
    default_scope = find_subcommand(root_, root_.default_subcommand);
  }

  for (int i = 1; i < argc; ++i) {
    std::string_view current_arg(argv[i]);

    if (current_arg == "--help") {
      status_ = ParseStatus::HelpRequested;
      if (explicit_command_selected) {
        help_path_ = selected_command_path;
      } else if (default_scope) {
        help_path_ = {default_scope->name};
      }
      return std::nullopt;
    }

    if (is_flag(current_arg)) {
      auto token = split_flag_assignment(current_arg);
      if (!token) {
        status_ = ParseStatus::UnknownArgument;
        problem_context_ = current_arg;
        return std::nullopt;
      }

      const Option *opt = find_option(explicit_scope->options, token->name);
      if (!opt && !explicit_command_selected && default_scope) {
        opt = find_option(default_scope->options, token->name);
      }
      if (!opt) {
        opt = find_option(root_.options, token->name);
      }

      if (!opt) {
        status_ = ParseStatus::UnknownArgument;
        problem_context_ = token->name;
        return std::nullopt;
      }

      if (opt->has_value) {
        if (token->has_inline_value) {
          record_flag(accumulated_flags, *opt, token->value);
        } else {
          if (i + 1 >= argc) {
            status_ = ParseStatus::MissingValue;
            problem_context_ = token->name;
            return std::nullopt;
          }
          std::string_view value(argv[++i]);
          record_flag(accumulated_flags, *opt, value);
        }
      } else {
        if (token->has_inline_value) {
          status_ = ParseStatus::UnknownArgument;
          problem_context_ = current_arg;
          return std::nullopt;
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
      continue;
    }

    if (!explicit_command_selected && !root_.subcommands.empty() &&
        !default_scope) {
      status_ = ParseStatus::UnknownCommand;
      problem_context_ = current_arg;
      return std::nullopt;
    }

    accumulated_positionals.push_back(current_arg);
  }

  const Command *final_scope = explicit_command_selected
                                   ? explicit_scope
                                   : (default_scope ? default_scope : &root_);
  if (!explicit_command_selected && default_scope) {
    selected_command_path = {default_scope->name};
  }

  apply_fallbacks(*final_scope, accumulated_flags);

  for (const Option *opt : collect_effective_options(*final_scope)) {
    if (is_option_missing(*opt, accumulated_flags) && opt->is_required) {
      status_ = ParseStatus::MissingRequired;
      problem_context_ = primary_option_name(*opt);
      return std::nullopt;
    }
  }

  if (accumulated_positionals.size() < final_scope->required_positionals) {
    status_ = ParseStatus::MissingRequired;
    problem_context_ =
        missing_positional_name(*final_scope, accumulated_positionals.size());
    return std::nullopt;
  }

  return ParsedArgs(program_name_, std::move(selected_command_path),
                    std::move(accumulated_flags),
                    std::move(accumulated_positionals),
                    positional_names_for(*final_scope));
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
  auto status = parser.get_status();
  auto ctx = parser.get_context();

  if (status == ParseStatus::HelpRequested) {
    const Command *scope =
        resolve_by_path(parser.get_root_command(), parser.get_help_path());
    if (parser.get_help_path().empty() &&
        !parser.get_root_command().default_subcommand.empty()) {
      scope = resolve_by_path(parser.get_root_command(),
                              {parser.get_root_command().default_subcommand});
    }
    return format_help_menu(parser, scope);
  }

  if (status == ParseStatus::MissingCommand) {
    std::string out = "error: missing command\n";
    out += "Try '" +
           std::string(parser.get_program_name().empty()
                           ? "<program>"
                           : parser.get_program_name()) +
           " --help' for more information.\n";
    return out;
  }

  std::string out;
  if (status == ParseStatus::UnknownCommand) {
    out = "error: unknown command '" + std::string(ctx) + "'\n";
  } else if (status == ParseStatus::UnknownArgument) {
    out = "error: unrecognized option '" + std::string(ctx) + "'\n";
  } else if (status == ParseStatus::MissingValue) {
    out = "error: option '" + std::string(ctx) + "' requires an argument\n";
  } else if (status == ParseStatus::MissingRequired) {
    out = "error: missing required '" + std::string(ctx) + "'\n";
  } else if (status == ParseStatus::InvalidValue) {
    out = "error: invalid value '" + std::string(ctx) + "'\n";
  } else {
    return "";
  }

  out += "Try '" +
         std::string(parser.get_program_name().empty()
                         ? "<program>"
                         : parser.get_program_name()) +
         " --help' for more information.\n";
  return out;
}

} // namespace Cli
