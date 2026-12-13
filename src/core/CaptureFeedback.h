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
    struct Net {
        Vector2 center;
        float diameter, age;
    };
    std::vector<Catch> effects_;
    std::vector<Net> nets_;
    ImageHandle coin_, digits_, web_;
    SoundHandle chime_;

  public:
    bool empty() const { return effects_.empty() && nets_.empty(); }
    void Init() override {
        coin_ = game->resourceManager->GetImage("images/coinAni1.png");
        digits_ = game->resourceManager->GetImage("images/coinText.png");
        web_ = game->resourceManager->GetImage("images/web.png");
        chime_ = game->resourceManager->GetSound("sounds/shootandwang.mp3");
        game->eventBus->Subscribe(EVENT_FISH_CAUGHT, this, [this](const BaseEvent *e, Component *) {
            const auto &caught = static_cast<const FishCaughtEvent &>(*e);
            effects_.push_back({caught.position, caught.reward, 0});
            if (chime_)
                game->audioPlayer->PlaySound(chime_, 0.65f);
        });
        game->eventBus->Subscribe(EVENT_NET_OPENED, this, [this](const BaseEvent *e, Component *) {
            const auto &net = static_cast<const NetOpenedEvent &>(*e);
            nets_.push_back({net.position,net.diameter,0});
        });
    }
    void update(float dt) override {
        for (auto &fx : effects_)
            fx.age += dt;
        effects_.erase(std::remove_if(effects_.begin(), effects_.end(),
                                      [](const Catch &fx) { return fx.age >= 1.45f; }),
                       effects_.end());
        for (auto &net : nets_) net.age += dt;
        nets_.erase(std::remove_if(nets_.begin(),nets_.end(),
                                  [](const Net &net){ return net.age >= 0.83f; }),nets_.end());
    }
    void draw() override {
        if (web_) {
            for (const auto &fx : nets_) {
                float progress = std::min(fx.age / 0.25f, 1.f);
                float opened = 1.f - (1.f - progress) * (1.f - progress);
                float size = fx.diameter * (0.12f + 0.88f * opened);
                float opacity = std::clamp((0.83f - fx.age) / 0.28f, 0.f, 1.f);
                DrawTexturePro(web_->texture, {19, 20, 203, 204}, {fx.center.x, fx.center.y, size, size},
                               {size / 2, size / 2}, (1.f - opened) * 32, Fade(WHITE, opacity));
            }
        }
        for (const auto &fx : effects_) {
            float alpha = std::clamp((1.45f - fx.age) * 2.2f, 0.f, 1.f);
            if (fx.age < 0.35f)
                continue;
            auto number = std::to_string(fx.reward);
            float totalWidth = 27.f + 17.f * number.size();
            Vector2 p = {
                std::clamp(fx.center.x - totalWidth / 2 + 27, 27.f, GetScreenWidth() - totalWidth + 27),
                std::max(8.f, fx.center.y - 19 - (fx.age - 0.35f) * 40)};
            if (digits_) {
                for (char digit : number) {
                    DrawTexturePro(digits_->texture, {36.f * (digit - '0'), 0, 36, 49}, {p.x, p.y, 17, 24},
                                   {}, 0, Fade(WHITE, alpha));
                    p.x += 17;
                }
                p.x -= 17.f * number.size();
            }
            if (coin_) {
                int frame = int(fx.age * 12) % 10;
                DrawTexturePro(coin_->texture, {0, float(frame * 60), 60, 60}, {p.x - 13, p.y + 11, 25, 25},
                               {12, 12}, 0, Fade(WHITE, alpha));
            }
        }
    }
    void destroy() override {
        game->eventBus->UnSubscribe(EVENT_FISH_CAUGHT, this);
        game->eventBus->UnSubscribe(EVENT_NET_OPENED, this);
    }
};
