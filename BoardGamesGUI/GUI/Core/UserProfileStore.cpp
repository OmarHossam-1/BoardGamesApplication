#include "UserProfileStore.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace bv {

    namespace {
        std::string wide_to_utf8(const std::wstring& w) {
            if (w.empty()) return {};
            int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
            std::string s(len, '\0');
            WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), s.data(), len, nullptr, nullptr);
            return s;
        }

        std::wstring utf8_to_wide(const std::string& s) {
            if (s.empty()) return {};
            int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
            std::wstring w(len, L'\0');
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), w.data(), len);
            return w;
        }

        std::vector<std::string> split_csv(const std::string& line) {
            std::vector<std::string> items;
            std::stringstream ss(line);
            std::string item;
            while (std::getline(ss, item, ',')) {
                if (!item.empty()) items.push_back(item);
            }
            return items;
        }

        std::string join_csv(const std::vector<std::string>& items) {
            std::string out;
            for (size_t i = 0; i < items.size(); ++i) {
                if (i > 0) out += ',';
                out += items[i];
            }
            return out;
        }
    }

    UserProfileStore::UserProfileStore() = default;

    std::wstring UserProfileStore::storage_file_path() const {
        PWSTR localAppData = nullptr;
        std::wstring dir;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData)) && localAppData) {
            dir = std::wstring(localAppData) + L"\\BoardVerse";
            CoTaskMemFree(localAppData);
        }
        else {
            dir = L".\\BoardVerseData";
        }
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
        return dir + L"\\profile.ini";
    }

    void UserProfileStore::load() {
        std::ifstream in(storage_file_path());
        if (!in.is_open()) return;

        std::string line;
        while (std::getline(in, line)) {
            auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string k = line.substr(0, eq);
            std::string v = line.substr(eq + 1);

            if (k == "profileName") settings_.profileName = utf8_to_wide(v);
            else if (k == "musicEnabled") settings_.musicEnabled = (v != "0");
            else if (k == "musicVolume") {
                try { settings_.musicVolume = std::clamp(std::stof(v), 0.0f, 1.0f); } catch (...) {}
            }
            else if (k == "sfxEnabled") settings_.sfxEnabled = (v != "0");
            else if (k == "sfxVolume") {
                try { settings_.sfxVolume = std::clamp(std::stof(v), 0.0f, 1.0f); } catch (...) {}
            }
            else if (k == "startMaximized") settings_.startMaximized = (v == "1");
            else if (k == "favorites") favorites_ = split_csv(v);
            else if (k == "recents") recents_ = split_csv(v);
        }
    }

    void UserProfileStore::save() const {
        std::ofstream out(storage_file_path(), std::ios::trunc);
        if (!out.is_open()) return;

        out << "profileName=" << wide_to_utf8(settings_.profileName) << "\n";
        out << "musicEnabled=" << (settings_.musicEnabled ? "1" : "0") << "\n";
        out << "musicVolume=" << settings_.musicVolume << "\n";
        out << "sfxEnabled=" << (settings_.sfxEnabled ? "1" : "0") << "\n";
        out << "sfxVolume=" << settings_.sfxVolume << "\n";
        out << "startMaximized=" << (settings_.startMaximized ? "1" : "0") << "\n";
        out << "favorites=" << join_csv(favorites_) << "\n";
        out << "recents=" << join_csv(recents_) << "\n";
    }

    bool UserProfileStore::is_favorite(const std::string& key) const {
        return std::find(favorites_.begin(), favorites_.end(), key) != favorites_.end();
    }

    void UserProfileStore::toggle_favorite(const std::string& key) {
        auto it = std::find(favorites_.begin(), favorites_.end(), key);
        if (it != favorites_.end()) {
            favorites_.erase(it);
        }
        else {
            favorites_.push_back(key);
        }
        save();
    }

    void UserProfileStore::record_recent(const std::string& key) {
        recents_.erase(std::remove(recents_.begin(), recents_.end(), key), recents_.end());
        recents_.insert(recents_.begin(), key);
        if (recents_.size() > 8) {
            recents_.resize(8);
        }
        save();
    }

} // namespace bv
