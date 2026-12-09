module;

#include <format>
#include <string_view>

export module cli;

export import :types;
export import :args;
export import :parser;
export import :helpers;

export template <>
struct std::formatter<Cli::ValidationError> : std::formatter<std::string_view> {
  auto format(const Cli::ValidationError &err, std::format_context &ctx) const {
    return std::formatter<std::string_view>::format(Cli::formatError(err), ctx);
  }
};

export template <>
struct std::formatter<Cli::ParseError> : std::formatter<std::string_view> {
  auto format(const Cli::ParseError &err, std::format_context &ctx) const {
    if (!err.message.empty()) {
      return std::formatter<std::string_view>::format(err.message, ctx);
    }
    return std::formatter<std::string_view>::format(Cli::formatError(err), ctx);
  }
};

export template <>
struct std::formatter<Cli::ParseStatus> : std::formatter<std::string_view> {
  auto format(Cli::ParseStatus status, std::format_context &ctx) const {
    std::string_view name = "Unknown";
    switch (status) {
    case Cli::ParseStatus::None:
      name = "None";
      break;
    case Cli::ParseStatus::HelpRequested:
      name = "HelpRequested";
      break;
    case Cli::ParseStatus::UnknownArgument:
      name = "UnknownArgument";
      break;
    case Cli::ParseStatus::UnknownCommand:
      name = "UnknownCommand";
      break;
    case Cli::ParseStatus::MissingValue:
      name = "MissingValue";
      break;
    case Cli::ParseStatus::MissingRequired:
      name = "MissingRequired";
      break;
    case Cli::ParseStatus::MissingCommand:
      name = "MissingCommand";
      break;
    case Cli::ParseStatus::InvalidValue:
      name = "InvalidValue";
      break;
    default:
      name = "Unknown";
      break;
    }
    return std::formatter<std::string_view>::format(name, ctx);
  }
};
