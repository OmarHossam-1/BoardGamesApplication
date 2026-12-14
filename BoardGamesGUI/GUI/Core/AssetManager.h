#pragma once

#include <d2d1.h>
#include <wincodec.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace bv {

    class AssetManager {
    public:
        AssetManager();
        ~AssetManager();

        bool initialize_wic();
        std::wstring resolve_asset_path(const std::wstring& relativePath) const;

        void bind_render_target(ID2D1HwndRenderTarget* rt);
        void release_device_resources();

        void prepare_load_queue();
        bool step_load(std::wstring& outCurrentLabel);
        float progress() const;
        bool is_loading_complete() const;

        ID2D1Bitmap* get_bitmap(const std::wstring& relativePath);

    private:
        ID2D1Bitmap* load_bitmap_from_file(const std::wstring& fullPath);

        IWICImagingFactory* wicFactory_ = nullptr;
        ID2D1HwndRenderTarget* renderTarget_ = nullptr;
        std::wstring assetsRoot_;

        std::vector<std::pair<std::wstring, std::wstring>> queue_; // (relPath, label)
        size_t queueIndex_ = 0;
        std::unordered_map<std::wstring, ID2D1Bitmap*> bitmaps_;
    };

} // namespace bv
