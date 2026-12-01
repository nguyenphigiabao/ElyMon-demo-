#pragma once

#include <string>

// Locates the project root (the folder that contains data/balance.json) by
// searching upward from the executable folder and the working directory.
// No absolute, machine-specific paths are ever hardcoded.
namespace elymon::Paths {

void Init();
const std::string& Root();               // always ends with '/'
std::string Data(const std::string& relative);
std::string Assets(const std::string& relative = "");
std::string Saves(const std::string& relative = "");

}  // namespace elymon::Paths
