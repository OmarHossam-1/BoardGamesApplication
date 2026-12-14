#include "AssetManager.h"
#include "GameRegistry.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <filesystem>

namespace bv {

    AssetManager::AssetManager() = default;

    AssetManager::~AssetManager() {
        release_device_resources();
        if (wicFactory_) {
            wicFactory_->Release();
            wicFactory_ = nullptr;
        }
    }

    bool AssetManager::initialize_wic() {
        namespace fs = std::filesystem;
        wchar_t exePath[MAX_PATH]{};
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        fs::path exeDir = fs::path(exePath).parent_path();

        std::vector<fs::path> candidates = {
            exeDir / L"Assets",
            fs::current_path() / L"Assets",
            fs::current_path() / L"BoardGamesGUI" / L"Assets",
            exeDir.parent_path() / L"BoardGamesGUI" / L"Assets",
            exeDir.parent_path().parent_path() / L"BoardGamesGUI" / L"Assets"
        };

        for (const auto& c : candidates) {
            std::error_code ec;
            if (fs::exists(c, ec) && fs::is_directory(c, ec)) {
                assetsRoot_ = c.wstring();
                break;
            }
        }
        if (assetsRoot_.empty()) {
            assetsRoot_ = (exeDir / L"Assets").wstring();
        }

        HRESULT hr = CoCreateInstance(
            CLSID_WICImagingFactory,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(&wicFactory_));
        return SUCCEEDED(hr);
    }

    std::wstring AssetManager::resolve_asset_path(const std::wstring& relativePath) const {
        return (std::filesystem::path(assetsRoot_) / relativePath).wstring();
    }

    void AssetManager::bind_render_target(ID2D1HwndRenderTarget* rt) {
        if (renderTarget_ == rt) return;
        release_device_resources();
        renderTarget_ = rt;
    }

    void AssetManager::release_device_resources() {
        for (auto& kv : bitmaps_) {
            if (kv.second) kv.second->Release();
        }
        bitmaps_.clear();
        renderTarget_ = nullptr;
    }

    void AssetManager::prepare_load_queue() {
        queue_.clear();
        queueIndex_ = 0;

        queue_.emplace_back(L"Images\\Logo\\boardverse_logo.png", L"Loading BoardVerse identity...");
        queue_.emplace_back(L"Images\\Avatars\\player_avatar.png", L"Loading player profile...");
        queue_.emplace_back(L"Images\\Backgrounds\\hero_banner_bg.png", L"Preparing featured showcase...");

        for (const auto& g : GameRegistry::instance().all_games()) {
            queue_.emplace_back(g.imageAssetRelPath, L"Loading " + g.title + L" artwork...");
        }
    }

    bool AssetManager::step_load(std::wstring& outCurrentLabel) {
        if (queueIndex_ >= queue_.size()) {
            outCurrentLabel = L"Universe ready";
            return false;
        }
        const auto& item = queue_[queueIndex_];
        outCurrentLabel = item.second;
        get_bitmap(item.first);
        ++queueIndex_;
        return queueIndex_ < queue_.size();
    }

    float AssetManager::progress() const {
        if (queue_.empty()) return 1.0f;
        return static_cast<float>(queueIndex_) / static_cast<float>(queue_.size());
    }

    bool AssetManager::is_loading_complete() const {
        return queueIndex_ >= queue_.size();
    }

    ID2D1Bitmap* AssetManager::get_bitmap(const std::wstring& relativePath) {
        auto it = bitmaps_.find(relativePath);
        if (it != bitmaps_.end()) {
            return it->second;
        }
        ID2D1Bitmap* bmp = load_bitmap_from_file(resolve_asset_path(relativePath));
        bitmaps_[relativePath] = bmp; // Cache even nullptr so missing files don't re-probe disk every frame
        return bmp;
    }

    ID2D1Bitmap* AssetManager::load_bitmap_from_file(const std::wstring& fullPath) {
        if (!wicFactory_ || !renderTarget_) return nullptr;

        IWICBitmapDecoder* decoder = nullptr;
        IWICBitmapFrameDecode* frame = nullptr;
        IWICFormatConverter* converter = nullptr;
        ID2D1Bitmap* d2dBitmap = nullptr;

        HRESULT hr = wicFactory_->CreateDecoderFromFilename(
            fullPath.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);

        if (SUCCEEDED(hr)) {
            hr = decoder->GetFrame(0, &frame);
        }
        if (SUCCEEDED(hr)) {
            hr = wicFactory_->CreateFormatConverter(&converter);
        }
        if (SUCCEEDED(hr)) {
            hr = converter->Initialize(
                frame,
                GUID_WICPixelFormat32bppPBGRA,
                WICBitmapDitherTypeNone,
                nullptr,
                0.0,
                WICBitmapPaletteTypeMedianCut);
        }
        if (SUCCEEDED(hr)) {
            hr = renderTarget_->CreateBitmapFromWicBitmap(converter, nullptr, &d2dBitmap);
        }

        if (converter) converter->Release();
        if (frame) frame->Release();
        if (decoder) decoder->Release();
        return SUCCEEDED(hr) ? d2dBitmap : nullptr;
    }

} // namespace bv
