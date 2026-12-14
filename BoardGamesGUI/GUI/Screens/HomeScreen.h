#pragma once

#include "Components/D2DHelpers.h"
#include "Components/Dialogs.h"
#include "Components/GameCard.h"
#include "Components/Sidebar.h"
#include "Core/AssetManager.h"
#include "Core/AudioManager.h"
#include "Core/GameRegistry.h"
#include "Core/UserProfileStore.h"
#include <vector>

namespace bv::ui {

    struct HomeEvents {
        const GameInfo* launchGame = nullptr;
        const GameInfo* showInstructions = nullptr;
        bool openSettings = false;
    };

    class HomeScreen {
    public:
        HomeScreen();

        void set_nav_tab(NavTab tab);
        NavTab nav_tab() const { return activeTab_; }
        void update(double dt);
        void scroll_by(float deltaY);

        void draw(
            D2DContext& ctx,
            AssetManager& assets,
            const UserProfileStore& profile,
            const RectF& contentBounds,
            float mx,
            float my,
            double timeSec);

        HomeEvents on_mouse_down(
            float mx,
            float my,
            UserProfileStore& profile,
            AudioManager& audio);

        bool on_char(wchar_t ch);
        bool on_key_down(WPARAM vk);
        bool is_search_focused() const { return searchBox_.focused(); }

    private:
        struct FilterChip {
            CategoryFilter filter;
            std::wstring label;
            RectF rect;
        };

        NavTab activeTab_ = NavTab::Home;
        CategoryFilter categoryFilter_ = CategoryFilter::All;
        TextInputBox searchBox_;

        float scrollY_ = 0.0f;
        float maxScrollY_ = 0.0f;

        size_t featuredIndex_ = 0;
        double featuredTimer_ = 0.0;

        RectF featuredPlayRect_{};
        RectF featuredPrevRect_{};
        RectF featuredNextRect_{};
        std::vector<RectF> featuredDots_;
        std::vector<FilterChip> chips_;
        std::vector<GameCardLayout> cardLayouts_;
        RectF profileRect_{};
    };

} // namespace bv::ui
