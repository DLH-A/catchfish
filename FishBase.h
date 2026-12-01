#pragma once
#include "ResourceManager.h"
#include <cmath>
#include <raymath.h>

struct FishSpecies {
    const char *image;
    int sheetFrames, swimFrames;
    float width, speed;
    int hp, reward, weight;
};

class FishBase {
    FishSpecies species_;
    ImageHandle image_;
    Vector2 center_, heading_;
    float height_, phase_;
    int hp_;

  public:
    FishBase(const FishSpecies &species, ImageHandle image, Vector2 start, Vector2 target)
        : species_(species), image_(std::move(image)), center_(start),
          heading_(Vector2Normalize(Vector2Subtract(target, start))),
          height_(image_ ? species.width * image_->texture.height /
                               (species.sheetFrames * image_->texture.width)
                         : species.width * 0.6f),
          phase_(float(GetRandomValue(0, species.swimFrames - 1))), hp_(species.hp) {}

    Vector2 center() const { return center_; }
    bool caught() const { return hp_ <= 0; }
    int reward() const { return species_.reward; }
    void damage(int amount) { hp_ -= amount; }

    bool hit(Vector2 point) const {
        // The artwork includes a shadow below the body. Test in the fish's local axes.
        Vector2 delta = Vector2Subtract(point, center_);
        float x = Vector2DotProduct(delta, heading_) / (species_.width * 0.44f);
        float y = ((-delta.x * heading_.y + delta.y * heading_.x) + height_ * 0.12f) / (height_ * 0.34f);
        return !caught() && x * x + y * y <= 1;
    }
    bool hasLeft() const {
        float margin = std::hypot(species_.width, height_) * 0.5f;
        return (heading_.x < 0 && center_.x < -margin) ||
               (heading_.x > 0 && center_.x > GetScreenWidth() + margin) ||
               (heading_.y < 0 && center_.y < -margin) ||
               (heading_.y > 0 && center_.y > GetScreenHeight() + margin);
    }
    void update(float dt) {
        center_ = Vector2Add(center_, Vector2Scale(heading_, species_.speed * dt));
        constexpr float swimFps = 5.0f;
        phase_ = std::fmod(phase_ + dt * swimFps, float(species_.swimFrames));
    }
    void draw() const {
        if (caught())
            return;
        if (!image_) {
            DrawCircleV(center_, species_.width * 0.28f, SKYBLUE);
            return;
        }
        auto t = image_->texture;
        float frameH = float(t.height) / species_.sheetFrames;
        DrawTexturePro(t, {0, int(phase_) * frameH, float(t.width), frameH},
                       {center_.x, center_.y, species_.width, height_}, {species_.width / 2, height_ / 2},
                       std::atan2(heading_.y, heading_.x) * RAD2DEG, WHITE);
    }
};
