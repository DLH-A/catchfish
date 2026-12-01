#pragma once
#include "Component.h"
#include "FishBase.h"
#include "GameEvents.h"
#include <algorithm>
#include <array>

class FishSpawnerComponent : public Component {
    inline static constexpr FishSpecies species_[] = {{"images/fish_small.png", 8, 4, 54, 105, 2, 10, 30},
                                                      {"images/fish_fast.png", 8, 4, 45, 165, 3, 15, 20},
                                                      {"images/fish_medium.png", 8, 4, 82, 85, 10, 30, 30},
                                                      {"images/fish_large.png", 12, 8, 236, 58, 15, 50, 15},
                                                      {"images/fish_rare.png", 10, 6, 130, 69, 20, 100, 5}};
    std::array<ImageHandle, std::size(species_)> images_;
    std::vector<FishBase> fish_;
    float spawnIn_ = 0;
    float encounterIn_ = 12;
    bool nextIsShark_ = true;
    Shader goldShader_{};
    SoundHandle goldSound_;

    void spawnEncounter() {
        const float side = GetRandomValue(0, 1) ? 1.f : -1.f;
        const float edge = side > 0 ? 0.f : float(GetScreenWidth());
        const float lane = float(GetRandomValue(150, 360));
        const Vector2 course{side * 650.f, float(GetRandomValue(-65, 65))};
        if (nextIsShark_) {
            FishSpecies shark = species_[3];
            shark.reward *= 2;
            Vector2 start{edge - side * shark.width * 0.5f, lane};
            fish_.emplace_back(shark, images_[3], start, Vector2Add(start, course), goldShader_);
            if (goldSound_)
                game->audioPlayer->PlaySound(goldSound_, 0.7f);
        } else {
            const int type = GetRandomValue(0, 1);
            FishSpecies small = species_[type];
            small.width = 39;
            // Three staggered rows share a heading and speed throughout the crossing.
            for (int column = 0; column < 4; ++column) {
                int rows = column % 2 ? 3 : 2;
                for (int row = 0; row < rows; ++row) {
                    Vector2 start{edge - side * (25.f + column * 40.f),
                                  lane + (row - (rows - 1) * 0.5f) * 31.f};
                    fish_.emplace_back(small, images_[type], start, Vector2Add(start, course));
                }
            }
        }
        nextIsShark_ = !nextIsShark_;
    }
    void spawn() {
        int roll = GetRandomValue(1, 100);
        size_t i = 0;
        while (i + 1 < images_.size() && roll > species_[i].weight)
            roll -= species_[i++].weight;
        const float margin = species_[i].width;
        float w = float(GetScreenWidth()), h = float(GetScreenHeight());
        Vector2 start = {float(GetRandomValue(0, int(w))), float(GetRandomValue(0, int(h)))};
        switch (GetRandomValue(0, 3)) {
        case 0:
            start.x = -margin;
            break;
        case 1:
            start.x = w + margin;
            break;
        case 2:
            start.y = -margin;
            break;
        default:
            start.y = h + margin;
            break;
        }
        Vector2 target = {float(GetRandomValue(100, int(w) - 100)),
                          float(GetRandomValue(90, int(h) - 125))};
        fish_.emplace_back(species_[i], images_[i], start, target);
    }

  public:
    void Init() override {
        goldShader_ = LoadShader(nullptr, "assets/shaders/golden_shark.fs");
        goldSound_ = game->resourceManager->GetSound("sounds/特殊事件音效.mp3");
        for (size_t i = 0; i < images_.size(); ++i)
            images_[i] = game->resourceManager->GetImage(species_[i].image);
    }
    void update(float dt) override {
        encounterIn_ -= dt;
        if (encounterIn_ <= 0) {
            spawnEncounter();
            encounterIn_ += 16;
        }
        spawnIn_ -= dt;
        if (spawnIn_ <= 0 && fish_.size() < 20u) {
            spawn();
            spawnIn_ = 0.90f;
        }
        for (auto &fish : fish_)
            fish.update(dt);
        fish_.erase(
            std::remove_if(fish_.begin(), fish_.end(), [](const FishBase &f) { return f.finished(); }),
            fish_.end());
    }
    void draw() override {
        for (const auto &fish : fish_)
            fish.draw();
    }

    void destroy() override {
        if (goldShader_.id)
            UnloadShader(goldShader_);
    }

    bool strike(Vector2 point, int damage) {
        for (auto it = fish_.rbegin(); it != fish_.rend(); ++it) {
            if (!it->hit(point))
                continue;
            it->damage(damage);
            if (it->caught()) {
                int reward = it->reward();
                game->score += reward;
                ++game->catches;
                FishCaughtEvent event(it->center(), reward, it->width());
                game->eventBus->Publish(event, this);
            }
            return true;
        }
        return false;
    }
};
