#pragma once

#include "Components/D2DHelpers.h"
#include "Core/AssetManager.h"
#include <functional>
#include <string>
#include <vector>

namespace bv::ui {

    enum class NavTab {
        Home,
        AllGames,
        Individual,
        Group,
        Classic,
        Favorites,
        Recent,
        Settings
    };

    class Sidebar {
    public:
        void draw(D2DContext& ctx, AssetManager& assets, float height, NavTab activeTab, float mx, float my);
        bool handle_click(float mx, float my, float height, NavTab& outTab);
        bool is_hovered(float mx, float my, float height) const;

    private:
        struct Item {
            NavTab tab;
            std::wstring label;
            IconKind icon;
            RectF rect;
        };
        std::vector<Item> items_;
    };

} // namespace bv::ui
