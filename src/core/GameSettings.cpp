#include "core/GameSettings.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>

#include "raylib.h"

namespace elymon {

using json = nlohmann::json;

const char* VfxQualityName(VfxQuality quality) {
    switch (quality) {
        case VfxQuality::Low: return "Low";
        case VfxQuality::Medium: return "Medium";
        case VfxQuality::High: return "High";
        case VfxQuality::Ultra: return "Ultra";
    }
    return "High";
}

namespace {
template <typename T>
void ReadValue(const json& j, const char* key, T& out) {
    if (!j.contains(key)) return;
    try {
        out = j.at(key).get<T>();
    } catch (const json::exception&) {
        // wrong type: keep the current value
    }
}
}  // namespace

bool LoadSettings(const std::string& path, GameSettings& s) {
    std::ifstream file(path);
    if (!file) return false;
    json j;
    try {
        file >> j;
    } catch (const json::exception& e) {
        TraceLog(LOG_WARNING, "SETTINGS: '%s' is not valid JSON (%s), using defaults", path.c_str(), e.what());
        return false;
    }
    if (!j.is_object()) return false;
    ReadValue(j, "unlockFps", s.unlockFps);
    ReadValue(j, "showFps", s.showFps);
    ReadValue(j, "fullscreen", s.fullscreen);
    ReadValue(j, "uiScale", s.uiScale);
    ReadValue(j, "castWithIndicator", s.castWithIndicator);
    int quality = static_cast<int>(s.vfxQuality);
    ReadValue(j, "vfxQuality", quality);
    s.vfxQuality = static_cast<VfxQuality>(std::clamp(quality, 0, 3));
    ReadValue(j, "screenShake", s.screenShake);
    ReadValue(j, "shakeIntensity", s.shakeIntensity);
    ReadValue(j, "masterVolume", s.masterVolume);
    ReadValue(j, "sfxVolume", s.sfxVolume);
    ReadValue(j, "musicVolume", s.musicVolume);
    s.uiScale = std::clamp(s.uiScale, 0.8f, 1.3f);
    s.shakeIntensity = std::clamp(s.shakeIntensity, 0.0f, 1.0f);
    s.masterVolume = std::clamp(s.masterVolume, 0.0f, 1.0f);
    s.sfxVolume = std::clamp(s.sfxVolume, 0.0f, 1.0f);
    s.musicVolume = std::clamp(s.musicVolume, 0.0f, 1.0f);
    TraceLog(LOG_INFO, "SETTINGS: Loaded '%s'", path.c_str());
    return true;
}

bool SaveSettings(const std::string& path, const GameSettings& s) {
    json j;
    j["version"] = 1;
    j["unlockFps"] = s.unlockFps;
    j["showFps"] = s.showFps;
    j["fullscreen"] = s.fullscreen;
    j["uiScale"] = s.uiScale;
    j["castWithIndicator"] = s.castWithIndicator;
    j["vfxQuality"] = static_cast<int>(s.vfxQuality);
    j["screenShake"] = s.screenShake;
    j["shakeIntensity"] = s.shakeIntensity;
    j["masterVolume"] = s.masterVolume;
    j["sfxVolume"] = s.sfxVolume;
    j["musicVolume"] = s.musicVolume;
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    // Write to a temporary file first so a crash never leaves a half-written settings file.
    const std::string tmp = path + ".tmp";
    {
        std::ofstream file(tmp, std::ios::trunc);
        if (!file) {
            TraceLog(LOG_WARNING, "SETTINGS: Could not write '%s'", tmp.c_str());
            return false;
        }
        file << j.dump(2) << '\n';
        if (!file) return false;
    }
    std::filesystem::rename(tmp, path, ec);
    if (ec) {
        std::filesystem::remove(path, ec);
        std::filesystem::rename(tmp, path, ec);
    }
    return !ec;
}

}  // namespace elymon
