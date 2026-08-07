#include "help_formatter.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include "command_resolver.hpp"

namespace Cli {

namespace {

std::string join_command_path(const std::vector<std::string_view> &path) {
  std::string out;

  for (std::size_t i = 0; i < path.size(); ++i) {
    if (i != 0) {
      out += ' ';
    }

    out += std::string(path[i]);
  }

  return out;
}

std::string join_positional_usage(const std::vector<std::string_view> &names) {
  std::string out;

  for (std::string_view name : names) {
    out += " <";
    out += std::string(name);
    out += '>';
  }

  return out;
}

std::string option_usage(const Option &opt) {
  std::string out;

  const auto names = option_names(opt);

  for (std::size_t i = 0; i < names.size(); ++i) {
    if (i != 0) {
      out += ", ";
    }

    out += std::string(names[i]);
  }

  if (opt.has_value) {
    out += " <";
    out += std::string(opt.value_name.empty() ? "value" : opt.value_name);
    out += '>';
  }

  return out;
}

void append_option_line(std::string &out, const Option &opt) {
  const std::string flag_column = "  " + option_usage(opt);

  out += flag_column;

  if (flag_column.length() < 34) {
    out += std::string(34 - flag_column.length(), ' ');
  } else {
    out += "  ";
  }

  out += std::string(opt.description);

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

  out += '\n';
}

bool has_help_option(const std::vector<Option> &options) {
  for (const Option &opt : options) {
    for (std::string_view name : option_names(opt)) {
      if (name == "-h" || name == "--help") {
        return true;
      }
    }
  }

  return false;
}

} // namespace

std::string format_help(const Command &root, std::string_view program_name,
                        const std::vector<std::string_view> &help_path) {
  CommandResolver resolver(root);

  const auto chain = resolver.scope_chain(help_path);
  const Command *scope = chain.back();

  std::vector<std::string_view> resolved_path;
  resolved_path.reserve(chain.size());

  for (std::size_t i = 1; i < chain.size(); ++i) {
    resolved_path.push_back(chain[i]->name);
  }

  const bool scoped = chain.size() > 1;

  const std::string program = program_name.empty() ? std::string("<program>")
                                                   : std::string(program_name);

  std::string out;

  out += "Usage: ";
  out += program;

  if (scoped) {
    out += ' ';
    out += join_command_path(resolved_path);
    out += " [options]";

    if (!scope->subcommands.empty()) {
      out += " [command]";
    }

    out += join_positional_usage(scope->positional_names);
  } else {
    if (!root.subcommands.empty()) {
      out += " [global options] <command> [options]";
    } else {
      out += " [options]";
    }

    out += join_positional_usage(root.positional_names);
  }

  out += "\n";

  if (!scope->description.empty()) {
    out += '\n';
    out += std::string(scope->description);
    out += '\n';
  }

  out += '\n';

  out += "Global Options:\n";

  if (!has_help_option(root.options)) {
    out += "  -h, --help                     Display this help menu\n";
  }

  for (const Option &opt : root.options) {
    append_option_line(out, opt);
  }

  out += '\n';

  for (std::size_t i = 1; i < chain.size(); ++i) {
    const Command *cmd = chain[i];

    if (cmd->options.empty()) {
      continue;
    }

    out += "Options for ";
    out += std::string(cmd->name);
    out += ":\n";

    for (const Option &opt : cmd->options) {
      append_option_line(out, opt);
    }

    out += '\n';
  }

  const Command *commands_scope = scope;

  if (!commands_scope->subcommands.empty()) {
    out += "Commands:\n";

    std::vector<std::string_view> categories;
    categories.reserve(commands_scope->subcommands.size());

    for (const Command &cmd : commands_scope->subcommands) {
      if (std::find(categories.begin(), categories.end(), cmd.category) ==
          categories.end()) {
        categories.push_back(cmd.category);
      }
    }

    for (std::string_view category : categories) {
      if (!category.empty()) {
        out += std::string(category);
        out += ":\n";
      }

      for (const Command &cmd : commands_scope->subcommands) {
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

        out += std::string(cmd.description);

        if (!cmd.default_subcommand.empty()) {
          out += " [default: ";
          out += std::string(cmd.default_subcommand);
          out += ']';
        }

        out += '\n';
      }

      out += '\n';
    }
  }

  return out;
}

} // namespace Cli
