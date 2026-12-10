#include <array>
#include <cmath>
#include <cstdlib>
#include <expected>
#include <format>
#include <print>
#include <source_location>
#include <span>
#include <string>
#include <string_view>
#include <vector>

import cli;

using namespace Cli;

namespace {

int g_failures = 0;

void check(bool condition, std::string_view expr,
           std::source_location loc = std::source_location::current()) {
  if (!condition) {
    ++g_failures;
    std::println(stderr, "CHECK FAILED at {}:{}: {}", loc.file_name(),
                 loc.line(), expr);
  }
}

} // namespace

#define CHECK(cond) check(static_cast<bool>(cond), #cond)

// Compile-time verification of C++23 constexpr flag/param/preset builders
constexpr Option kConstVerbose = flags::verbose();
constexpr Option kConstPort = flags::port("8080");
constexpr Option kConstRatio =
    param("-r, --ratio", "Ratio", "num").default_to("3.14").required();
constexpr Option kConstTwoChar = flag("id", "Identifier");

static_assert(kConstVerbose.short_flag == "-v");
static_assert(kConstVerbose.long_flag == "--verbose");
static_assert(!kConstVerbose.has_value);
static_assert(kConstPort.short_flag == "-p");
static_assert(kConstPort.long_flag == "--port");
static_assert(kConstPort.default_value == "8080");
static_assert(kConstPort.has_value);
static_assert(kConstRatio.is_required);
static_assert(kConstTwoChar.short_flag.empty());
static_assert(kConstTwoChar.long_flag == "id");

int main() {
  std::println("Running Cli-arguments C++23 unit test suite...");

  // 1. Fluent OptionBuilder with Deducing this + rvalue move build
  auto opt_b = flags::verbose()
                   .description("Custom verbose")
                   .alias("-d")
                   .alias("--diagnostic");
  Option opt = opt_b.build();
  CHECK(opt.short_flag == "-v");
  CHECK(opt.long_flag == "--verbose");
  CHECK(opt.description == "Custom verbose");
  CHECK(opt.aliases.size() == 2);

  Option moved_opt =
      param("id, -i", "Identifier").alias("--ident").named("key").build();
  CHECK(moved_opt.short_flag == "-i");
  CHECK(moved_opt.long_flag == "id");
  CHECK(moved_opt.value_name == "key");
  CHECK(moved_opt.aliases.size() == 1);

  // Malformed single-dash long flag spec shouldn't become a short flag
  constexpr Option bad_spec = flag("-verbose", "Bad spec");
  static_assert(bad_spec.short_flag.empty());
  static_assert(bad_spec.long_flag == "-verbose");

  // 2. CommandBuilder with Deducing this, initializer_list, and std::span
  std::array<std::string_view, 2> pos_span{"target", "profile"};
  std::array<Option, 1> opt_span{opt};
  auto cmd_b = cmd("build", "Build project")
                   .category("BuildOps")
                   .positionals(pos_span)
                   .required_positionals(1)
                   .options(opt_span);
  Command c = cmd_b.build();
  CHECK(c.name == "build");
  CHECK(c.category == "BuildOps");
  CHECK(c.positional_names.size() == 2);
  CHECK(c.required_positionals == 1);
  CHECK(c.options.size() == 1);

  // 3. Legacy parse(initializer_list) + span overloads
  ArgsParser parser(c);
  auto res1 = parser.parse({"app", "target_bin", "-v"});
  CHECK(res1.has_value());
  CHECK(res1->program_name() == "app");
  CHECK(res1->positional_count() == 1);
  CHECK(res1->get_positional(0) == "target_bin");
  CHECK(res1->get_positional_named("target") == "target_bin");
  CHECK(!res1->get_positional_named("profile").has_value());
  CHECK(res1->has(opt));
  CHECK(res1->has("-v"));
  CHECK(res1->has("v"));
  CHECK(res1->has("--verbose"));
  CHECK(res1->has("verbose"));
  CHECK(res1->has("-d"));

  std::vector<std::string_view> args_vec{"mycli", "out.exe", "release",
                                         "--diagnostic"};
  std::span<const std::string_view> args_span = args_vec;
  auto res2 = parser.parse(args_span);
  CHECK(res2.has_value());
  CHECK(res2->program_name() == "mycli");
  CHECK(res2->positional_count() == 2);
  CHECK(res2->get_positional(0) == "out.exe");
  CHECK(res2->get_positional(1) == "release");
  CHECK(res2->has("--diagnostic"));

  // 4. Dash rejection invariant (-verbose must fail even if schema has -verbose)
  auto res3 = parser.parse({"app", "-verbose"});
  CHECK(!res3.has_value());
  CHECK(parser.get_status() == ParseStatus::UnknownArgument);
  CHECK(parser.get_context() == "-verbose");

  ArgsParser bad_schema_parser(std::vector<Option>{bad_spec});
  auto bad_res = bad_schema_parser.parse_expected({"app", "-verbose"});
  CHECK(!bad_res.has_value());
  CHECK(bad_res.error().status == ParseStatus::UnknownArgument);

  // 5. Stateless std::expected parse_expected + monadic chaining
  auto exp_ok = parser.parse_expected({"app", "bin", "-v"});
  CHECK(exp_ok.has_value());
  auto mapped = exp_ok.transform(
      [](const ParsedArgs &a) { return a.get_positional(0).value_or(""); });
  CHECK(mapped.has_value() && *mapped == "bin");

  auto exp_err = parser.parse_expected({"app", "-verbose"});
  CHECK(!exp_err.has_value());
  CHECK(exp_err.error().status == ParseStatus::UnknownArgument);
  CHECK(!exp_err.error().is_help());
  CHECK(std::format("{}", exp_err.error())
            .find("unrecognized option '-verbose'") != std::string::npos);

  // 6. Help request and formatted menu alignment
  auto exp_help = parser.parse_expected({"app", "--help"});
  CHECK(!exp_help.has_value());
  CHECK(exp_help.error().is_help());
  const std::string help_text = std::format("{}", exp_help.error());
  CHECK(help_text.find("Usage: app [options] <target> <profile>") !=
        std::string::npos);
  CHECK(help_text.find("--help") != std::string::npos);
  CHECK(help_text.find("-v, --verbose") != std::string::npos);

  // 7. Schema without leading dashes + inline assignment + error cases
  const Option nodash_v{.short_flag = "v", .long_flag = "verbose"};
  const Option nodash_o{
      .short_flag = "o", .long_flag = "output", .has_value = true};
  ArgsParser nodash_parser({nodash_v, nodash_o});

  auto nd1 = nodash_parser.parse_expected({"app", "-v", "--output=dist"});
  CHECK(nd1.has_value());
  CHECK(nd1->has(nodash_v));
  CHECK(nd1->has("-v"));
  CHECK(nd1->has("v"));
  CHECK(nd1->has("--verbose"));
  CHECK(nd1->has("verbose"));
  CHECK(nd1->get(nodash_o) == "dist");
  CHECK(nd1->get("-o") == "dist");
  CHECK(nd1->get("--output") == "dist");

  auto nd_inline_bool = nodash_parser.parse_expected({"app", "--verbose=true"});
  CHECK(!nd_inline_bool.has_value());
  CHECK(nd_inline_bool.error().status == ParseStatus::UnknownArgument);

  auto nd_missing_val = nodash_parser.parse_expected({"app", "--output"});
  CHECK(!nd_missing_val.has_value());
  CHECK(nd_missing_val.error().status == ParseStatus::MissingValue);

  // 8. Value conversions (int, double, bool) with get_* and expect_*
  const Option port_opt = flags::port("8080");
  const Option ratio_opt = param("-r, --ratio", "Ratio").default_to("3.14");
  const Option enable_opt = param("-e, --enable", "Enable flag");
  const Option offset_opt = param("--offset", "Signed offset");
  const Command config_cmd =
      cmd("cfg").options({port_opt, ratio_opt, enable_opt, offset_opt});
  ArgsParser parser_cfg(config_cmd);

  auto res4 = parser_cfg.parse_expected(
      {"app", "-p", "9090", "--ratio", "2.718", "-e", "yes", "--offset", "-42"});
  CHECK(res4.has_value());
  CHECK(res4->get_int(port_opt) == 9090);
  CHECK(res4->get_int("-p") == 9090);
  CHECK(res4->get_int("port") == 9090);
  CHECK(res4->expect_int(port_opt).value() == 9090);
  CHECK(res4->expect_int(offset_opt).value() == -42);
  CHECK(res4->get_bool(enable_opt) == true);
  CHECK(res4->expect_bool(enable_opt).value() == true);
  CHECK(res4->get_double(ratio_opt).has_value());
  CHECK(std::abs(*res4->get_double(ratio_opt) - 2.718) < 1e-6);
  CHECK(std::abs(res4->expect_double(ratio_opt).value() - 2.718) < 1e-6);

  // Default values
  auto res5 = parser_cfg.parse_expected({"app"});
  CHECK(res5.has_value());
  CHECK(res5->get_int(port_opt) == 8080);
  CHECK(std::abs(*res5->get_double(ratio_opt) - 3.14) < 1e-6);
  CHECK(!res5->expect_bool(enable_opt).has_value());
  CHECK(res5->expect_bool(enable_opt).error().type == ErrorType::Generic);

  // InvalidType & OutOfRange via std::from_chars
  auto res_bad = parser_cfg.parse_expected(
      {"app", "-p", "99999999999999", "--ratio", " 3.14", "-e", "maybe",
       "--offset", "12abc"});
  CHECK(res_bad.has_value());

  auto p_err = res_bad->expect_int(port_opt);
  CHECK(!p_err.has_value());
  CHECK(p_err.error().type == ErrorType::OutOfRange);
  CHECK(std::format("{}", p_err.error()).find("is out of range") !=
        std::string::npos);

  auto r_err = res_bad->expect_double(ratio_opt);
  CHECK(!r_err.has_value());
  CHECK(r_err.error().type == ErrorType::InvalidType);
  CHECK(!res_bad->get_double(ratio_opt).has_value());

  auto e_err = res_bad->expect_bool(enable_opt);
  CHECK(!e_err.has_value());
  CHECK(e_err.error().type == ErrorType::InvalidType);

  auto o_err = res_bad->expect_int(offset_opt);
  CHECK(!o_err.has_value());
  CHECK(o_err.error().type == ErrorType::InvalidType);

  // 9. Environment variable fallback, required checks, nested subcommands, dispatch
  ::setenv("CLI_TEST_PORT", "7070", 1);
  bool dispatched = false;
  const Option env_port = flags::port("8080").env("CLI_TEST_PORT");
  const Option req_token = param("--token", "API token").required();

  Command add_cmd = cmd("add", "Add item")
                        .positional("item")
                        .required_positionals(1)
                        .options({req_token})
                        .handler([&](const ParsedArgs &a) {
                          dispatched = true;
                          CHECK(a.get_positional_named("item") == "widget");
                          CHECK(a.get_int(env_port) == 7070);
                          CHECK(a.get(req_token) == "secret");
                        });

  Command list_cmd = cmd("list", "List items").handler([&](const ParsedArgs &) {
    dispatched = true;
  });

  Command item_cmd = cmd("item", "Manage items")
                         .default_subcommand("list")
                         .options({env_port})
                         .subcommands({add_cmd, list_cmd});

  Command root_cmd = cmd("tool", "Tool")
                         .options({flags::quiet()})
                         .subcommands({item_cmd});

  ArgsParser tree_parser(root_cmd);

  // Nested explicit subcommand inheriting parent command option (env_port)
  auto tree_ok = tree_parser.parse_expected(
      {"tool", "item", "add", "widget", "--token", "secret"});
  CHECK(tree_ok.has_value());
  CHECK(tree_ok->is({"item", "add"}));
  CHECK(tree_ok->command_name() == "add");
  CHECK(tree_parser.dispatch(*tree_ok));
  CHECK(dispatched);

  // Nested default_subcommand fallback ("item" -> "item list")
  dispatched = false;
  auto tree_def = tree_parser.parse_expected({"tool", "item"});
  CHECK(tree_def.has_value());
  CHECK(tree_def->is({"item", "list"}));
  CHECK(tree_parser.dispatch(*tree_def));
  CHECK(dispatched);

  // Missing required option & missing required positional & missing/unknown command
  auto miss_opt = tree_parser.parse_expected({"tool", "item", "add", "widget"});
  CHECK(!miss_opt.has_value());
  CHECK(miss_opt.error().status == ParseStatus::MissingRequired);
  CHECK(miss_opt.error().context == "--token");

  auto miss_pos =
      tree_parser.parse_expected({"tool", "item", "add", "--token", "abc"});
  CHECK(!miss_pos.has_value());
  CHECK(miss_pos.error().status == ParseStatus::MissingRequired);
  CHECK(miss_pos.error().context == "item");

  auto miss_cmd = tree_parser.parse_expected({"tool"});
  CHECK(!miss_cmd.has_value());
  CHECK(miss_cmd.error().status == ParseStatus::MissingCommand);

  auto unk_cmd = tree_parser.parse_expected({"tool", "unknown"});
  CHECK(!unk_cmd.has_value());
  CHECK(unk_cmd.error().status == ParseStatus::UnknownCommand);

  ::unsetenv("CLI_TEST_PORT");

  // 10. All remaining flags::* presets & std::formatter tests
  constexpr Option preset_q = flags::quiet();
  constexpr Option preset_v = flags::version();
  constexpr Option preset_d = flags::debug();
  constexpr Option preset_n = flags::dry_run();
  constexpr Option preset_f = flags::force();
  constexpr Option preset_y = flags::yes();
  constexpr Option preset_c = flags::config("cfg.toml");
  constexpr Option preset_o = flags::output("out");
  constexpr Option preset_j = flags::jobs("4");
  static_assert(preset_q.short_flag == "-q");
  static_assert(preset_v.short_flag == "-V");
  static_assert(preset_d.long_flag == "--debug");
  static_assert(preset_n.short_flag == "-n");
  static_assert(preset_f.short_flag == "-f");
  static_assert(preset_y.short_flag == "-y");
  static_assert(preset_c.default_value == "cfg.toml");
  static_assert(preset_o.default_value == "out");
  static_assert(preset_j.default_value == "4");

  ValidationError val_err{.type = ErrorType::Conflict,
                          .flag = "--verbose",
                          .context = "--quiet"};
  std::string formatted_err = std::format("{}", val_err);
  CHECK(formatted_err.find("cannot be used with option '--quiet'") !=
        std::string::npos);

  std::string formatted_status =
      std::format("{}", ParseStatus::MissingRequired);
  CHECK(formatted_status == "MissingRequired");

  if (g_failures > 0) {
    std::println(stderr, "{} unit test check(s) failed!", g_failures);
    return 1;
  }

  std::println("All unit tests passed successfully!");
  return 0;
}
