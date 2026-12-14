#pragma once

#include <string>
#include <vector>

namespace bv {

    struct UserSettings {
        std::wstring profileName = L"Commander";
        bool musicEnabled = true;
        float musicVolume = 0.35f;   // 0.0 .. 1.0
        bool sfxEnabled = true;
        float sfxVolume = 0.70f;     // 0.0 .. 1.0
        bool startMaximized = false;
    };

    class UserProfileStore {
    public:
        UserProfileStore();

        void load();
        void save() const;

        bool is_favorite(const std::string& key) const;
        void toggle_favorite(const std::string& key);
        const std::vector<std::string>& favorites() const { return favorites_; }

        void record_recent(const std::string& key);
        const std::vector<std::string>& recents() const { return recents_; }

        UserSettings& settings() { return settings_; }
        const UserSettings& settings() const { return settings_; }

    private:
        std::wstring storage_file_path() const;

        std::vector<std::string> favorites_;
        std::vector<std::string> recents_;
        UserSettings settings_;
    };

} // namespace bv
