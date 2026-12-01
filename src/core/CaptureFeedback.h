#pragma once
#include "Component.h"
#include "GameEvents.h"
#include <algorithm>
#include <cmath>

class CaptureFeedback : public Component {
    struct Catch {
        Vector2 center;
        int reward;
        float age;
    };
    std::vector<Catch> effects_;
    ImageHandle coin_;
    SoundHandle chime_;

  public:
    void Init() override {
        coin_ = game->resourceManager->GetImage("images/coinAni1.png");
        chime_ = game->resourceManager->GetSound("sounds/shootandwang.mp3");
        game->eventBus->Subscribe(EVENT_FISH_CAUGHT, this, [this](const BaseEvent *e, Component *) {
            const auto &caught = static_cast<const FishCaughtEvent &>(*e);
            effects_.push_back({caught.position, caught.reward, 0});
            if (chime_)
                game->audioPlayer->PlaySound(chime_, 0.65f);
        });
    }
    void update(float dt) override {
        for (auto &fx : effects_)
            fx.age += dt;
        effects_.erase(std::remove_if(effects_.begin(), effects_.end(),
                                      [](const Catch &fx) { return fx.age >= 1.05f; }),
                       effects_.end());
    }
    void draw() override {
        for (const auto &fx : effects_) {
            float alpha = std::clamp((1.05f - fx.age) * 2.2f, 0.f, 1.f);
            float ring = 12 + fx.age * 65;
            DrawRing(fx.center, ring, ring + 2, 0, 360, 48, Fade(GOLD, alpha * (1 - fx.age / 1.05f)));
            Vector2 p = {fx.center.x, fx.center.y - 16 - fx.age * 40};
            const char *points = TextFormat("+%i", fx.reward);
            DrawText(points, int(p.x) + 1, int(p.y) + 2, 24, Fade(BLACK, alpha));
            DrawText(points, int(p.x), int(p.y), 24, Fade(GOLD, alpha));
            if (coin_) {
                int frame = int(fx.age * 12) % 10;
                DrawTexturePro(coin_->texture, {0, float(frame * 60), 60, 60}, {p.x - 13, p.y + 11, 25, 25},
                               {12, 12}, 0, Fade(WHITE, alpha));
            }
        }
    }
    void destroy() override { game->eventBus->UnSubscribe(EVENT_FISH_CAUGHT, this); }
};
