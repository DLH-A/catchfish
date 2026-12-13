#pragma once
#include "FishSpawnerComponent.h"

class BulletComponent : public Component {
    struct Bullet {
        Vector2 position, direction;
        int level;
        float netRadius;
    };
    FishSpawnerComponent &school_;
    ImageHandle image_;
    std::vector<Bullet> bullets_;

  public:
    explicit BulletComponent(FishSpawnerComponent &school) : school_(school) {}
    bool empty() const { return bullets_.empty(); }
    void Init() override {
        image_ = game->resourceManager->GetImage("images/bullet.png");
        game->eventBus->Subscribe(EVENT_TURRET_FIRE, this, [this](const BaseEvent *e, Component *) {
            const auto &shot = static_cast<const TurretFireEvent &>(*e);
            bullets_.push_back({shot.spawnPos, shot.direction, shot.level, shot.netRadius});
        });
    }
    void update(float dt) override {
        // Short steps also catch small fish between two rendered bullet positions.
        int steps = std::max(1, int(std::ceil(800.0f * dt / 6.0f)));
        float step = 800.0f * dt / steps;
        auto finished = [&](Bullet &bullet) {
            for (int i = 0; i < steps; ++i) {
                bullet.position = Vector2Add(bullet.position, Vector2Scale(bullet.direction, step));
                if (school_.strike(bullet.position, bullet.level, bullet.netRadius))
                    return true;
            }
            return !CheckCollisionPointRec(bullet.position, {-16, -16, 832, 632});
        };
        bullets_.erase(std::remove_if(bullets_.begin(), bullets_.end(), finished), bullets_.end());
    }
    void draw() override {
        for (const auto &b : bullets_) {
            if (!image_) {
                DrawCircleV(b.position, 5, GOLD);
                continue;
            }
            auto t = image_->texture;
            DrawTexturePro(t, {0, 0, float(t.width), float(t.height)}, {b.position.x, b.position.y, 12, 18},
                           {6, 9}, std::atan2(b.direction.y, b.direction.x) * RAD2DEG + 90, WHITE);
        }
    }
    void destroy() override { game->eventBus->UnSubscribe(EVENT_TURRET_FIRE, this); }
};
