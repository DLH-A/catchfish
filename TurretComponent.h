#pragma once
#include "Component.h"
#include "TurretProgress.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <raymath.h>

class TurretComponent : public Component {
    ImageHandle base_, digits_;
    std::array<ImageHandle, TurretProgress::maxLevel> cannons_;
    int unlockedLevel_;
    SoundHandle shot_;
    Vector2 heading_{0, -1};
    bool charging_ = false;
    float held_ = 0;
    float cooldown_ = 0;
    static constexpr float fireInterval = 0.25f;
    static constexpr float tapTime = 0.18f, fullTime = 1.2f;

    // The saddle is centred at x=425 in the atlas. Keep its 210 px centre section at native size.
    struct Dock {
        float width = float(GetScreenWidth());
        float bottom = float(GetScreenHeight());
        Vector2 pivot() const { return {width / 2, bottom - 22}; }
        Rectangle button(int side) const { return {pivot().x + side * 82 - 20, bottom - 33, 40, 28}; }
        float leftWidth() const { return pivot().x - 105; }
        float energyX(int slot) const { return (28 + slot * 22 - 12) * leftWidth() / 308; }
        Rectangle meter() const {
            float right = pivot().x + 105;
            float scale = (width-right)/230.f;
            return {right+15*scale,bottom-22,208*scale,14};
        }
        void draw(Texture2D atlas) const {
            const float y = bottom - 70;
            const float right = pivot().x + 105;
            DrawTexturePro(atlas, {12, 0, 308, 70}, {0, y, leftWidth(), 70}, {}, 0, WHITE);
            DrawTexturePro(atlas, {320, 0, 210, 70}, {leftWidth(), y, 210, 70}, {}, 0, WHITE);
            DrawTexturePro(atlas, {530, 0, 230, 70}, {right, y, width - right, 70}, {}, 0, WHITE);
            DrawTexturePro(atlas, {92, 78, 33.5f, 25}, button(-1), {}, 0, WHITE);
            DrawTexturePro(atlas, {4, 78, 34, 25}, button(1), {}, 0, WHITE);
        }
    };
    float barrelLength() const {
        const auto &cannon = cannons_[game->ammoLevel - 1];
        return cannon ? cannon->texture.height * 0.85f * 0.55f : 35.f;
    }

  public:
    explicit TurretComponent(int unlockedLevel) : unlockedLevel_(unlockedLevel) {}

    void cancelCharge() { charging_ = false; held_ = 0; }
    void Init() override {
        base_ = game->resourceManager->GetImage("images/turret_base.png");
        digits_ = game->resourceManager->GetImage("images/coinText.png");
        for (int i = 0; i < unlockedLevel_; ++i)
            cannons_[i] = game->resourceManager->GetImage("images/cannon" + std::to_string(i + 1) + ".png");
        shot_ = game->resourceManager->GetSound("sounds/shoot.mp3");
    }
    void update(float dt) override {
        cooldown_ = std::max(0.f, cooldown_ - dt);
        const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const Dock dock;
        const bool up = click && CheckCollisionPointRec(GetMousePosition(), dock.button(1));
        const bool down = click && CheckCollisionPointRec(GetMousePosition(), dock.button(-1));
        if (up || IsKeyPressed(KEY_U))
            game->ammoLevel = std::min(unlockedLevel_, game->ammoLevel + 1);
        if (down || IsKeyPressed(KEY_J))
            game->ammoLevel = std::max(1, game->ammoLevel - 1);
        Vector2 aim = Vector2Subtract(GetMousePosition(), dock.pivot());
        aim.y = std::min(0.0f, aim.y);
        if (Vector2LengthSqr(aim) > 0)
            heading_ = Vector2Normalize(aim);
        if (up || down || !IsWindowFocused()) { cancelCharge(); return; }
        int cost = game->ammoLevel;
        if (click && game->energy >= cost) {
            charging_ = true;
            held_ = 0;
        }
        if (!charging_) return;
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) held_ = std::min(fullTime,held_+dt);
        if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        float radius = held_ < tapTime ? 0.f : 45.f + 75.f*(held_-tapTime)/(fullTime-tapTime);
        cancelCharge();
        if (cooldown_ > 0 || game->energy < cost) return;
        game->energy -= cost;
        cooldown_ = fireInterval;
        auto muzzle = Vector2Add(dock.pivot(), Vector2Scale(heading_, barrelLength()));
        TurretFireEvent shot(muzzle, heading_, game->ammoLevel, radius);
        game->eventBus->Publish(shot, this);
        if (shot_)
            game->audioPlayer->PlaySound(shot_, 0.45f);
    }
    void draw() override {
        const Dock dock;
        if (base_) {
            dock.draw(base_->texture);
            if (charging_ && held_ > 0) {
                Rectangle fill = dock.meter();
                float fraction = held_ / fullTime;
                fill.width *= fraction;
                DrawTexturePro(base_->texture,{1,104,210*fraction,15},fill,{},0,WHITE);
            }
        }
        if (digits_) {
            int energy = game->energy;
            for (int i = 5; i >= 0; --i) {
                DrawTexturePro(digits_->texture, {float(energy % 10) * 36, 0, 36, 49},
                               {dock.energyX(i), dock.bottom - 26, 15, 20}, {7.5f, 0}, 0, WHITE);
                energy /= 10;
            }
        }
        const auto &cannon = cannons_[game->ammoLevel - 1];
        if (cannon) {
            auto t = cannon->texture;
            float h = t.height * 0.85f, w = t.width * 0.85f;
            const Vector2 pivot = dock.pivot();
            DrawTexturePro(t, {0, 0, float(t.width), float(t.height)}, {pivot.x, pivot.y, w, h},
                           {w / 2, barrelLength()}, std::atan2(heading_.y, heading_.x) * RAD2DEG + 90, WHITE);
        }
    }
};
