#include "GameCard.h"

namespace bv::ui {

    void GameCard::draw(
        D2DContext& ctx,
        AssetManager& assets,
        const GameInfo& game,
        const RectF& bounds,
        bool isFavorite,
        float mx,
        float my,
        GameCardLayout& outLayout) {

        outLayout.game = &game;
        outLayout.cardRect = bounds;

        bool hovered = bounds.contains(mx, my);
        RectF card = hovered ? RectF{ bounds.x, bounds.y - 3.0f, bounds.w, bounds.h } : bounds;

        ctx.fill_round_rect(card, theme::CardRadius, hovered ? theme::CardHoverBg : theme::CardBg);
        ctx.draw_round_rect(card, theme::CardRadius, hovered ? theme::PrimaryTeal : theme::Border, hovered ? 1.5f : 1.0f);

        // Artwork header
        float imgH = card.h * 0.48f;
        RectF imgRect{ card.x + 1.0f, card.y + 1.0f, card.w - 2.0f, imgH };
        ID2D1Bitmap* bmp = assets.get_bitmap(game.imageAssetRelPath);
        if (bmp) {
            ctx.rt()->PushAxisAlignedClip(imgRect.d2d(), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            ctx.draw_bitmap_cover(bmp, imgRect, 1.0f);
            ctx.rt()->PopAxisAlignedClip();
        }
        else {
            ctx.fill_round_rect(imgRect, 10.0f, theme::SecondaryBg);
            ctx.draw_text(game.title, imgRect, FontStyleId::Heading, theme::PrimaryTeal,
                DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, true);
        }

        // Top badges over artwork
        float badgeX = card.x + 12.0f;
        float badgeY = card.y + 12.0f;
        float bw = 0.0f;
        D2D1_COLOR_F catBg = (game.category == GameCategory::Classic)
            ? theme::rgba(0xFFB454, 0.88f)
            : theme::rgba(0x101827, 0.86f);
        D2D1_COLOR_F catFg = (game.category == GameCategory::Classic)
            ? theme::rgba(0x101827)
            : theme::MainText;
        ctx.draw_badge(badgeX, badgeY, game.categoryLabel, catBg, catFg, &bw);

        if (game.supportsSmartAI) {
            ctx.draw_badge(badgeX + bw + 6.0f, badgeY, L"SMART AI",
                theme::rgba(0x20C9A6, 0.92f), theme::rgba(0x0B1320));
        }

        // Favorite heart button (top-right of image)
        outLayout.favRect = RectF{ card.x + card.w - 42.0f, card.y + 10.0f, 32.0f, 32.0f };
        bool favHover = outLayout.favRect.contains(mx, my);
        ctx.fill_round_rect(outLayout.favRect, 8.0f, theme::rgba(0x101827, favHover ? 0.92f : 0.72f));
        ctx.draw_icon(isFavorite ? IconKind::HeartFilled : IconKind::HeartOutline,
            outLayout.favRect.x + 16.0f, outLayout.favRect.y + 16.0f, 16.0f,
            isFavorite ? theme::AccentOrange : theme::MainText);

        // Text content area
        float bodyY = card.y + imgH + 12.0f;
        float pad = 14.0f;
        float cw = card.w - pad * 2.0f;

        ctx.draw_text(game.title, RectF{ card.x + pad, bodyY, cw, 24.0f },
            FontStyleId::Heading, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        ctx.draw_text(game.shortDescription, RectF{ card.x + pad, bodyY + 26.0f, cw, 44.0f },
            FontStyleId::Small, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_NEAR, true);

        // Footer row: players label, info button, Play button
        float footY = card.y + card.h - 46.0f;
        ctx.draw_text(game.playerCountLabel, RectF{ card.x + pad, footY, 90.0f, 32.0f },
            FontStyleId::Small, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        outLayout.infoRect = RectF{ card.x + card.w - 134.0f, footY, 32.0f, 32.0f };
        bool infoHover = outLayout.infoRect.contains(mx, my);
        ctx.fill_round_rect(outLayout.infoRect, 8.0f, infoHover ? theme::CardBg : theme::SecondaryBg);
        ctx.draw_round_rect(outLayout.infoRect, 8.0f, infoHover ? theme::PrimaryTeal : theme::Border, 1.0f);
        ctx.draw_icon(IconKind::Info, outLayout.infoRect.x + 16.0f, outLayout.infoRect.y + 16.0f, 15.0f,
            infoHover ? theme::PrimaryTeal : theme::SecondaryText);

        outLayout.playRect = RectF{ card.x + card.w - 94.0f, footY, 80.0f, 32.0f };
        ctx.draw_button(outLayout.playRect, L"Play", ButtonVariant::PrimaryTeal, outLayout.playRect.contains(mx, my), false, 8.0f);
    }

    CardAction GameCard::hit_test(const GameCardLayout& layout, float mx, float my) {
        if (layout.favRect.contains(mx, my)) return CardAction::ToggleFavorite;
        if (layout.infoRect.contains(mx, my)) return CardAction::ShowInfo;
        if (layout.playRect.contains(mx, my) || layout.cardRect.contains(mx, my)) return CardAction::Play;
        return CardAction::None;
    }

} // namespace bv::ui
