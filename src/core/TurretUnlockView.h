#pragma once
#include "GuidePageView.h"
#include "TurretProgress.h"
#include <algorithm>
#include <array>
#include <string>

class TurretUnlockView : private GuidePageView {
    std::array<ImageHandle, TurretProgress::maxLevel> cannons_;
    int selected_ = 1;

    static constexpr Rectangle upgradeButton{529, 477, 200, 39};
    static Rectangle card(int level) { return {47, 105 + 62.f * (level - 1), 183, 58}; }

    void cannon(int level, Vector2 center, float maxWidth, float maxHeight, Color tint) const {
        const auto &image = cannons_[level - 1];
        if (!image)
            return;
        const auto &texture = image->texture;
        const float scale = std::min(maxWidth / texture.width, maxHeight / texture.height);
        const float w = texture.width * scale;
        const float h = texture.height * scale;
        DrawTexturePro(texture, {0, 0, float(texture.width), float(texture.height)}, {center.x, center.y, w, h},
                       {w / 2, h / 2}, 0, tint);
    }

  public:
    explicit TurretUnlockView(ResourceManager &resources) : GuidePageView(resources) {
        for (int i = 0; i < int(cannons_.size()); ++i)
            cannons_[i] = resources.GetImage("images/cannon" + std::to_string(i + 1) + ".png");
    }

    void selectNext(const TurretProgress &progress) {
        selected_ = std::min(progress.unlockedLevel() + 1, TurretProgress::maxLevel);
    }

    int clicked(const TurretProgress &progress) {
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            return 0;
        const Vector2 mouse = GetMousePosition();
        for (int level = 1; level <= TurretProgress::maxLevel; ++level) {
            if (CheckCollisionPointRec(mouse, card(level))) {
                selected_ = level;
                return 0;
            }
        }
        return CheckCollisionPointRec(mouse, upgradeButton) && progress.canUnlock(selected_) ? selected_ : 0;
    }

    void draw(Font font, bool cn, const TurretProgress &progress) const {
        drawPage(font, cn ? "炮塔解锁" : "Turret upgrades");
        label(font, TextFormat(cn ? "可用积分 %d" : "Points: %d", progress.points()), 437, 57, 20, pearl);
        for (int level = 1; level <= TurretProgress::maxLevel; ++level) {
            const Rectangle rect = card(level);
            const bool unlocked = level <= progress.unlockedLevel();
            drawCard(rect, level == selected_);
            cannon(level, {rect.x + 36, rect.y + 29}, 59, 48, unlocked ? WHITE : Fade(WHITE, 0.62f));
            label(font, TextFormat(cn ? "%d 级炮塔" : "Turret %d", level), rect.x + 68, rect.y + 8, 19,
                  level == selected_ ? gold : pearl);
            label(font, unlocked ? (cn ? "已解锁" : "Unlocked") : (cn ? "未解锁" : "Locked"), rect.x + 68,
                  rect.y + 33, 15, muted);
        }

        drawPreview();
        cannon(selected_, {498, 237}, 320, 226, WHITE);
        drawInfo();
        label(font, TextFormat(cn ? "%d 级炮塔" : "Level %d turret", selected_), 264, 392, 25, gold);
        label(font, TextFormat(cn ? "单发能量 %d    伤害 %d" : "Energy per shot: %d    Damage: %d", selected_,
                               selected_), 264, 430, cn ? 18.f : 17.f, pearl);
        DrawLine(264, 459, 730, 459, Fade(brass, 0.5f));

        if (selected_ <= progress.unlockedLevel()) {
            label(font, cn ? "已解锁，可在捕鱼时切换" : "Unlocked. Switch to it while fishing.", 264, 487, 18, muted);
            return;
        }

        label(font, TextFormat(cn ? "解锁花费 %d 积分" : "Unlock cost: %d points", TurretProgress::upgradeCost),
              264, 487, 18, pearl);
        const bool canUnlock = progress.canUnlock(selected_);
        const bool hover = canUnlock && CheckCollisionPointRec(GetMousePosition(), upgradeButton);
        const Color fill = canUnlock ? Color{14, 107, 108, 255} : Color{19, 56, 68, 255};
        frame(upgradeButton, hover ? ColorBrightness(fill, 0.22f) : fill, canUnlock ? gold : muted);
        const char *caption = cn ? "解锁炮塔" : "Unlock turret";
        if (!canUnlock) {
            caption = selected_ != progress.unlockedLevel() + 1
                          ? (cn ? "先解锁上一级" : "Unlock previous level")
                          : (cn ? "积分不足" : "Not enough points");
        }
        const float width = MeasureTextEx(font, caption, 18, 1).x;
        label(font, caption, upgradeButton.x + (upgradeButton.width - width) / 2, 487, 18, canUnlock ? gold : muted);
    }
};
