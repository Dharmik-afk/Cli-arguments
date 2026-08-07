#include "cli/cli.hpp"

#include <iostream>

using namespace Cli;

// ------------------------------------------------------------
// Handlers
// ------------------------------------------------------------

void handle_install(const ParsedArgs &args) {
  const auto package = args.get_positional_named("package");
  const auto version = args.get_string("--version");
  const auto out_dir = args.get_string("--output");

  std::cout << "install command\n";
  std::cout << "package: " << package.value_or("<missing>") << '\n';
  std::cout << "version: " << version.value_or("<none>") << '\n';
  std::cout << "output : " << out_dir.value_or("<none>") << '\n';

  if (args.has("--verbose")) {
    std::cout << "verbose: on\n";
  }
}

void handle_remove(const ParsedArgs &args) {
  std::cout << "remove command package\n";
  std::cout << "package: "
            << args.get_positional_named("package").value_or("<missing>")
            << '\n';
}

void handle_search(const ParsedArgs &args) {
  std::cout << "search command\n";
  std::cout << "query: "
            << args.get_positional_named("query").value_or("<missing>") << '\n';
}

void handle_repo_add(const ParsedArgs &args) {
  std::cout << "repo add\n";
  std::cout << "url: " << args.get_positional_named("url").value_or("<missing>")
            << '\n';
}

void handle_repo_list(const ParsedArgs &) { std::cout << "repo list\n"; }

// ------------------------------------------------------------
// Options
// ------------------------------------------------------------

constexpr OptionSpec verbose_opt =
    option("-v", "--verbose").description("Enable verbose output").boolean();

constexpr OptionSpec output_opt = option("-o", "--output")
                                      .description("Output directory")
                                      .value("dir")
                                      .default_value("dist")
                                      .env("MYPKG_OUTPUT")
                                      .string();

constexpr OptionSpec version_opt = option("-V", "--version")
                                       .description("Package version")
                                       .alias("--release")
                                       .value("ver")
                                       .default_value("latest")
                                       .env("MYPKG_VERSION")
                                       .string();

// ------------------------------------------------------------
// Commands
// ------------------------------------------------------------

constexpr CommandSpec install_cmd = cmd("install", "Install a package")
                                        .category("Package")
                                        .positional_names("package")
                                        .required_positional(1)
                                        .options(version_opt, output_opt)
                                        .handler(&handle_install);

constexpr CommandSpec remove_cmd = cmd("remove", "Remove a package")
                                       .category("Package")
                                       .positional_names("package")
                                       .required_positional(1)
                                       .handler(&handle_remove);

constexpr CommandSpec search_cmd = cmd("search", "Search packages")
                                       .category("Package")
                                       .positional_names("query")
                                       .required_positional(1)
                                       .handler(&handle_search);

constexpr CommandSpec repo_add_cmd = cmd("add", "Add a repository")
                                         .category("Repository")
                                         .positional_names("url")
                                         .required_positional(1)
                                         .handler(&handle_repo_add);

constexpr CommandSpec repo_list_cmd = cmd("list", "List repositories")
                                          .category("Repository")
                                          .handler(&handle_repo_list);

constexpr CommandSpec repo_cmd = cmd("repo", "Repository management")
                                     .category("Repository")
                                     .subcommands(repo_add_cmd, repo_list_cmd);

constexpr CommandSpec root_cmd =
    cmd("mypkg", "My package manager")
        .options(verbose_opt)
        .subcommands(install_cmd, remove_cmd, search_cmd, repo_cmd);

// ------------------------------------------------------------
// Compile-time sanity checks
// ------------------------------------------------------------

static_assert(verbose_opt.has_value == false);
static_assert(output_opt.has_value == true);
static_assert(version_opt.has_value == true);

static_assert(install_cmd.option_count == 2);
static_assert(install_cmd.required_positionals == 1);

static_assert(repo_cmd.subcommand_count == 2);
static_assert(root_cmd.subcommand_count == 4);

// ------------------------------------------------------------
// main
// ------------------------------------------------------------

int main(int argc, char **argv) {
  Command root = to_command(root_cmd);

  ArgsParser parser(root);

  ParseResult result = parser.parse(argc, argv);

  if (result.help_requested()) {
    std::cout << format_help(parser.get_root_command(), result.program_name,
                             result.help_path);

    return 0;
  }

  if (!result.ok()) {
    std::cerr << format_parse_error(parser.get_root_command(), result);

    return 1;
  }

  const ParsedArgs &args = *result.args;

  std::cout << "program: " << args.program_name() << '\n';

  if (args.is("install")) {
    std::cout << "dispatching install\n";
  } else if (args.is({"repo", "add"})) {
    std::cout << "dispatching repo add\n";
  }

  if (!parser.dispatch(args)) {
    std::cout << "no handler attached for this command\n";
  }

  return 0;
}
