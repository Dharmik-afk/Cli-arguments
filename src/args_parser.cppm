module;

#include <expected>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

export module cli:parser;

import :types;
import :args;

export namespace Cli {

class ArgsParser {
public:
  explicit ArgsParser(std::vector<Option> schema);
  explicit ArgsParser(Command root_command);

  [[nodiscard]] std::optional<ParsedArgs> parse(int argc, char **argv) const;
  [[nodiscard]] std::optional<ParsedArgs>
  parse(std::span<const std::string_view> args) const;
  [[nodiscard]] std::optional<ParsedArgs>
  parse(std::initializer_list<std::string_view> args) const;

  [[nodiscard]] std::expected<ParsedArgs, ParseError>
  parse_expected(int argc, char **argv) const;
  [[nodiscard]] std::expected<ParsedArgs, ParseError>
  parse_expected(std::span<const std::string_view> args) const;
  [[nodiscard]] std::expected<ParsedArgs, ParseError>
  parse_expected(std::initializer_list<std::string_view> args) const;

  bool dispatch(const ParsedArgs &args) const;

  [[nodiscard]] ParseStatus get_status() const noexcept { return status_; }
  [[nodiscard]] std::string_view get_context() const noexcept {
    return problem_context_;
  }
  [[nodiscard]] std::string_view get_program_name() const noexcept {
    return program_name_;
  }
  [[nodiscard]] const std::vector<std::string_view> &
  get_help_path() const noexcept {
    return help_path_;
  }
  [[nodiscard]] const Command &get_root_command() const noexcept {
    return root_;
  }
  [[nodiscard]] const std::vector<Option> &get_schema() const noexcept {
    return root_.options;
  }

private:
  Command root_;
  mutable ParseStatus status_ = ParseStatus::None;
  mutable std::string_view problem_context_ = "";
  mutable std::string_view program_name_ = "";
  mutable std::vector<std::string_view> help_path_;

  bool is_flag(std::string_view arg) const;
  const Option *find_option(const std::vector<Option> &options,
                            std::string_view arg) const;
  const Command *find_subcommand(const Command &scope,
                                 std::string_view arg) const;
  const Command *
  resolve_command(const std::vector<std::string_view> &path) const;
  std::vector<const Option *>
  collect_effective_options(std::span<const Command *const> scope_chain) const;
  void
  record_flag(std::unordered_map<std::string_view, std::string_view> &flags,
              const Option &opt, std::string_view value) const;
  bool
  is_option_missing(const Option &opt,
                    const std::unordered_map<std::string_view, std::string_view>
                        &flags) const;
  void apply_fallbacks(
      std::span<const Command *const> scope_chain,
      std::unordered_map<std::string_view, std::string_view> &flags) const;
  std::vector<std::string_view>
  positional_names_for(const Command &scope) const;

  std::expected<ParsedArgs, ParseError>
  parse_internal(std::string_view prog_name,
                 std::span<const std::string_view> tokens) const;
  std::optional<ParsedArgs>
  sync_legacy_result(std::expected<ParsedArgs, ParseError> &&result) const;
  std::expected<ParsedArgs, ParseError>
  finalize_expected(std::expected<ParsedArgs, ParseError> &&result) const;
};

[[nodiscard]] std::string handleError(const ArgsParser &parser);

} // namespace Cli
