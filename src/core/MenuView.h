#pragma once
#include "FishGuideView.h"
#include "GAME.h"
#include "ResourceManager.h"
#include "TurretUnlockView.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

enum class MenuAction { None, Start, Guide, Turrets, Settings, Back, End, Home, Quit, Quieter, Louder, Music };
struct MenuButton {
    Rectangle bounds;
    const char *label;
    MenuAction action;
    bool primary = false;
};

class MenuView {
    ImageHandle panel_;
    std::unique_ptr<FishGuideView> guide_;
    std::unique_ptr<TurretUnlockView> turretUnlock_;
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
            return {{{284, 224, 232, 44}, tr("开始捕鱼", "Start fishing"), A::Start, true},
                    {{284, 276, 232, 37}, tr("鱼类图鉴", "Fish guide"), A::Guide},
                    {{284, 319, 232, 37}, tr("炮塔解锁", "Turret upgrades"), A::Turrets},
                    {{284, 362, 232, 37}, tr("游戏设置", "Settings"), A::Settings},
                    {{284, 405, 232, 37}, tr("退出游戏", "Quit"), A::Quit}};
        case FISH_GUIDE:
        case TURRET_UNLOCK:
            return {{{624, 46, 107, 35}, tr("返回", "Back"), A::Home}};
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
        std::string repertoire = std::string(letters) +
                                 "鱼类图鉴生命值捕获能量游速体长点射按蓄力炮塔解锁可用级已未伤害花费先上不足切换在时剩余";
        for (size_t i = 0; i < FishCatalog::count; ++i) {
            const auto &item = FishCatalog::at(i);
            repertoire += item.name;
            repertoire += item.description;
        }
        int *codes = LoadCodepoints(repertoire.c_str(), &count);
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
    void openGuide(ResourceManager &resources) {
        if (!guide_)
            guide_ = std::make_unique<FishGuideView>(resources);
    }
    void updateGuide(float dt) { guide_->update(dt); }
    void openTurrets(ResourceManager &resources, const TurretProgress &progress) {
        if (!turretUnlock_)
            turretUnlock_ = std::make_unique<TurretUnlockView>(resources);
        turretUnlock_->selectNext(progress);
    }
    int clickedUpgrade(const TurretProgress &progress) { return turretUnlock_->clicked(progress); }

    MenuAction clicked(GameState state, bool playing, bool music) const {
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            return MenuAction::None;
        for (const auto &b : buttons(state, playing, music))
            if (CheckCollisionPointRec(GetMousePosition(), b.bounds))
                return b.action;
        return MenuAction::None;
    }
    void draw(const Game &g, const TurretProgress &progress, bool playing, int volume, bool music,
              int seconds) const {
        if (g.state == FISH_GUIDE) {
            guide_->draw(font_, chinese_);
        } else if (g.state == TURRET_UNLOCK) {
            turretUnlock_->draw(font_, chinese_, progress);
        } else if (g.state == GAME_PLAY) {
            DrawRectangleRounded({14, 14, 175, 34}, 0.5f, 8, {5, 34, 53, 218});
            text(TextFormat(tr("%d:%02d   炮 %d", "%d:%02d   Lv %d"), seconds / 60, seconds % 60, g.ammoLevel),
                 101, 19, 22, pearl_);
        } else {
            DrawRectangle(0, 0, 800, 600, Fade(BLACK, 0.32f));
            Rectangle box = g.state == MENU ? Rectangle{146, 125, 508, 378} : Rectangle{146, 78, 508, 444};
            if (panel_) {
                auto t = panel_->texture;
                DrawTexturePro(t, {0, 0, float(t.width), float(t.height)}, box, {}, 0, WHITE);
            } else
                DrawRectangleRounded(box, 0.05f, 8, {9, 47, 63, 255});
            if (g.state != MENU) {
                const char *title =
                    g.state == SETTINGS ? tr("游戏设置", "Settings") : tr("收网结算", "Catch report");
                text(title, 400, 133, 46, gold_);
                DrawLine(305, 193, 495, 193, Fade(gold_, 0.6f));
            }
            if (g.state == MENU) {
                text(tr("90 秒捕鱼", "90 seconds at sea"), 400, 167, 23, pearl_);
                text(tr("左键点射   长按蓄力   U 升档   J 降档", "Click to fire   Hold to charge   U / J for power"), 400,
                     455, 17, pearl_);
            } else if (g.state == SETTINGS) {
                text(TextFormat(tr("音量 %d%%", "Volume %d%%"), volume), 400, 228, 22, pearl_);
            } else {
                text(TextFormat(tr("捕鱼 %d 条    剩余能量 %d", "Fish caught: %d    Energy left: %d"), g.catches,
                                g.energy),
                     400, 207, 21, pearl_);
                text(TextFormat(tr("本局积分 +%d", "Points earned: +%d"), g.catches), 400, 239, 26, gold_);
                text(TextFormat(tr("可用积分 %d", "Available points: %d"), progress.points()), 400, 275, 21,
                     pearl_);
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
