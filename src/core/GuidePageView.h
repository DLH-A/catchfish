#pragma once
#include "ResourceManager.h"

class GuidePageView {
    ImageHandle background_, panel_;

  protected:
    static constexpr Color brass{182, 149, 88, 255};
    static constexpr Color gold{255, 223, 157, 255};
    static constexpr Color pearl{225, 245, 241, 255};
    static constexpr Color muted{161, 204, 199, 255};
    static constexpr Rectangle preview{246, 105, 504, 264};
    static constexpr Rectangle info{246, 380, 504, 155};

    explicit GuidePageView(ResourceManager &resources)
        : background_(resources.GetImage("images/game_bg_2_hd.png")),
          panel_(resources.GetImage("images/menu_panel.png")) {}

    static void label(Font font, const char *text, float x, float y, float size, Color color) {
        DrawTextEx(font, text, {x, y}, size, 1, color);
    }

    static void frame(Rectangle rect, Color fill, Color edge) {
        DrawRectangleRec(rect, fill);
        DrawRectangleLinesEx(rect, 1, edge);
    }

    static void drawCard(Rectangle rect, bool active) {
        Color fill = active ? Color{14, 85, 87, 255} : Color{8, 47, 64, 255};
        if (CheckCollisionPointRec(GetMousePosition(), rect))
            fill = ColorBrightness(fill, 0.10f);
        frame(rect, fill, active ? gold : Color{51, 94, 102, 255});
        if (active)
            DrawRectangleRec({rect.x, rect.y, 3, rect.height}, gold);
    }

    void drawPage(Font font, const char *title) const {
        DrawRectangle(0, 0, 800, 600, Fade(BLACK, 0.48f));
        Rectangle page{15, 14, 770, 572};
        if (panel_) {
            const auto &texture = panel_->texture;
            DrawTexturePro(texture, {0, 0, float(texture.width), float(texture.height)}, page, {}, 0, WHITE);
        } else
            DrawRectangleRec(page, {6, 40, 58, 255});

        label(font, title, 112, 49, 34, gold);
        DrawLine(48, 93, 750, 93, Fade(brass, 0.58f));
    }

    void drawPreview() const {
        DrawRectangleRec(preview, {14, 69, 82, 255});
        if (background_) {
            const auto &texture = background_->texture;
            float h = texture.width * preview.height / preview.width;
            DrawTexturePro(texture, {0, (texture.height - h) / 2, float(texture.width), h}, preview, {}, 0,
                           WHITE);
        }
        DrawRectangleLinesEx(preview, 2, brass);
    }

    static void drawInfo() { frame(info, {8, 44, 60, 255}, {58, 100, 105, 255}); }
};
