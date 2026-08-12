#pragma once

#include <string>
#include <utility>
#include <vector>

// A single config.h macro to overwrite: (macro name, new literal value text).
// The value text must be the exact token that should appear after the macro
// name (e.g. "1", "15", "-100"), not a human-formatted or scaled string.
using TunedConfigValue = std::pair<std::string, std::string>;

// Rewrites the "#define <name> <value>" line for each entry in `values`
// inside config.h, replacing only the value token and leaving everything
// else on the line (spacing, trailing comment) untouched. Macros not found
// in config.h are skipped and reported via errorMessage; a timestamped
// backup of config.h is written first so the change is always reversible.
// Returns true only if every requested macro was found and updated.
bool saveTunedValuesToConfigHeader(const std::vector<TunedConfigValue>& values, std::string& errorMessage);
