// main.cpp
#include <print>
#include <string_view>

import cli;

using namespace Cli;

int main(int argc, char **argv) {
  // ----- Public API: Flags & Helpers -----
  // Options can be created using presets (flags::...) or fluent helpers (flag(), param()):
  const Option verbose = flags::verbose();

  const Option output = flags::output("dist")
                            .env("MYPKG_OUTPUT")
                            .named("dir");

  const Option version = param("-V, --version", "Package version", "ver")
                             .default_to("latest")
                             .alias("--release")
                             .env("MYPKG_VERSION");

  // ----- Public API: Command -----
  // Commands can have:
  // - description
  // - category for help grouping
  // - positional_names for named access
  // - required_positionals count
  // - handler for direct dispatch
  // - options
  // - nested subcommands
  const Command install{
      .name = "install",
      .description = "Install a package",
      .category = "Package",
      .positional_names = {"package"},
      .required_positionals = 1,
      .handler =
          [&](const ParsedArgs &args) {
            auto package = args.get_positional_named("package");
            auto ver = args.get(version);
            auto out_dir = args.get(output);

            std::println("install command");
            std::println("package: {}", package.value_or("<missing>"));
            std::println("version: {}", ver.value_or("<none>"));
            std::println("output : {}", out_dir.value_or("<none>"));

            if (args.has(verbose)) {
              std::println("verbose: on");
            }
          },
      .options = {version, output}};

  const Command remove{
      .name = "remove",
      .description = "Remove a package",
      .category = "Package",
      .positional_names = {"package"},
      .required_positionals = 1,
      .handler = [](const ParsedArgs &args) {
        std::println("remove command package");
        std::println("package: {}",
                     args.get_positional_named("package").value_or("<missing>"));
      }};

  const Command search{
      .name = "search",
      .description = "Search packages",
      .category = "Package",
      .positional_names = {"query"},
      .required_positionals = 1,
      .handler = [](const ParsedArgs &args) {
        std::println("search command");
        std::println("query: {}",
                     args.get_positional_named("query").value_or("<missing>"));
      }};

  const Command repo_add{
      .name = "add",
      .description = "Add a repository",
      .category = "Repository",
      .positional_names = {"url"},
      .required_positionals = 1,
      .handler = [](const ParsedArgs &args) {
        std::println("repo add");
        std::println("url: {}",
                     args.get_positional_named("url").value_or("<missing>"));
      }};

  const Command repo_list{
      .name = "list",
      .description = "List repositories",
      .category = "Repository",
      .handler = [](const ParsedArgs &) { std::println("repo list"); }};

  const Command repo{.name = "repo",
                     .description = "Repository management",
                     .category = "Repository",
                     .subcommands = {repo_add, repo_list}};

  // ----- Public API: root Command -----
  // Root can hold global flags, default subcommand, and top-level subcommands.
  const Command root{.description = "My package manager",
                     .positional_names = {},
                     .handler = {},
                     .options = {verbose},
                     .subcommands = {install, remove, search, repo}};

  ArgsParser parser(root);

  auto args = parser.parse_expected(argc, argv);
  if (!args) {
    std::print("{}", args.error());
    return args.error().is_help() ? 0 : 1;
  }

  // ----- Public API: ParsedArgs -----
  // `is(...)` checks the active command path.
  // `has(opt)` or `has("--flag")` checks presence.
  // `get(opt)` or `get("--flag")` returns raw option values.
  // `get_bool(...)`, `get_int(...)`, `get_double(...)` convert on demand.
  // `get_positional(...)` uses indexes.
  // `get_positional_named(...)` uses schema names.
  std::println("program: {}", args->program_name());

  if (args->is("install")) {
    std::println("dispatching install");
  } else if (args->is({"repo", "add"})) {
    std::println("dispatching repo add");
  }

  // ----- Public API: dispatch(...) -----
  // If the command has a handler, the parser can execute it directly.
  if (!parser.dispatch(*args)) {
    std::println("no handler attached for this command");
  }

  return 0;
}
