#include "args_parser.hpp"

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "value_conversion.hpp"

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

bool is_flag(std::string_view arg) {
  return arg.size() > 1 && arg.front() == '-';
}

bool is_help_flag(std::string_view arg) {
  return arg == "--help" || arg == "-h";
}

std::string_view missing_positional_name(const Command &scope,
                                         std::size_t index) {
  if (index < scope.positional_names.size()) {
    return scope.positional_names[index];
  }

  return "positional";
}

void enter_defaults(const CommandResolver &resolver,
                    std::vector<const Command *> &chain,
                    std::vector<std::string_view> &path) {
  while (true) {
    const Command *current = chain.back();

    if (current->default_subcommand.empty()) {
      break;
    }

    const Command *next =
        resolver.find_subcommand(*current, current->default_subcommand);

    if (!next) {
      break;
    }

    chain.push_back(next);
    path.push_back(next->name);
  }
}

} // namespace

ArgsParser::ArgsParser(std::vector<Option> schema) {
  root_.options = std::move(schema);
}

ArgsParser::ArgsParser(Command root_command) : root_(std::move(root_command)) {}

ParseResult ArgsParser::parse(int argc, char **argv) const {
  ParseResult result;

  const std::string_view program_name =
      (argc > 0 && argv[0]) ? std::string_view(argv[0]) : "";
  result.program_name = program_name;
  CommandResolver resolver(root_);

  const Command *root_default = nullptr;
  if (!root_.default_subcommand.empty()) {
    root_default = resolver.find_subcommand(root_, root_.default_subcommand);
  }

  auto finalize =
      [&](std::string_view program, const std::vector<const Command *> &chain,
          const std::vector<std::string_view> &path,
          std::unordered_map<std::string_view, std::string_view> values,
          std::vector<std::string_view> positionals

          ) -> ParseResult {
    ParseResult out;
    out.program_name = program;

    const Command *final_scope = chain.back();

    const bool final_has_valid_default =
        !final_scope->default_subcommand.empty() &&
        resolver.find_subcommand(*final_scope,
                                 final_scope->default_subcommand) != nullptr;

    // If the final command is a command group and no subcommand
    // was selected, report a missing subcommand error.
    //
    // Example:
    //   program repo
    //
    // where repo has subcommands but no handler and no default.
    if (!final_scope->subcommands.empty() && !final_scope->handler &&
        positionals.empty() && !final_has_valid_default) {
      out.status = ParseStatus::MissingCommand;
      out.context = final_scope->name;
      out.help_path = path;
      return out;
    }

    const auto effective = resolver.effective_options(chain);
    for (const Option *opt : effective) {
      const std::string_view canonical = primary_option_name(*opt);

      if (values.contains(canonical)) {
        continue;
      }

      if (!opt->env_var.empty()) {
        const std::string env_name(opt->env_var);

        if (const char *env = std::getenv(env_name.c_str()); env && *env) {
          values[canonical] = std::string_view(env);
          continue;
        }
      }

      if (!opt->default_value.empty()) {
        values[canonical] = opt->default_value;
      }
    }

    // Validate typed values.
    for (const Option *opt : effective) {
      const std::string_view canonical = primary_option_name(*opt);

      auto it = values.find(canonical);
      if (it == values.end()) {
        continue;
      }

      const std::string_view value = it->second;

      bool valid = true;
      std::string_view expected_type = "string";

      switch (opt->value_type) {
      case ValueType::Boolean:
        expected_type = "boolean";
        valid = is_true_like(value) || is_false_like(value);
        break;

      case ValueType::Integer:
        expected_type = "integer";
        valid = parse_integer(value).has_value();
        break;

      case ValueType::Floating:
        expected_type = "floating";
        valid = parse_floating(value).has_value();
        break;

      case ValueType::String:
      default:
        valid = true;
        break;
      }

      if (!valid) {
        ValidationError err;
        err.type = ErrorType::InvalidType;
        err.flag = canonical;
        err.value = value;
        err.context = expected_type;

        out.status = ParseStatus::InvalidValue;
        out.context = value;
        out.validation_error = err;

        return out;
      }
    }

    // Required options.
    for (const Option *opt : effective) {
      if (!opt->is_required) {
        continue;
      }

      const std::string_view canonical = primary_option_name(*opt);

      if (!values.contains(canonical)) {
        out.status = ParseStatus::MissingRequired;
        out.context = canonical;
        return out;
      }
    }

    // Required positionals.
    if (positionals.size() < final_scope->required_positionals) {
      out.status = ParseStatus::MissingRequired;
      out.context = missing_positional_name(*final_scope, positionals.size());
      return out;
    }

    // Build alias map.
    std::unordered_map<std::string_view, std::string_view> aliases;

    for (const Option *opt : effective) {
      const std::string_view canonical = primary_option_name(*opt);

      for (std::string_view name : option_names(*opt)) {
        if (!aliases.contains(name)) {
          aliases[name] = canonical;
        }
      }
    }

    ParsedArgs parsed(program, path, std::move(values), std::move(aliases),
                      std::move(positionals), final_scope->positional_names);

    out.status = ParseStatus::None;
    out.args = std::move(parsed);

    return out;
  };

  std::vector<const Command *> chain;
  chain.push_back(&root_);

  std::vector<std::string_view> path;

  // No arguments.
  if (argc <= 1) {
    enter_defaults(resolver, chain, path);

    if (path.empty() && !root_.subcommands.empty() &&
        root_.default_subcommand.empty()) {
      result.status = ParseStatus::MissingCommand;
      return result;
    }

    return finalize(program_name, chain, path,
                    std::unordered_map<std::string_view, std::string_view>{},
                    std::vector<std::string_view>{});
  }

  std::unordered_map<std::string_view, std::string_view> values;
  std::vector<std::string_view> positionals;

  bool positional_only = false;

  for (int i = 1; i < argc; ++i) {
    const std::string_view current_arg(argv[i]);

    if (!positional_only && current_arg == "--") {
      positional_only = true;
      continue;
    }

    if (!positional_only && is_help_flag(current_arg)) {
      result.status = ParseStatus::HelpRequested;

      std::vector<std::string_view> help_path = path;

      if (help_path.empty() && root_default) {
        help_path.push_back(root_default->name);
      }

      result.help_path = std::move(help_path);

      return result;
    }

    if (!positional_only && is_flag(current_arg)) {
      const auto token = split_flag_assignment(current_arg);

      if (!token) {
        result.status = ParseStatus::UnknownArgument;
        result.context = current_arg;
        return result;
      }

      std::vector<const Command *> lookup_chain = chain;

      // If no command has been selected yet and root has a default
      // command, allow default-command options before the command token.
      if (lookup_chain.size() == 1 && root_default) {
        lookup_chain.push_back(root_default);
      }

      const Option *opt = resolver.find_option(lookup_chain, token->name);

      if (!opt) {
        result.status = ParseStatus::UnknownArgument;
        result.context = token->name;
        return result;
      }

      const std::string_view canonical = primary_option_name(*opt);

      if (opt->has_value) {
        if (token->has_inline_value) {
          values[canonical] = token->value;
        } else {
          if (i + 1 >= argc) {
            result.status = ParseStatus::MissingValue;
            result.context = token->name;
            return result;
          }

          const std::string_view value(argv[++i]);
          values[canonical] = value;
        }
      } else {
        if (token->has_inline_value) {
          if (is_true_like(token->value)) {
            values[canonical] = "true";
          } else if (is_false_like(token->value)) {
            values[canonical] = "false";
          } else {
            result.status = ParseStatus::UnknownArgument;
            result.context = current_arg;
            return result;
          }
        } else {
          values[canonical] = "true";
        }
      }

      continue;
    }

    // Non-flag argument: subcommand or positional.
    bool processed = false;

    while (!processed) {
      const Command *current = chain.back();

      if (const Command *next =
              resolver.find_subcommand(*current, current_arg)) {
        chain.push_back(next);
        path.push_back(next->name);
        processed = true;
        continue;
      }

      if (!current->default_subcommand.empty()) {
        const Command *default_cmd =
            resolver.find_subcommand(*current, current->default_subcommand);

        if (default_cmd) {
          chain.push_back(default_cmd);
          path.push_back(default_cmd->name);

          // Reprocess the same argument in the default command scope.
          continue;
        }
      }

      // If a command has subcommands but does not declare positionals,
      // treat unknown non-flag tokens as unknown commands.
      if (!current->subcommands.empty() && current->positional_names.empty() &&
          current->required_positionals == 0) {
        result.status = ParseStatus::UnknownCommand;
        result.context = current_arg;
        return result;
      }

      positionals.push_back(current_arg);
      processed = true;
    }
  }

  enter_defaults(resolver, chain, path);

  if (path.empty() && !root_.subcommands.empty() &&
      root_.default_subcommand.empty() && positionals.empty()) {
    result.status = ParseStatus::MissingCommand;
    return result;
  }

  return finalize(program_name, chain, path, std::move(values),
                  std::move(positionals));
}

bool ArgsParser::dispatch(const ParsedArgs &args) const {
  CommandResolver resolver(root_);

  const Command *scope = resolver.resolve_path(args.command_path());

  if (!scope) {
    return false;
  }

  if (scope->handler) {
    scope->handler(args);
    return true;
  }

  return false;
}

} // namespace Cli
