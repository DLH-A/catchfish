#pragma once
#include "ResourceManager.h"
#include <algorithm>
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
    Shader goldShader_{};
    float deathAge_ = 0;
    static constexpr float struggleDuration = 0.78f;

  public:
    FishBase(const FishSpecies &species, ImageHandle image, Vector2 start, Vector2 target,
             Shader goldShader = {})
        : species_(species), image_(std::move(image)), center_(start),
          heading_(Vector2Normalize(Vector2Subtract(target, start))),
          height_(image_ ? species.width * image_->texture.height /
                               (species.sheetFrames * image_->texture.width)
                         : species.width * 0.6f),
          phase_(float(GetRandomValue(0, species.swimFrames - 1))), hp_(species.hp),
          goldShader_(goldShader) {}

    Vector2 center() const { return center_; }
    bool caught() const { return hp_ <= 0; }
    int reward() const { return species_.reward; }
    float width() const { return species_.width; }
    bool finished() const { return caught() ? deathAge_ >= struggleDuration : hasLeft(); }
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
        if (caught()) {
            deathAge_ += dt;
            return;
        }
        center_ = Vector2Add(center_, Vector2Scale(heading_, species_.speed * dt));
        constexpr float swimFps = 5.0f;
        phase_ = std::fmod(phase_ + dt * swimFps, float(species_.swimFrames));
    }
    void draw() const {
        if (!image_) {
            DrawCircleV(center_, species_.width * 0.28f, SKYBLUE);
            return;
        }
        auto t = image_->texture;
        float frameH = float(t.height) / species_.sheetFrames;
        int frame = int(phase_);
        float angle = std::atan2(heading_.y, heading_.x) * RAD2DEG;
        float alpha = 1;
        if (caught()) {
            float progress = std::clamp(deathAge_ / struggleDuration, 0.f, 1.f);
            int poses = species_.sheetFrames - species_.swimFrames;
            frame = species_.swimFrames + int(progress * 2 * poses) % poses;
            angle += 10 * std::sin(progress * 6 * PI) * (1 - progress);
            alpha = std::min(1.f, (1 - progress) * 4);
        }
        if (goldShader_.id)
            BeginShaderMode(goldShader_);
        DrawTexturePro(t, {0, frame * frameH, float(t.width), frameH},
                       {center_.x, center_.y, species_.width, height_}, {species_.width / 2, height_ / 2},
                       angle, Fade(WHITE, alpha));
        if (goldShader_.id) {
            EndShaderMode();
            // Small glints travel across the shark, following it through the water.
            for (int i = 0; i < 3; ++i) {
                float cycle = std::fmod(float(GetTime()) * 0.8f + i / 3.f, 1.f);
                float radius = 4 * std::sin(cycle * PI);
                Vector2 p =
                    Vector2Add(center_, Vector2Scale(heading_, (cycle - 0.5f) * species_.width * 0.7f));
                p.y -= height_ * (0.12f + 0.11f * std::sin(i * 2.f + cycle * PI));
                DrawLineEx({p.x - radius, p.y}, {p.x + radius, p.y}, 1.3f, Fade(RAYWHITE, alpha));
                DrawLineEx({p.x, p.y - radius}, {p.x, p.y + radius}, 1.3f, Fade(GOLD, alpha));
            }
        }
    }
};
