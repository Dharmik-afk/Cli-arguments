#pragma once

#include <algorithm>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "cli_types.hpp"

namespace Cli {

inline std::vector<std::string_view> option_names(const Option &opt) {
  std::vector<std::string_view> names;

  if (!opt.short_flag.empty()) {
    names.push_back(opt.short_flag);
  }

  if (!opt.long_flag.empty()) {
    names.push_back(opt.long_flag);
  }

  names.insert(names.end(), opt.aliases.begin(), opt.aliases.end());

  return names;
}

inline std::string_view primary_option_name(const Option &opt) {
  if (!opt.long_flag.empty()) {
    return opt.long_flag;
  }

  if (!opt.short_flag.empty()) {
    return opt.short_flag;
  }

  if (!opt.aliases.empty()) {
    return opt.aliases.front();
  }

  return "<option>";
}

class CommandResolver {
public:
  explicit CommandResolver(const Command &root) : root_(&root) {}

  const Command *root() const { return root_; }

  const Command *find_subcommand(const Command &scope,
                                 std::string_view name) const {
    auto it =
        std::find_if(scope.subcommands.begin(), scope.subcommands.end(),
                     [&](const Command &cmd) { return cmd.name == name; });

    return it == scope.subcommands.end() ? nullptr : &(*it);
  }

  const Command *resolve_path(const std::vector<std::string_view> &path) const {
    const Command *scope = root_;

    for (std::string_view name : path) {
      const Command *next = find_subcommand(*scope, name);
      if (!next) {
        return nullptr;
      }

      scope = next;
    }

    return scope;
  }

  std::vector<const Command *>
  scope_chain(const std::vector<std::string_view> &path) const {
    std::vector<const Command *> chain;
    chain.push_back(root_);

    const Command *scope = root_;

    for (std::string_view name : path) {
      const Command *next = find_subcommand(*scope, name);
      if (!next) {
        break;
      }

      chain.push_back(next);
      scope = next;
    }

    return chain;
  }

  const Option *find_option(const std::vector<const Command *> &chain,
                            std::string_view name) const {
    // Search from deepest command to root.
    for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
      const Command *scope = *it;
      if (!scope) {
        continue;
      }

      for (const Option &opt : scope->options) {
        const auto names = option_names(opt);

        auto found = std::find(names.begin(), names.end(), name);
        if (found != names.end()) {
          return &opt;
        }
      }
    }

    return nullptr;
  }

  std::vector<const Option *>
  effective_options(const std::vector<const Command *> &chain) const {
    std::vector<const Option *> result;
    std::unordered_set<std::string_view> seen_canonical_names;

    // Deepest command has priority.
    for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
      const Command *scope = *it;
      if (!scope) {
        continue;
      }

      for (const Option &opt : scope->options) {
        const std::string_view canonical = primary_option_name(opt);

        if (seen_canonical_names.insert(canonical).second) {
          result.push_back(&opt);
        }
      }
    }

    return result;
  }

private:
  const Command *root_ = nullptr;
};

} // namespace Cli
