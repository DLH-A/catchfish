#pragma once
#include "Component.h"

class BackgroundComponent : public Component {
    ImageHandle image_;

  public:
    void Init() override { image_ = game->resourceManager->GetImage("images/game_bg_2_hd.png"); }
    void draw() override {
        ClearBackground({13, 59, 75, 255});
        if (!image_)
            return;
        auto t = image_->texture;
        DrawTexturePro(t, {0, 0, float(t.width), float(t.height)},
                       {0, 0, float(GetScreenWidth()), float(GetScreenHeight())}, {}, 0, WHITE);
    }
};
