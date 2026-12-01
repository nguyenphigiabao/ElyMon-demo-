#include "core/SaveManager.h"

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sstream>
#include <system_error>

#include "core/Paths.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdlib>
#endif

// Note: no raylib here (windows.h and raylib.h clash). Errors go back to the caller as text.
namespace elymon {

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

bool ReadText(const fs::path& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::ostringstream ss;
    ss << file.rdbuf();
    out = ss.str();
    return static_cast<bool>(file) || file.eof();
}

bool WriteText(const fs::path& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    file.flush();
    return static_cast<bool>(file);
}

// Replaces `to` with `from` in one step (the old file stays whole until the new one is in place).
bool ReplaceFile(const fs::path& from, const fs::path& to) {
#ifdef _WIN32
    return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    std::error_code ec;
    fs::rename(from, to, ec);
    return !ec;
#endif
}

std::string NowText() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm);
    return buf;
}

}  // namespace

SaveManager::SaveManager() : dir_(DefaultDirectory()) {}

SaveManager::SaveManager(fs::path directory) : dir_(std::move(directory)) {}

fs::path SaveManager::DefaultDirectory() {
#ifdef _WIN32
    // Wide API: Windows user names may contain non-ASCII letters (Vietnamese accents etc.).
    if (const wchar_t* local = _wgetenv(L"LOCALAPPDATA"); local != nullptr && local[0] != L'\0') {
        return fs::path(local) / "ELYMON";
    }
#endif
    return fs::path(Paths::Saves());
}

void SaveManager::SetDirectory(fs::path directory) {
    dir_ = std::move(directory);
    hasSave_ = -1;
}

std::string SaveManager::Checksum(const json& data) {
    // FNV-1a 64 over the canonical dump (object keys are sorted, numbers round-trip exactly).
    const std::string text = data.dump();
    std::uint64_t h = 1469598103934665603ull;
    for (unsigned char c : text) {
        h ^= c;
        h *= 1099511628211ull;
    }
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(h));
    return buf;
}

std::string SaveManager::Envelope(const json& data) {
    json envelope;
    envelope["format"] = kFormatTag;
    envelope["version"] = kFormatVersion;
    envelope["savedAt"] = NowText();
    envelope["checksum"] = Checksum(data);
    envelope["data"] = data;
    return envelope.dump(1) + "\n";
}

SaveManager::LoadStatus SaveManager::Validate(const std::string& text, json* data, std::string* detail) {
    auto fail = [&](LoadStatus status, const std::string& why) {
        if (detail != nullptr) *detail = why;
        return status;
    };
    json envelope = json::parse(text, nullptr, /*allow_exceptions=*/false);
    if (envelope.is_discarded() || !envelope.is_object()) return fail(LoadStatus::Corrupt, "not valid JSON");
    const auto format = envelope.find("format");
    if (format == envelope.end() || !format->is_string() || format->get<std::string>() != kFormatTag) {
        return fail(LoadStatus::Incompatible, "not an ELYMON save");
    }
    const auto version = envelope.find("version");
    if (version == envelope.end() || !version->is_number_integer()) return fail(LoadStatus::Corrupt, "no version");
    const int v = version->get<int>();
    if (v > kFormatVersion) return fail(LoadStatus::Incompatible, "made by a newer version (save v" + std::to_string(v) + ")");
    if (v < 1) return fail(LoadStatus::Corrupt, "bad version");
    const auto body = envelope.find("data");
    const auto sum = envelope.find("checksum");
    if (body == envelope.end() || !body->is_object()) return fail(LoadStatus::Corrupt, "no data");
    if (sum == envelope.end() || !sum->is_string() || sum->get<std::string>() != Checksum(*body)) {
        return fail(LoadStatus::Corrupt, "checksum mismatch");  // damaged or edited by hand
    }
    // Older format versions would be migrated here (v1 is the first one).
    if (data != nullptr) *data = std::move(*body);
    return LoadStatus::Ok;
}

SaveManager::LoadStatus SaveManager::ReadFile(const fs::path& path, json* data, std::string* detail) const {
    std::error_code ec;
    if (!fs::exists(path, ec)) return LoadStatus::Missing;
    std::string text;
    if (!ReadText(path, text)) {
        if (detail != nullptr) *detail = "could not be read";
        return LoadStatus::Corrupt;
    }
    return Validate(text, data, detail);
}

void SaveManager::MoveAside(const fs::path& from, const char* suffix) const {
    std::error_code ec;
    if (!fs::exists(from, ec)) return;
    ReplaceFile(from, dir_ / (std::string("slot1.") + suffix + ".json"));
}

bool SaveManager::HasSave() const {
    if (hasSave_ < 0) {
        hasSave_ = (ReadFile(SavePath(), nullptr, nullptr) == LoadStatus::Ok ||
                    ReadFile(BackupPath(), nullptr, nullptr) == LoadStatus::Ok) ? 1 : 0;
    }
    return hasSave_ == 1;
}

bool SaveManager::Write(const json& data, std::string* error) {
    auto fail = [&](const std::string& why) {
        if (error != nullptr) *error = why;
        hasSave_ = -1;
        return false;
    };
    std::error_code ec;
    fs::create_directories(dir_, ec);
    if (ec) return fail("cannot create the save folder");

    const fs::path tmp = dir_ / "slot1.json.tmp";
    const std::string text = Envelope(data);
    if (!WriteText(tmp, text)) return fail("cannot write the save file (disk full or no permission?)");
    // Read it back: the file on disk must be exactly what was meant before it replaces anything.
    std::string check;
    if (!ReadText(tmp, check) || check != text) {
        fs::remove(tmp, ec);
        return fail("the save file did not read back correctly");
    }
    // The current save becomes the backup, but only when it is still valid (the backup always
    // holds the last good save).
    if (ReadFile(SavePath(), nullptr, nullptr) == LoadStatus::Ok) {
        const fs::path bakTmp = dir_ / "slot1.json.bak.tmp";
        fs::copy_file(SavePath(), bakTmp, fs::copy_options::overwrite_existing, ec);
        if (!ec) ReplaceFile(bakTmp, BackupPath());
    }
    if (!ReplaceFile(tmp, SavePath())) {
        fs::remove(tmp, ec);
        return fail("cannot replace the save file");
    }
    hasSave_ = 1;
    return true;
}

SaveManager::LoadResult SaveManager::Load() {
    hasSave_ = -1;
    LoadResult result;
    std::string detail;
    result.status = ReadFile(SavePath(), &result.data, &detail);
    if (result.status == LoadStatus::Ok) return result;

    const LoadStatus mainStatus = result.status;
    if (mainStatus == LoadStatus::Corrupt) MoveAside(SavePath(), "corrupt");
    if (mainStatus == LoadStatus::Incompatible) MoveAside(SavePath(), "incompatible");

    LoadResult backup = LoadBackup();
    if (backup.Loaded()) {
        backup.message = mainStatus == LoadStatus::Missing ? "The save file was missing. The backup was loaded."
                                                           : "The save file was damaged (" + detail + "). The last good backup was loaded.";
        return backup;
    }
    result.data = json();
    result.status = mainStatus == LoadStatus::Missing ? backup.status : mainStatus;
    if (result.status == LoadStatus::Missing) result.message = "No saved game found.";
    else if (result.status == LoadStatus::Incompatible) result.message = "The saved game cannot be loaded: " + detail + ". It was kept as slot1.incompatible.json.";
    else result.message = "The saved game is damaged (" + (detail.empty() ? std::string("backup unusable") : detail) +
                          ") and no valid backup exists. It was kept as slot1.corrupt.json.";
    return result;
}

SaveManager::LoadResult SaveManager::LoadBackup() {
    hasSave_ = -1;
    LoadResult result;
    std::string detail;
    result.status = ReadFile(BackupPath(), &result.data, &detail);
    if (result.status == LoadStatus::Ok) {
        result.status = LoadStatus::RestoredFromBackup;
        result.message = "The last good backup was loaded.";
    } else {
        result.data = json();
        result.message = detail;
    }
    return result;
}

}  // namespace elymon
