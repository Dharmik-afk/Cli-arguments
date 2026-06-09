// main.cpp
#include "cli.hpp"

#include <iostream>
#include <string_view>

using namespace Cli;

int main(int argc, char **argv) {
  // ----- Public API: Option -----
  // A flag can have short + long names, aliases, default value, env fallback,
  // and a value type hint through `has_value` / `value_name`.
  Option verbose{.short_flag = "-v",
                 .long_flag = "--verbose",
                 .description = "Enable verbose output"};

  Option output{.short_flag = "-o",
                .long_flag = "--output",
                .description = "Output directory",
                .default_value = "dist",
                .env_var = "MYPKG_OUTPUT",
                .value_name = "dir",
                .has_value = true};

  Option version{.short_flag = "-V",
                 .long_flag = "--version",
                 .aliases = {"--release"},
                 .description = "Package version",
                 .default_value = "latest",
                 .env_var = "MYPKG_VERSION",
                 .value_name = "ver",
                 .has_value = true};

  // ----- Public API: Command -----
  // Commands can have:
  // - description
  // - category for help grouping
  // - required_positionals
  // - positional_names for named access
  // - handler for direct dispatch
  // - options
  // - nested subcommands
  Command install{
      .name = "install",
      .description = "Install a package",
      .category = "Package",
      .required_positionals = 1,
      .positional_names = {"package"},
      .handler =
          [](const ParsedArgs &args) {
            auto package = args.get_positional_named("package");
            auto version = args.get_string("--version");
            auto out_dir = args.get_string("--output");

            std::cout << "install command\n";
            std::cout << "package: " << package.value_or("<missing>") << "\n";
            std::cout << "version: " << version.value_or("<none>") << "\n";
            std::cout << "output : " << out_dir.value_or("<none>") << "\n";

            if (args.has("--verbose")) {
              std::cout << "verbose: on\n";
            }
          },
      .options = {version, output}};

  Command remove{.name = "remove",
                 .description = "Remove a package",
                 .category = "Package",
                 .required_positionals = 1,
                 .positional_names = {"package"},
                 .handler = [](const ParsedArgs &args) {
                   std::cout << "remove command\n";
                   std::cout << "package: "
                             << args.get_positional_named("package").value_or(
                                    "<missing>")
                             << "\n";
                 }};

  Command search{.name = "search",
                 .description = "Search packages",
                 .category = "Package",
                 .required_positionals = 1,
                 .positional_names = {"query"},
                 .handler = [](const ParsedArgs &args) {
                   std::cout << "search command\n";
                   std::cout << "query: "
                             << args.get_positional_named("query").value_or(
                                    "<missing>")
                             << "\n";
                 }};

  Command repo_add{.name = "add",
                   .description = "Add a repository",
                   .category = "Repository",
                   .required_positionals = 1,
                   .positional_names = {"url"},
                   .handler = [](const ParsedArgs &args) {
                     std::cout << "repo add\n";
                     std::cout << "url: "
                               << args.get_positional_named("url").value_or(
                                      "<missing>")
                               << "\n";
                   }};

  Command repo_list{
      .name = "list",
      .description = "List repositories",
      .category = "Repository",
      .handler = [](const ParsedArgs &) { std::cout << "repo list\n"; }};

  Command repo{.name = "repo",
               .description = "Repository management",
               .category = "Repository",
               .subcommands = {repo_add, repo_list}};

  // ----- Public API: root Command -----
  // Root can hold global flags, default subcommand, and top-level subcommands.
  Command root{.description = "My package manager",
               .positional_names = {},
               .handler = {},
               .options = {verbose},
               .subcommands = {install, remove, search, repo}};

  ArgsParser parser(root);

  auto args = parser.parse(argc, argv);
  if (!args) {
    std::cout << handleError(parser);
    return 1;
  }

  // ----- Public API: ParsedArgs -----
  // `is(...)` checks the active command path.
  // `get(...)` / `get_string(...)` returns raw option values.
  // `get_bool(...)`, `get_int(...)`, `get_double(...)` convert on demand.
  // `get_positional(...)` uses indexes.
  // `get_positional_named(...)` uses schema names.
  std::cout << "program: " << args->program_name() << "\n";

  if (args->is("install")) {
    std::cout << "dispatching install\n";
  } else if (args->is({"repo", "add"})) {
    std::cout << "dispatching repo add\n";
  }

  // ----- Public API: dispatch(...) -----
  // If the command has a handler, the parser can execute it directly.
  if (!parser.dispatch(*args)) {
    std::cout << "no handler attached for this command\n";
  }

  return 0;
}
