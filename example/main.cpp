#include "cli/cli.hpp"

#include <iostream>

using namespace Cli;

static void handle_install(const ParsedArgs &args) {
  const auto package = args.get_positional_named("package");
  const auto version = args.get_string("--version");
  const auto out_dir = args.get_string("--output");

  std::cout << "install command\n";
  std::cout << "package: " << package.value_or("<missing>") << '\n';
  std::cout << "version: " << version.value_or("<none>") << '\n';
  std::cout << "output : " << out_dir.value_or("<none>") << '\n';

  if (args.get_bool("--verbose").value_or(false)) {
    std::cout << "verbose: on\n";
  }
}

static void handle_remove(const ParsedArgs &args) {
  const auto package = args.get_positional_named("package");

  std::cout << "remove command\n";
  std::cout << "package: " << package.value_or("<missing>") << '\n';

  if (args.get_bool("--verbose").value_or(false)) {
    std::cout << "verbose: on\n";
  }
}

static void handle_search(const ParsedArgs &args) {
  const auto query = args.get_positional_named("query");

  std::cout << "search command\n";
  std::cout << "query: " << query.value_or("<missing>") << '\n';

  if (args.get_bool("--verbose").value_or(false)) {
    std::cout << "verbose: on\n";
  }
}

static void handle_repo_add(const ParsedArgs &args) {
  const auto url = args.get_positional_named("url");

  std::cout << "repo add\n";
  std::cout << "url: " << url.value_or("<missing>") << '\n';

  if (args.get_bool("--verbose").value_or(false)) {
    std::cout << "verbose: on\n";
  }
}

static void handle_repo_list(const ParsedArgs &) {
  std::cout << "repo list\n";

  // Note:
  // Global options are still visible from subcommands if the parser
  // effective-option chain includes root options.
}

int main(int argc, char **argv) {
  // ---------------------------------------------------------------
  // Global option
  // ---------------------------------------------------------------

  Option verbose;
  verbose.short_flag = "-v";
  verbose.long_flag = "--verbose";
  verbose.description = "Enable verbose output";
  verbose.has_value = false;
  verbose.value_type = ValueType::Boolean;

  // ---------------------------------------------------------------
  // Install options
  // ---------------------------------------------------------------

  Option output;
  output.short_flag = "-o";
  output.long_flag = "--output";
  output.description = "Output directory";
  output.default_value = "dist";
  output.env_var = "MYPKG_OUTPUT";
  output.value_name = "dir";
  output.has_value = true;
  output.value_type = ValueType::String;

  Option version;
  version.short_flag = "-V";
  version.long_flag = "--version";
  version.aliases = {"--release"};
  version.description = "Package version";
  version.default_value = "latest";
  version.env_var = "MYPKG_VERSION";
  version.value_name = "ver";
  version.has_value = true;
  version.value_type = ValueType::String;

  // ---------------------------------------------------------------
  // Commands
  // ---------------------------------------------------------------

  Command install;
  install.name = "install";
  install.description = "Install a package";
  install.category = "Package";
  install.positional_names = {"package"};
  install.required_positionals = 1;
  install.handler = &handle_install;
  install.options = {version, output};

  Command remove;
  remove.name = "remove";
  remove.description = "Remove a package";
  remove.category = "Package";
  remove.positional_names = {"package"};
  remove.required_positionals = 1;
  remove.handler = &handle_remove;

  Command search;
  search.name = "search";
  search.description = "Search packages";
  search.category = "Package";
  search.positional_names = {"query"};
  search.required_positionals = 1;
  search.handler = &handle_search;

  Command repo_add;
  repo_add.name = "add";
  repo_add.description = "Add a repository";
  repo_add.category = "Repository";
  repo_add.positional_names = {"url"};
  repo_add.required_positionals = 1;
  repo_add.handler = &handle_repo_add;

  Command repo_list;
  repo_list.name = "list";
  repo_list.description = "List repositories";
  repo_list.category = "Repository";
  repo_list.handler = &handle_repo_list;

  Command repo;
  repo.name = "repo";
  repo.description = "Repository management";
  repo.category = "Repository";
  repo.subcommands = {repo_add, repo_list};

  // ---------------------------------------------------------------
  // Root command
  // ---------------------------------------------------------------

  Command root;
  root.name = "mypkg";
  root.description = "My package manager";
  root.options = {verbose};
  root.subcommands = {install, remove, search, repo};

  // ---------------------------------------------------------------
  // Parse
  // ---------------------------------------------------------------

  ArgsParser parser(root);

  const ParseResult result = parser.parse(argc, argv);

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

  // ---------------------------------------------------------------
  // Inspect parsed result
  // ---------------------------------------------------------------

  std::cout << "program: " << args.program_name() << '\n';

  if (args.is("install")) {
    std::cout << "dispatching install\n";
  } else if (args.is({"repo", "add"})) {
    std::cout << "dispatching repo add\n";
  }

  // ---------------------------------------------------------------
  // Dispatch handler
  // ---------------------------------------------------------------

  if (!parser.dispatch(args)) {
    std::cout << "no handler attached for this command\n";
  }

  return 0;
}
