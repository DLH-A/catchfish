#pragma once
#include "BackgroundComponent.h"
#include "BulletComponent.h"
#include "CaptureFeedback.h"
#include "MenuView.h"
#include "TurretComponent.h"
#include "World.h"

class FishingSession {
    Game &game_;
    TurretProgress progress_;
    MenuView menus_;
    BackgroundComponent background_;
    std::unique_ptr<World> round_;
    BulletComponent *bullets_ = nullptr;
    TurretComponent *turret_ = nullptr;
    CaptureFeedback *feedback_ = nullptr;
    GameState previous_ = MENU;
    float elapsed_ = 0;
    int volume_ = 70;
    bool music_ = true;
    bool quit_ = false;
    static constexpr float duration = 90;

    void start() {
        round_ = std::make_unique<World>(game_);
        game_.energy = Game::initialEnergy;
        game_.ammoLevel = 1;
        game_.catches = 0;
        elapsed_ = 0;
        auto &school = round_->add<FishSpawnerComponent>();
        turret_ = &round_->add<TurretComponent>(progress_.unlockedLevel());
        bullets_ = &round_->add<BulletComponent>(school);
        feedback_ = &round_->add<CaptureFeedback>();
        game_.state = GAME_PLAY;
    }
    void saveProgress() const {
        if (!progress_.save())
            TraceLog(LOG_WARNING, "CATCHFISH: Could not save turret progress");
    }

    void finish() {
        if (!round_)
            return;
        if (game_.catches > 0) {
            progress_.award(game_.catches);
            saveProgress();
        }
        game_.state = RESULTS;
        bullets_ = nullptr;
        turret_ = nullptr;
        feedback_ = nullptr;
        round_.reset();
    }
    void apply(MenuAction action) {
        using A = MenuAction;
        switch (action) {
        case A::Start:
            start();
            break;
        case A::Guide:
            menus_.openGuide(*game_.resourceManager);
            game_.state = FISH_GUIDE;
            break;
        case A::Turrets:
            menus_.openTurrets(*game_.resourceManager, progress_);
            game_.state = TURRET_UNLOCK;
            break;
        case A::Settings:
            if (turret_) turret_->cancelCharge();
            previous_ = game_.state;
            game_.state = SETTINGS;
            break;
        case A::Back:
            game_.state = previous_;
            break;
        case A::End:
            finish();
            break;
        case A::Home:
            game_.state = MENU;
            break;
        case A::Quit:
            quit_ = true;
            break;
        case A::Quieter:
        case A::Louder:
            volume_ = std::clamp(volume_ + (action == A::Louder ? 10 : -10), 0, 100);
            if (IsAudioDeviceReady())
                SetMasterVolume(volume_ / 100.f);
            break;
        case A::Music:
            music_ = !music_;
            if (music_)
                game_.audioPlayer->ResumeMusic();
            else
                game_.audioPlayer->PauseMusic();
            break;
        case A::None:
            break;
        }
    }

  public:
    explicit FishingSession(Game &game, const std::filesystem::path &progressPath = "catchfish-progress.txt")
        : game_(game), progress_(progressPath), menus_(*game.resourceManager) {
        background_.setGame(&game_);
        background_.Init();
        if (IsAudioDeviceReady()) {
            SetMasterVolume(volume_ / 100.f);
            game_.audioPlayer->PlayMusic(
                "assets/sounds/"
                "休闲轻快的背景音乐，节奏较快。钓鱼、蓝天、白云、海岛、度假风_爱给网_aigei_com.mp3",
                true, 0.34f);
        }
    }
    bool quitting() const { return quit_; }
    void update(float dt) {
        auto action = menus_.clicked(game_.state, round_ != nullptr, music_);
        if (IsKeyPressed(KEY_ESCAPE)) {
            if (game_.state == SETTINGS)
                action = MenuAction::Back;
            else if (game_.state == GAME_PLAY)
                action = MenuAction::Settings;
            else if (game_.state == RESULTS || game_.state == FISH_GUIDE || game_.state == TURRET_UNLOCK)
                action = MenuAction::Home;
        }
        if (action != MenuAction::None) {
            apply(action);
            return;
        }
        if (game_.state == FISH_GUIDE)
            menus_.updateGuide(dt);
        if (game_.state == TURRET_UNLOCK && progress_.unlock(menus_.clickedUpgrade(progress_)))
            saveProgress();
        if (game_.state != GAME_PLAY)
            return;
        elapsed_ += dt;
        if (elapsed_ >= duration) {
            finish();
            return;
        }
        round_->update(dt);
        if (game_.energy == 0 && bullets_->empty() && feedback_->empty())
            finish();
    }
    void draw() {
        background_.draw();
        if (round_)
            round_->draw();
        menus_.draw(game_, progress_, round_ != nullptr, volume_, music_, int(std::ceil(duration - elapsed_)));
    }
};
