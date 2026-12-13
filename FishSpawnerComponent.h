#pragma once
#include "Component.h"
#include "FishBase.h"
#include "GameEvents.h"
#include <algorithm>
#include <array>

class FishSpawnerComponent : public Component {
    std::array<ImageHandle, FishCatalog::ordinary.size()> images_;
    std::vector<FishBase> fish_;
    float spawnIn_ = 0;
    float encounterIn_ = 2;
    bool nextIsShark_ = false;
    static constexpr float encounterInterval = 12;
    Shader goldShader_{};
    SoundHandle goldSound_;

    void spawnEncounter() {
        const float side = GetRandomValue(0, 1) ? 1.f : -1.f;
        const float edge = side > 0 ? 0.f : float(GetScreenWidth());
        const float lane = float(GetRandomValue(150, 360));
        const Vector2 course{side * 650.f, float(GetRandomValue(-65, 65))};
        if (nextIsShark_) {
            const auto &shark = FishCatalog::goldenShark;
            Vector2 start{edge - side * shark.width * 0.5f, lane};
            fish_.emplace_back(shark, images_[3], start, Vector2Add(start, course), goldShader_);
            if (goldSound_)
                game->audioPlayer->PlaySound(goldSound_, 0.7f);
        } else {
            const int type = GetRandomValue(0, 1);
            FishSpecies small = FishCatalog::ordinary[type];
            small.width = 44;
            // A tapered school crosses in one lane and stays together until caught.
            constexpr int formation[] = {1, 2, 3, 3, 2, 1};
            for (int column = 0; column < int(std::size(formation)); ++column) {
                int rows = formation[column];
                for (int row = 0; row < rows; ++row) {
                    Vector2 start{edge - side * (22.f + column * 37.f),
                                  lane + (row - (rows - 1) * 0.5f) * 33.f};
                    fish_.emplace_back(small, images_[type], start, Vector2Add(start, course));
                }
            }
        }
        nextIsShark_ = !nextIsShark_;
    }
    void spawn() {
        int roll = GetRandomValue(1, 100);
        size_t i = 0;
        while (i + 1 < images_.size() && roll > FishCatalog::ordinary[i].weight)
            roll -= FishCatalog::ordinary[i++].weight;
        const float margin = FishCatalog::ordinary[i].width;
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
        fish_.emplace_back(FishCatalog::ordinary[i], images_[i], start, target);
    }

  public:
    void Init() override {
        goldShader_ = LoadShader(nullptr, FishCatalog::goldShaderPath);
        goldSound_ = game->resourceManager->GetSound("sounds/特殊事件音效.mp3");
        for (size_t i = 0; i < images_.size(); ++i)
            images_[i] = game->resourceManager->GetImage(FishCatalog::ordinary[i].image);
    }
    void update(float dt) override {
        encounterIn_ -= dt;
        if (encounterIn_ <= 0) {
            spawnEncounter();
            encounterIn_ += encounterInterval;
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

    bool strike(Vector2 point, int damage, float radius = 0) {
        auto target = std::find_if(fish_.rbegin(), fish_.rend(),
                                   [&](const FishBase &fish) { return fish.hit(point); });
        if (target == fish_.rend()) return false;
        constexpr float tapNetDiameter = 65.f;
        NetOpenedEvent net(point, radius > 0 ? 2 * radius : tapNetDiameter);
        game->eventBus->Publish(net,this);
        auto applyHit = [&](FishBase &fish) {
            fish.damage(damage);
            if (!fish.caught()) return;
            game->energy += fish.reward();
            ++game->catches;
            FishCaughtEvent event(fish.center(), fish.reward());
            game->eventBus->Publish(event, this);
        };
        applyHit(*target);
        if (radius > 0) {
            for (auto &fish : fish_) {
                if (&fish != &*target && !fish.caught() && CheckCollisionPointCircle(fish.center(),point,radius))
                    applyHit(fish);
            }
        }
        return true;
    }
};
