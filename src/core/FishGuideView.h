#pragma once
#include "FishCatalog.h"
#include "GuidePageView.h"
#include <algorithm>
#include <cmath>

class FishGuideView : private GuidePageView {
    std::array<ImageHandle, FishCatalog::count> images_;
    Shader gold_{};
    size_t selected_ = 0;
    float time_ = 0;

    static Rectangle card(size_t i) { return {47, 105 + 73.f * i, 183, 65}; }
    void fish(size_t index, int pose, Vector2 center, float width, float maxHeight) const {
        const auto &image = images_[index];
        if (!image)
            return;
        const auto &t = image->texture;
        float frameHeight = float(t.height) / FishCatalog::at(index).sheetFrames;
        const float scale = std::min(width / t.width, maxHeight / frameHeight);
        float w = t.width * scale, h = frameHeight * scale;
        bool gilt = index == FishCatalog::goldIndex && gold_.id;
        if (gilt)
            BeginShaderMode(gold_);
        DrawTexturePro(t, {0, pose * frameHeight, float(t.width), frameHeight}, {center.x, center.y, w, h},
                       {w / 2, h / 2}, 0, WHITE);
        if (gilt)
            EndShaderMode();
    }

  public:
    explicit FishGuideView(ResourceManager &resources) : GuidePageView(resources) {
        for (size_t i = 0; i < images_.size(); ++i)
            images_[i] = resources.GetImage(FishCatalog::at(i).image);
        gold_ = LoadShader(nullptr, FishCatalog::goldShaderPath);
    }
    ~FishGuideView() {
        if (gold_.id)
            UnloadShader(gold_);
    }
    void update(float dt) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            for (size_t i = 0; i < images_.size(); ++i)
                if (CheckCollisionPointRec(GetMousePosition(), card(i)) && selected_ != i) {
                    selected_ = i;
                    time_ = 0;
                    break;
                }
        time_ += dt;
    }
    void draw(Font font, bool cn) const {
        drawPage(font, cn ? "鱼类图鉴" : "Fish guide");
        for (size_t i = 0; i < images_.size(); ++i) {
            Rectangle r = card(i);
            bool active = i == selected_;
            drawCard(r, active);
            fish(i, 0, {r.x + 46, r.y + 34}, 75, 48);
            const auto &item = FishCatalog::at(i);
            label(font, cn ? item.name : item.englishName, r.x + 88, r.y + 23, cn ? 19.f : 14.f,
                  active ? gold : pearl);
        }

        const auto &item = FishCatalog::at(selected_);
        drawPreview();
        const int pose = int(std::fmod(time_ * FishCatalog::swimFps, float(item.swimFrames)));
        Vector2 center{preview.x + preview.width / 2 + 24 * std::sin(time_ * 0.65f),
                       preview.y + preview.height / 2 + 5 * std::sin(time_ * 1.2f)};
        fish(selected_, pose, center, 94 + item.width * 0.85f, 188);

        drawInfo();
        label(font, cn ? item.name : item.englishName, 264, 392, 25, gold);
        label(font, cn ? item.description : item.englishDescription, 264, 429, cn ? 16.f : 14.f, pearl);
        DrawLine(264, 459, 730, 459, Fade(brass, 0.5f));
        const char *names[] = {cn ? "生命值" : "Health", cn ? "捕获能量" : "Energy", cn ? "游速" : "Speed",
                               cn ? "体长" : "Length"};
        const int values[] = {item.hp, item.reward, int(item.speed), int(item.width)};
        const char *units[] = {"", "", " px/s", " px"};
        for (int i = 0; i < 4; ++i) {
            float x = 264 + i * 119.f;
            label(font, names[i], x, 469, 15, muted);
            label(font, TextFormat("%d%s", values[i], units[i]), x, 493, 20, pearl);
        }
    }
};
