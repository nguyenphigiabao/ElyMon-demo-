#include "core/Paths.h"

#include <filesystem>
#include <system_error>
#include <vector>

#include "raylib.h"

namespace elymon::Paths {
namespace {

namespace fs = std::filesystem;

std::string g_root = "./";

std::string WithSlash(std::string path) {
    if (path.empty()) return "./";
    if (path.back() != '/' && path.back() != '\\') path += '/';
    return path;
}

}  // namespace

void Init() {
    std::vector<fs::path> starts;
    if (const char* appDir = GetApplicationDirectory(); appDir != nullptr && appDir[0] != '\0') {
        starts.emplace_back(appDir);
    }
    std::error_code ec;
    const fs::path cwd = fs::current_path(ec);
    if (!ec) starts.push_back(cwd);

    for (const fs::path& start : starts) {
        fs::path candidate = start;
        for (int depth = 0; depth < 5 && !candidate.empty(); ++depth) {
            if (fs::exists(candidate / "data" / "balance.json", ec)) {
                g_root = WithSlash(candidate.lexically_normal().generic_string());
                TraceLog(LOG_INFO, "PATHS: Project root found at '%s'", g_root.c_str());
                return;
            }
            const fs::path parent = candidate.parent_path();
            if (parent == candidate) break;
            candidate = parent;
        }
    }

    g_root = "./";
    TraceLog(LOG_WARNING, "PATHS: data/balance.json not found, falling back to the working directory");
}

const std::string& Root() { return g_root; }

std::string Data(const std::string& relative) { return g_root + "data/" + relative; }

std::string Assets(const std::string& relative) { return g_root + "assets/" + relative; }

std::string Saves(const std::string& relative) { return g_root + "saves/" + relative; }

}  // namespace elymon::Paths
