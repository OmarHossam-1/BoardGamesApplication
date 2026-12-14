#include "HomeScreen.h"
#include <algorithm>
#include <cmath>

namespace bv::ui {

    HomeScreen::HomeScreen() {
        searchBox_.set_placeholder(L"Search 12 games...");
        searchBox_.set_max_len(32);
    }

    void HomeScreen::set_nav_tab(NavTab tab) {
        activeTab_ = tab;
        scrollY_ = 0.0f;
        switch (tab) {
        case NavTab::Home:
        case NavTab::AllGames:
            categoryFilter_ = CategoryFilter::All;
            break;
        case NavTab::Individual:
            categoryFilter_ = CategoryFilter::Individual;
            break;
        case NavTab::Group:
            categoryFilter_ = CategoryFilter::Group;
            break;
        case NavTab::Classic:
            categoryFilter_ = CategoryFilter::Classic;
            break;
        default:
            break;
        }
    }

    void HomeScreen::update(double dt) {
        featuredTimer_ += dt;
        if (featuredTimer_ >= 6.0) {
            featuredTimer_ = 0.0;
            auto feat = GameRegistry::instance().featured_games();
            if (!feat.empty()) {
                featuredIndex_ = (featuredIndex_ + 1) % feat.size();
            }
        }
    }

    void HomeScreen::scroll_by(float deltaY) {
        scrollY_ = std::clamp(scrollY_ - deltaY, 0.0f, std::max(0.0f, maxScrollY_));
    }

    void HomeScreen::draw(
        D2DContext& ctx,
        AssetManager& assets,
        const UserProfileStore& profile,
        const RectF& contentBounds,
        float mx,
        float my,
        double timeSec) {

        cardLayouts_.clear();
        chips_.clear();
        featuredDots_.clear();
        featuredPlayRect_ = {};
        featuredPrevRect_ = {};
        featuredNextRect_ = {};

        float pad = theme::PagePadding;
        float x = contentBounds.x + pad;
        float w = contentBounds.w - pad * 2.0f;

        // Top Sticky Header inside content area
        float headerH = 82.0f;
        RectF headerBg{ contentBounds.x, contentBounds.y, contentBounds.w, headerH };
        ctx.rt()->FillRectangle(headerBg.d2d(), ctx.brush(theme::MainBg));

        ctx.draw_text(L"Your Game Universe", RectF{ x, contentBounds.y + 12.0f, 360.0f, 32.0f },
            FontStyleId::Title, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
        ctx.draw_text(L"Welcome Back! Explore, Play and Enjoy!", RectF{ x, contentBounds.y + 44.0f, 360.0f, 22.0f },
            FontStyleId::Body, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        // Player Profile Pill (top-right)
        float profW = 186.0f;
        profileRect_ = RectF{ x + w - profW, contentBounds.y + 18.0f, profW, 46.0f };
        bool profHover = profileRect_.contains(mx, my);
        ctx.fill_round_rect(profileRect_, 12.0f, profHover ? theme::CardHoverBg : theme::SecondaryBg);
        ctx.draw_round_rect(profileRect_, 12.0f, profHover ? theme::PrimaryTeal : theme::Border, 1.0f);

        ID2D1Bitmap* avatar = assets.get_bitmap(L"Images\\Avatars\\player_avatar.png");
        RectF avRect{ profileRect_.x + 8.0f, profileRect_.y + 7.0f, 32.0f, 32.0f };
        if (avatar) {
            ctx.rt()->DrawBitmap(avatar, avRect.d2d());
        }
        else {
            ctx.fill_circle(avRect.x + 16.0f, avRect.y + 16.0f, 15.0f, theme::PrimaryTeal);
        }
        ctx.draw_text(profile.settings().profileName, RectF{ avRect.x + 40.0f, profileRect_.y + 5.0f, profW - 56.0f, 20.0f },
            FontStyleId::BodyBold, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
        ctx.draw_text(L"Settings & Audio", RectF{ avRect.x + 40.0f, profileRect_.y + 24.0f, profW - 56.0f, 16.0f },
            FontStyleId::Small, theme::PrimaryTeal, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        // Search bar
        float searchW = std::clamp(w - 580.0f, 180.0f, 320.0f);
        searchBox_.set_bounds(RectF{ profileRect_.x - searchW - 14.0f, contentBounds.y + 22.0f, searchW, 38.0f });
        searchBox_.draw(ctx, timeSec, true);

        // Scrollable Body
        RectF scrollArea{ contentBounds.x, contentBounds.y + headerH, contentBounds.w, contentBounds.h - headerH };
        ctx.rt()->PushAxisAlignedClip(scrollArea.d2d(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);

        float y = scrollArea.y + 8.0f - scrollY_;

        // Featured Banner (shown on Home tab when search is empty)
        bool showFeatured = (activeTab_ == NavTab::Home && searchBox_.text().empty());
        if (showFeatured) {
            auto feat = GameRegistry::instance().featured_games();
            if (!feat.empty()) {
                featuredIndex_ %= feat.size();
                const GameInfo* fg = feat[featuredIndex_];

                float bannerH = 224.0f;
                RectF banner{ x, y, w, bannerH };
                ctx.fill_round_rect(banner, 16.0f, theme::SecondaryBg);
                if (ID2D1Bitmap* bg = assets.get_bitmap(L"Images\\Backgrounds\\hero_banner_bg.png")) {
                    ctx.rt()->PushAxisAlignedClip(banner.d2d(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                    ctx.draw_bitmap_cover(bg, banner, 0.92f);
                    ctx.rt()->PopAxisAlignedClip();
                }
                ctx.draw_round_rect(banner, 16.0f, theme::Border, 1.2f);

                // Left text block
                float bx = banner.x + 28.0f;
                float by = banner.y + 24.0f;
                float fbw = 0.0f;
                ctx.draw_badge(bx, by, L"FEATURED GAME", theme::AccentOrange, theme::rgba(0x111722), &fbw);
                if (fg->supportsSmartAI) {
                    ctx.draw_badge(bx + fbw + 8.0f, by, L"SMART AI", theme::rgba(0x20C9A6, 0.22f), theme::BrightTeal);
                }

                float textMaxW = std::max(260.0f, w - 410.0f);
                ctx.draw_text(fg->title, RectF{ bx, by + 34.0f, textMaxW, 38.0f },
                    FontStyleId::Hero, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
                ctx.draw_text(fg->shortDescription, RectF{ bx, by + 76.0f, textMaxW, 46.0f },
                    FontStyleId::Body, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);

                featuredPlayRect_ = RectF{ bx, banner.y + bannerH - 62.0f, 148.0f, 40.0f };
                ctx.draw_button(featuredPlayRect_, L"Play Now", ButtonVariant::PrimaryTeal, featuredPlayRect_.contains(mx, my), false, 10.0f);

                // Carousel dots & arrows
                float dotX = bx + 168.0f;
                float dotY = banner.y + bannerH - 42.0f;
                for (size_t di = 0; di < feat.size(); ++di) {
                    RectF dr{ dotX + di * 22.0f, dotY - 6.0f, 14.0f, 14.0f };
                    featuredDots_.push_back(dr);
                    ctx.fill_circle(dr.x + 7.0f, dr.y + 7.0f, di == featuredIndex_ ? 5.5f : 3.8f,
                        di == featuredIndex_ ? theme::AccentOrange : theme::Border);
                }

                featuredPrevRect_ = RectF{ dotX + feat.size() * 22.0f + 12.0f, dotY - 14.0f, 28.0f, 28.0f };
                featuredNextRect_ = RectF{ featuredPrevRect_.x + 34.0f, dotY - 14.0f, 28.0f, 28.0f };
                ctx.draw_button(featuredPrevRect_, L"<", ButtonVariant::Secondary, featuredPrevRect_.contains(mx, my), false, 7.0f);
                ctx.draw_button(featuredNextRect_, L">", ButtonVariant::Secondary, featuredNextRect_.contains(mx, my), false, 7.0f);

                // Right game illustration preview
                float artW = std::min(320.0f, w * 0.36f);
                RectF artRect{ banner.x + w - artW - 22.0f, banner.y + 18.0f, artW, bannerH - 36.0f };
                ctx.fill_round_rect(artRect, 12.0f, theme::MainBg);
                if (ID2D1Bitmap* gbmp = assets.get_bitmap(fg->imageAssetRelPath)) {
                    ctx.rt()->PushAxisAlignedClip(artRect.d2d(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                    ctx.draw_bitmap_cover(gbmp, artRect, 1.0f);
                    ctx.rt()->PopAxisAlignedClip();
                }
                ctx.draw_round_rect(artRect, 12.0f, theme::rgba(0x20C9A6, 0.55f), 1.4f);

                y += bannerH + 24.0f;
            }
        }

        // Section Heading + Category Filter Chips (when not Favorites or Recent)
        const auto& reg = GameRegistry::instance();
        std::wstring sectionTitle = L"Game Library";
        if (activeTab_ == NavTab::Favorites) sectionTitle = L"Favorite Games";
        else if (activeTab_ == NavTab::Recent) sectionTitle = L"Recently Played";
        else if (activeTab_ == NavTab::Individual) sectionTitle = L"Individual Games";
        else if (activeTab_ == NavTab::Group) sectionTitle = L"Group Games";
        else if (activeTab_ == NavTab::Classic) sectionTitle = L"Classic XO";

        ctx.draw_text(sectionTitle, RectF{ x, y, 280.0f, 30.0f }, FontStyleId::Heading, theme::MainText);

        if (activeTab_ != NavTab::Favorites && activeTab_ != NavTab::Recent) {
            struct ChipSpec { CategoryFilter f; std::wstring lbl; };
            std::vector<ChipSpec> specs = {
                { CategoryFilter::All,        L"All Games (" + std::to_wstring(reg.count_all()) + L")" },
                { CategoryFilter::Individual, L"Individual (" + std::to_wstring(reg.count_category(GameCategory::Individual)) + L")" },
                { CategoryFilter::Group,      L"Group (" + std::to_wstring(reg.count_category(GameCategory::Group)) + L")" },
                { CategoryFilter::Classic,    L"Classic (" + std::to_wstring(reg.count_category(GameCategory::Classic)) + L")" }
            };

            float cx = x + 220.0f;
            if (w < 840.0f) {
                y += 34.0f;
                cx = x;
            }
            for (const auto& sp : specs) {
                float cw = static_cast<float>(sp.lbl.size()) * 7.8f + 26.0f;
                RectF r{ cx, y, cw, 32.0f };
                chips_.push_back({ sp.f, sp.lbl, r });
                bool active = (categoryFilter_ == sp.f);
                bool hov = r.contains(mx, my);
                ctx.fill_round_rect(r, 16.0f, active ? theme::PrimaryTeal : (hov ? theme::CardHoverBg : theme::SecondaryBg));
                ctx.draw_round_rect(r, 16.0f, active ? theme::PrimaryTeal : theme::Border, 1.0f);
                ctx.draw_text(sp.lbl, r, FontStyleId::BodyBold, active ? theme::rgba(0x0B1320) : theme::MainText,
                    DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
                cx += cw + 10.0f;
            }
        }

        y += 48.0f;

        // Gather games to display
        std::vector<const GameInfo*> shownGames;
        if (activeTab_ == NavTab::Recent) {
            for (const auto& k : profile.recents()) {
                if (const GameInfo* gi = reg.find_by_key(k)) {
                    if (searchBox_.text().empty()) {
                        shownGames.push_back(gi);
                    }
                    else {
                        auto filtered = reg.filter_games(CategoryFilter::All, searchBox_.text(), false, {});
                        if (std::find(filtered.begin(), filtered.end(), gi) != filtered.end()) {
                            shownGames.push_back(gi);
                        }
                    }
                }
            }
        }
        else {
            shownGames = reg.filter_games(
                categoryFilter_,
                searchBox_.text(),
                activeTab_ == NavTab::Favorites,
                profile.favorites());
        }

        if (shownGames.empty()) {
            RectF emptyBox{ x, y + 12.0f, w, 150.0f };
            ctx.fill_round_rect(emptyBox, 14.0f, theme::SecondaryBg);
            ctx.draw_round_rect(emptyBox, 14.0f, theme::Border, 1.0f);
            std::wstring msg = (activeTab_ == NavTab::Favorites)
                ? L"No favorite games yet. Click the heart icon on any game card to pin it here."
                : (activeTab_ == NavTab::Recent
                    ? L"No recently played matches yet. Launch any game to track your recent history."
                    : L"No games matched your current search or category filter.");
            ctx.draw_text(msg, emptyBox, FontStyleId::Subhead, theme::SecondaryText,
                DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
            y += 180.0f;
        }
        else {
            float gap = 20.0f;
            int cols = (w >= 960.0f) ? 3 : ((w >= 620.0f) ? 2 : 1);
            float cardW = (w - gap * (cols - 1)) / static_cast<float>(cols);
            float cardH = 296.0f;

            for (size_t i = 0; i < shownGames.size(); ++i) {
                int row = static_cast<int>(i) / cols;
                int col = static_cast<int>(i) % cols;
                RectF cardRect{
                    x + col * (cardW + gap),
                    y + row * (cardH + gap),
                    cardW,
                    cardH
                };

                GameCardLayout layout;
                bool isFav = profile.is_favorite(shownGames[i]->key);
                GameCard::draw(ctx, assets, *shownGames[i], cardRect, isFav, mx, my, layout);
                cardLayouts_.push_back(layout);
            }

            int totalRows = (static_cast<int>(shownGames.size()) + cols - 1) / cols;
            y += totalRows * (cardH + gap) + 12.0f;
        }

        // Optional Recently Played Strip on Home view when recents exist
        if (activeTab_ == NavTab::Home && searchBox_.text().empty() && !profile.recents().empty()) {
            y += 6.0f;
            ctx.draw_text(L"Recently Played", RectF{ x, y, 300.0f, 28.0f }, FontStyleId::Heading, theme::MainText);
            y += 38.0f;

            float gap = 20.0f;
            int cols = (w >= 960.0f) ? 3 : 2;
            float cardW = (w - gap * (cols - 1)) / static_cast<float>(cols);
            float cardH = 286.0f;

            int shownCount = 0;
            for (const auto& k : profile.recents()) {
                if (shownCount >= cols) break;
                if (const GameInfo* gi = reg.find_by_key(k)) {
                    RectF cardRect{ x + shownCount * (cardW + gap), y, cardW, cardH };
                    GameCardLayout layout;
                    GameCard::draw(ctx, assets, *gi, cardRect, profile.is_favorite(gi->key), mx, my, layout);
                    cardLayouts_.push_back(layout);
                    ++shownCount;
                }
            }
            if (shownCount > 0) y += cardH + 24.0f;
        }

        float totalContentHeight = (y + scrollY_) - scrollArea.y + 24.0f;
        maxScrollY_ = std::max(0.0f, totalContentHeight - scrollArea.h);
        scrollY_ = std::clamp(scrollY_, 0.0f, maxScrollY_);

        ctx.rt()->PopAxisAlignedClip();

        // Thin custom scrollbar indicator
        if (maxScrollY_ > 2.0f) {
            float trackH = scrollArea.h - 20.0f;
            float thumbH = std::max(36.0f, trackH * (scrollArea.h / totalContentHeight));
            float thumbY = scrollArea.y + 10.0f + (trackH - thumbH) * (scrollY_ / maxScrollY_);
            ctx.fill_round_rect(RectF{ contentBounds.x + contentBounds.w - 9.0f, thumbY, 5.0f, thumbH },
                2.5f, theme::rgba(0x20C9A6, 0.55f));
        }
    }

    HomeEvents HomeScreen::on_mouse_down(
        float mx,
        float my,
        UserProfileStore& profile,
        AudioManager& audio) {

        HomeEvents ev;

        searchBox_.on_mouse_down(mx, my);

        if (profileRect_.contains(mx, my)) {
            audio.play_sfx(SfxId::Navigate);
            ev.openSettings = true;
            return ev;
        }

        // Featured controls
        auto feat = GameRegistry::instance().featured_games();
        if (!feat.empty()) {
            if (featuredPlayRect_.contains(mx, my)) {
                audio.play_sfx(SfxId::SelectGame);
                ev.launchGame = feat[featuredIndex_ % feat.size()];
                return ev;
            }
            if (featuredPrevRect_.contains(mx, my)) {
                featuredIndex_ = (featuredIndex_ + feat.size() - 1) % feat.size();
                featuredTimer_ = 0.0;
                audio.play_sfx(SfxId::Click);
                return ev;
            }
            if (featuredNextRect_.contains(mx, my)) {
                featuredIndex_ = (featuredIndex_ + 1) % feat.size();
                featuredTimer_ = 0.0;
                audio.play_sfx(SfxId::Click);
                return ev;
            }
            for (size_t i = 0; i < featuredDots_.size(); ++i) {
                if (featuredDots_[i].contains(mx, my)) {
                    featuredIndex_ = i;
                    featuredTimer_ = 0.0;
                    audio.play_sfx(SfxId::Click);
                    return ev;
                }
            }
        }

        // Category chips
        for (const auto& c : chips_) {
            if (c.rect.contains(mx, my)) {
                categoryFilter_ = c.filter;
                scrollY_ = 0.0f;
                audio.play_sfx(SfxId::Click);
                return ev;
            }
        }

        // Game Cards
        for (const auto& layout : cardLayouts_) {
            CardAction act = GameCard::hit_test(layout, mx, my);
            if (act == CardAction::ToggleFavorite && layout.game) {
                profile.toggle_favorite(layout.game->key);
                audio.play_sfx(SfxId::Click);
                return ev;
            }
            if (act == CardAction::ShowInfo && layout.game) {
                audio.play_sfx(SfxId::Click);
                ev.showInstructions = layout.game;
                return ev;
            }
            if (act == CardAction::Play && layout.game) {
                audio.play_sfx(SfxId::SelectGame);
                ev.launchGame = layout.game;
                return ev;
            }
        }

        return ev;
    }

    bool HomeScreen::on_char(wchar_t ch) {
        if (searchBox_.on_char(ch)) {
            scrollY_ = 0.0f;
            return true;
        }
        return false;
    }

    bool HomeScreen::on_key_down(WPARAM vk) {
        return searchBox_.on_key_down(vk);
    }

} // namespace bv::ui
