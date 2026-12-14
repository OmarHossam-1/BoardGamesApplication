#include "Sidebar.h"

namespace bv::ui {

    void Sidebar::draw(D2DContext& ctx, AssetManager& assets, float height, NavTab activeTab, float mx, float my) {
        float w = theme::SidebarWidth;
        float topY = theme::TitleBarHeight;
        RectF panel{ 0.0f, topY, w, height - topY };
        ctx.rt()->FillRectangle(panel.d2d(), ctx.brush(theme::SidebarBg));
        ctx.rt()->DrawLine(D2D1::Point2F(w, topY), D2D1::Point2F(w, height), ctx.brush(theme::Border), 1.0f);

        // Brand block
        ID2D1Bitmap* logo = assets.get_bitmap(L"Images\\Logo\\boardverse_logo.png");
        RectF logoRect{ 22.0f, topY + 20.0f, 40.0f, 40.0f };
        if (logo) {
            ctx.rt()->DrawBitmap(logo, logoRect.d2d());
        }
        else {
            ctx.fill_round_rect(logoRect, 10.0f, theme::PrimaryTeal);
        }
        ctx.draw_text(L"BOARDVERSE", RectF{ 72.0f, topY + 18.0f, w - 82.0f, 24.0f },
            FontStyleId::Heading, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
        ctx.draw_text(L"12 Games. One Universe.", RectF{ 72.0f, topY + 42.0f, w - 82.0f, 16.0f },
            FontStyleId::Small, theme::PrimaryTeal, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        items_ = {
            { NavTab::Home,       L"Home",             IconKind::Home,       {} },
            { NavTab::AllGames,   L"All Games",        IconKind::AllGames,   {} },
            { NavTab::Individual, L"Individual Games", IconKind::Individual, {} },
            { NavTab::Group,      L"Group Games",      IconKind::Group,      {} },
            { NavTab::Classic,    L"Classic XO",       IconKind::Classic,    {} },
            { NavTab::Favorites,  L"Favorites",        IconKind::Favorites,  {} },
            { NavTab::Recent,     L"Recently Played",  IconKind::Recent,     {} },
            { NavTab::Settings,   L"Settings",         IconKind::Settings,   {} }
        };

        float y = topY + 86.0f;
        for (size_t i = 0; i < items_.size(); ++i) {
            if (items_[i].tab == NavTab::Settings) {
                y = std::max(y + 18.0f, height - 74.0f);
                ctx.rt()->DrawLine(D2D1::Point2F(20.0f, y - 14.0f), D2D1::Point2F(w - 20.0f, y - 14.0f),
                    ctx.brush(theme::Border), 1.0f);
            }
            else if (items_[i].tab == NavTab::Favorites) {
                y += 10.0f;
                ctx.draw_text(L"LIBRARY", RectF{ 24.0f, y, w - 40.0f, 18.0f }, FontStyleId::Badge, theme::SecondaryText);
                y += 22.0f;
            }

            RectF r{ 14.0f, y, w - 28.0f, 40.0f };
            items_[i].rect = r;

            bool active = (items_[i].tab == activeTab);
            bool hovered = r.contains(mx, my);

            if (active) {
                ctx.fill_round_rect(r, 10.0f, theme::rgba(0x20C9A6, 0.16f));
                ctx.draw_round_rect(r, 10.0f, theme::rgba(0x20C9A6, 0.45f), 1.0f);
                ctx.fill_round_rect(RectF{ r.x + 2.0f, r.y + 8.0f, 3.5f, r.h - 16.0f }, 2.0f, theme::PrimaryTeal);
            }
            else if (hovered) {
                ctx.fill_round_rect(r, 10.0f, theme::rgba(0x1B2940, 0.75f));
            }

            D2D1_COLOR_F fg = active ? theme::BrightTeal : (hovered ? theme::MainText : theme::SecondaryText);
            ctx.draw_icon(items_[i].icon, r.x + 22.0f, r.y + r.h * 0.5f, 17.0f, fg);
            ctx.draw_text(items_[i].label, RectF{ r.x + 44.0f, r.y, r.w - 52.0f, r.h },
                active ? FontStyleId::BodyBold : FontStyleId::Body, fg,
                DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

            y += 46.0f;
        }
    }

    bool Sidebar::handle_click(float mx, float my, float /*height*/, NavTab& outTab) {
        for (const auto& item : items_) {
            if (item.rect.contains(mx, my)) {
                outTab = item.tab;
                return true;
            }
        }
        return false;
    }

    bool Sidebar::is_hovered(float mx, float my, float /*height*/) const {
        for (const auto& item : items_) {
            if (item.rect.contains(mx, my)) return true;
        }
        return false;
    }

} // namespace bv::ui
