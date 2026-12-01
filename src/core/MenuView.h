#pragma once
#include "GAME.h"
#include "ResourceManager.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

enum class MenuAction { None, Start, Settings, Back, End, Home, Quit, Quieter, Louder, Music };
struct MenuButton {
    Rectangle bounds;
    const char *label;
    MenuAction action;
    bool primary = false;
};

class MenuView {
    ImageHandle panel_;
    Font font_{};
    bool chinese_ = false;
    static constexpr Color gold_{255, 222, 150, 255};
    static constexpr Color pearl_{219, 242, 237, 255};
    const char *tr(const char *cn, const char *en) const { return chinese_ ? cn : en; }
    void text(const char *label, float x, float y, float size, Color color) const {
        float w = MeasureTextEx(font_, label, size, 1).x;
        DrawTextEx(font_, label, {std::round(x - w / 2), y}, size, 1, color);
    }
    std::vector<MenuButton> buttons(GameState state, bool playing, bool music) const {
        using A = MenuAction;
        switch (state) {
        case GAME_PLAY:
            return {{{698, 14, 88, 32}, tr("设置", "Settings"), A::Settings}};
        case MENU:
            return {{{284, 272, 232, 46}, tr("开始捕鱼", "Start fishing"), A::Start, true},
                    {{284, 328, 232, 40}, tr("游戏设置", "Settings"), A::Settings},
                    {{284, 378, 232, 40}, tr("退出游戏", "Quit"), A::Quit}};
        case RESULTS:
            return {{{284, 315, 232, 46}, tr("再来一局", "Fish again"), A::Start, true},
                    {{284, 374, 232, 42}, tr("返回主菜单", "Main menu"), A::Home}};
        case SETTINGS: {
            std::vector<MenuButton> controls = {
                {{271, 221, 52, 36}, "-", A::Quieter},
                {{477, 221, 52, 36}, "+", A::Louder},
                {{284, 278, 232, 39},
                 music ? tr("背景音乐  开", "Music  ON") : tr("背景音乐  关", "Music  OFF"),
                 A::Music},
                {{284, 334, 232, 43},
                 playing ? tr("继续捕鱼", "Resume fishing") : tr("返回主菜单", "Main menu"),
                 A::Back,
                 true}};
            if (playing)
                controls.push_back({{284, 389, 232, 36}, tr("结束本局", "End this round"), A::End});
            return controls;
        }
        }
        return {};
    }

  public:
    explicit MenuView(ResourceManager &resources) : panel_(resources.GetImage("images/menu_panel.png")) {
        std::vector<int> glyphs;
        for (int i = 32; i < 127; ++i)
            glyphs.push_back(i);
        const char *letters = "背倍本标捕菜场潮出单档发返分关海黄回积继键奖降结金景局开来乐励量秒炮设深升始"
                              "收鼠束双算条退网戏续一音游鱼渔再置主左";
        int count = 0;
        int *codes = LoadCodepoints(letters, &count);
        glyphs.insert(glyphs.end(), codes, codes + count);
        UnloadCodepoints(codes);
        std::sort(glyphs.begin(), glyphs.end());
        glyphs.erase(std::unique(glyphs.begin(), glyphs.end()), glyphs.end());
        font_ = GetFontDefault();
        char *windir = nullptr;
        size_t length = 0;
        _dupenv_s(&windir, &length, "WINDIR");
        if (!windir)
            return;
        std::string windowsDirectory(windir);
        std::free(windir);
        for (auto name : {"/Fonts/Dengb.ttf", "/Fonts/simhei.ttf", "/Fonts/msyh.ttc"}) {
            auto path = windowsDirectory + name;
            if (!FileExists(path.c_str()))
                continue;
            auto font = LoadFontEx(path.c_str(), 48, glyphs.data(), int(glyphs.size()));
            if (font.texture.id && font.texture.id != GetFontDefault().texture.id) {
                font_ = font;
                chinese_ = true;
                SetTextureFilter(font_.texture, TEXTURE_FILTER_BILINEAR);
                break;
            }
        }
    }
    ~MenuView() {
        if (chinese_)
            UnloadFont(font_);
    }
    MenuAction clicked(GameState state, bool playing, bool music) const {
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            return MenuAction::None;
        for (const auto &b : buttons(state, playing, music))
            if (CheckCollisionPointRec(GetMousePosition(), b.bounds))
                return b.action;
        return MenuAction::None;
    }
    void draw(const Game &g, bool playing, int volume, bool music, int seconds, int tideLeft) const {
        if (g.state == GAME_PLAY) {
            DrawRectangleRounded({14, 14, 175, 34}, 0.5f, 8, {5, 34, 53, 218});
            text(TextFormat(tr("%d:%02d   炮 %d", "%d:%02d   Lv %d"), seconds / 60, seconds % 60,
                            g.ammoLevel),
                 101, 19, 22, pearl_);
            if (g.tide) {
                DrawRectangleRounded({248, 14, 304, 36}, 0.6f, 8, {20, 66, 68, 230});
                text(TextFormat(tr("黄金鱼潮   双倍奖励   %d秒", "Gold tide   2x catch   %ds"), tideLeft),
                     400, 20, 20, gold_);
            }
        } else {
            DrawRectangle(0, 0, 800, 600, Fade(BLACK, 0.32f));
            Rectangle box{146, 78, 508, 444};
            if (panel_) {
                auto t = panel_->texture;
                DrawTexturePro(t, {0, 0, float(t.width), float(t.height)}, box, {}, 0, WHITE);
            } else
                DrawRectangleRounded(box, 0.05f, 8, {9, 47, 63, 255});
            const char *title = tr("深海渔场", "Deep Sea Fishery");
            if (g.state == SETTINGS)
                title = tr("游戏设置", "Settings");
            if (g.state == RESULTS)
                title = tr("收网结算", "Catch report");
            text(title, 400, 133, 46, gold_);
            DrawLine(305, 193, 495, 193, Fade(gold_, 0.6f));
            if (g.state == MENU) {
                text(tr("90 秒捕鱼", "90 seconds at sea"), 400, 211, 23, pearl_);
                text(tr("鼠标左键发炮   U 升档   J 降档", "Click to fire   U / J to change power"), 400,
                     455, 17, pearl_);
            } else if (g.state == SETTINGS) {
                text(TextFormat(tr("音量 %d%%", "Volume %d%%"), volume), 400, 228, 22, pearl_);
            } else {
                text(TextFormat(tr("捕鱼 %d 条", "Fish caught  %d"), g.catches), 400, 214, 24, pearl_);
                text(TextFormat(tr("积分 %d", "Score  %d"), g.score), 400, 254, 29, gold_);
            }
        }
        for (const auto &b : buttons(g.state, playing, music)) {
            bool hover = CheckCollisionPointRec(GetMousePosition(), b.bounds);
            DrawRectangleRounded(b.bounds, 0.35f, 8, hover ? GOLD : Color{185, 152, 87, 255});
            Rectangle inner{b.bounds.x + 1.5f, b.bounds.y + 1.5f, b.bounds.width - 3, b.bounds.height - 3};
            Color fill = b.primary ? Color{14, 107, 108, 255} : Color{12, 62, 82, 255};
            DrawRectangleRounded(inner, 0.35f, 8, hover ? ColorBrightness(fill, 0.22f) : fill);
            float size = b.bounds.height < 37 ? 18.f : 22.f;
            text(b.label, b.bounds.x + b.bounds.width / 2, b.bounds.y + (b.bounds.height - size) / 2, size,
                 b.primary ? gold_ : pearl_);
        }
    }
};
