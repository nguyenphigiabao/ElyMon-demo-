#pragma once

#include <filesystem>
#include <string>

#include <nlohmann/json.hpp>

// Demo Save System (Phase 4C-3 Save Foundation, docs/SAVE_SYSTEM.md): one save slot.
// File handling only, no game knowledge. The file is a versioned JSON envelope
//   {"format": "elymon-save", "version": 1, "savedAt": "...", "checksum": "<fnv1a64 of data>", "data": {...}}
// written atomically (temporary file -> replace). The previous valid save is kept as `.bak`;
// damaged or incompatible files are moved aside, never deleted.
namespace elymon {

class SaveManager {
public:
    static constexpr int kFormatVersion = 1;
    static constexpr const char* kFormatTag = "elymon-save";

    enum class LoadStatus { Ok, RestoredFromBackup, Missing, Corrupt, Incompatible };
    struct LoadResult {
        LoadStatus status = LoadStatus::Missing;
        nlohmann::json data;   // the envelope's "data" when Ok / RestoredFromBackup
        std::string message;   // short English text for the player (empty when Ok)
        bool Loaded() const { return status == LoadStatus::Ok || status == LoadStatus::RestoredFromBackup; }
    };

    SaveManager();
    explicit SaveManager(std::filesystem::path directory);
    // %LOCALAPPDATA%/ELYMON/ (Windows), else <project>/saves/.
    static std::filesystem::path DefaultDirectory();
    void SetDirectory(std::filesystem::path directory);
    const std::filesystem::path& Directory() const { return dir_; }
    std::filesystem::path SavePath() const { return dir_ / "slot1.json"; }
    std::filesystem::path BackupPath() const { return dir_ / "slot1.json.bak"; }

    // A save (or its backup) that passes validation. Cached until the next Write / Load.
    bool HasSave() const;
    // Atomic write. The current file, if valid, becomes the backup first.
    bool Write(const nlohmann::json& data, std::string* error = nullptr);
    // Main file, else the backup. A damaged main file is renamed to `slot1.corrupt.json`, an
    // incompatible one to `slot1.incompatible.json`.
    LoadResult Load();
    LoadResult LoadBackup();  // only the backup (when the main save could not be applied)

    // Envelope check of one file's text: format, version and checksum. Exposed for tests.
    static LoadStatus Validate(const std::string& text, nlohmann::json* data, std::string* detail);
    static std::string Checksum(const nlohmann::json& data);
    static std::string Envelope(const nlohmann::json& data);  // the exact text Write puts on disk

private:
    LoadStatus ReadFile(const std::filesystem::path& path, nlohmann::json* data, std::string* detail) const;
    void MoveAside(const std::filesystem::path& from, const char* suffix) const;

    std::filesystem::path dir_;
    mutable int hasSave_ = -1;  // -1 unknown
};

}  // namespace elymon
