#pragma once
#include "Component.h"
#include <array>
#include <cmath>
#include <raymath.h>

class TurretComponent : public Component {
    ImageHandle base_, digits_;
    std::array<ImageHandle, 7> cannons_;
    SoundHandle shot_;
    Vector2 pivot_{400, 565}, heading_{0, -1};
    static constexpr Rectangle lower{352,560,40,30}, higher{490,560,40,30};
    static constexpr float barrelLength = 43;

  public:
    void Init() override {
        base_ = game->resourceManager->GetImage("images/turret_base.png");
        digits_ = game->resourceManager->GetImage("images/coinText.png");
        for (int i = 0; i < int(cannons_.size()); ++i)
            cannons_[i] = game->resourceManager->GetImage("images/cannon" + std::to_string(i + 1) + ".png");
        shot_ = game->resourceManager->GetSound("sounds/shoot.mp3");
    }
    void update(float) override {
        const bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const bool up = click && CheckCollisionPointRec(GetMousePosition(), higher);
        const bool down = click && CheckCollisionPointRec(GetMousePosition(), lower);
        if (up || IsKeyPressed(KEY_U))
            game->ammoLevel = std::min(7, game->ammoLevel + 1);
        if (down || IsKeyPressed(KEY_J))
            game->ammoLevel = std::max(1, game->ammoLevel - 1);
        Vector2 aim = Vector2Subtract(GetMousePosition(), pivot_);
        aim.y = std::min(0.0f, aim.y);
        if (Vector2LengthSqr(aim) > 0)
            heading_ = Vector2Normalize(aim);
        if (up || down) return;
        int cost = game->ammoLevel;
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || game->score < cost)
            return;
        game->score -= cost;
        auto muzzle = Vector2Add(pivot_, Vector2Scale(heading_, barrelLength));
        TurretFireEvent shot(muzzle, heading_, game->ammoLevel);
        game->eventBus->Publish(shot, this);
        if (shot_)
            game->audioPlayer->PlaySound(shot_, 0.45f);
    }
    void draw() override {
        if (base_) {
            DrawTextureRec(base_->texture, {0, 0, 765, 72}, {17, 528}, WHITE);
            DrawTexturePro(base_->texture,{92,78,33.5f,25},lower,{},0,WHITE);
            DrawTexturePro(base_->texture,{4,78,34,25},higher,{},0,WHITE);
        }
        if (digits_) {
            int score = game->score;
            for (int i = 5; i >= 0; --i) {
                DrawTexturePro(digits_->texture, {float(score % 10) * 36, 0, 36, 49},
                               {34.0f + i * 22, 572, 15, 20}, {}, 0, WHITE);
                score /= 10;
            }
        }
        const auto &cannon = cannons_[game->ammoLevel - 1];
        if (cannon) {
            auto t = cannon->texture;
            float h = t.height * 0.85f, w = t.width * 0.85f;
            DrawTexturePro(t, {0, 0, float(t.width), float(t.height)}, {pivot_.x, pivot_.y, w, h},
                           {w / 2, barrelLength}, std::atan2(heading_.y, heading_.x) * RAD2DEG + 90, WHITE);
        }
    }
};
