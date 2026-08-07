#include "error_formatter.hpp"

#include <string>

#include "help_formatter.hpp"

namespace Cli {

std::string format_parse_error(const Command &root, const ParseResult &result) {
  if (result.status == ParseStatus::None) {
    return "";
  }

  if (result.status == ParseStatus::HelpRequested) {
    return format_help(root, result.program_name, result.help_path);
  }

  const std::string program = result.program_name.empty()
                                  ? std::string("<program>")
                                  : std::string(result.program_name);

  const std::string try_line =
      "Try '" + program + " --help' for more information.\n";

  const std::string context(result.context);

  switch (result.status) {
  case ParseStatus::MissingCommand: {
    return "error: missing command\n" + try_line;
  }

  case ParseStatus::UnknownCommand: {
    if (context.empty()) {
      return "error: unknown command\n" + try_line;
    }

    return "error: unknown command '" + context + "'\n" + try_line;
  }

  case ParseStatus::UnknownArgument: {
    if (context.empty()) {
      return "error: unrecognized option\n" + try_line;
    }

    return "error: unrecognized option '" + context + "'\n" + try_line;
  }

  case ParseStatus::MissingValue: {
    if (context.empty()) {
      return "error: option requires an argument\n" + try_line;
    }

    return "error: option '" + context + "' requires an argument\n" + try_line;
  }

  case ParseStatus::MissingRequired: {
    if (context.empty()) {
      return "error: missing required argument\n" + try_line;
    }

    return "error: missing required '" + context + "'\n" + try_line;
  }

  case ParseStatus::InvalidValue: {
    if (result.validation_error.has_value()) {
      return formatError(*result.validation_error);
    }

    if (context.empty()) {
      return "error: invalid value\n" + try_line;
    }

    return "error: invalid value '" + context + "'\n" + try_line;
  }

  case ParseStatus::None:
  case ParseStatus::HelpRequested:
  default: {
    return "";
  }
  }
}

} // namespace Cli
