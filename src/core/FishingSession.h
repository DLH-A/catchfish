#pragma once
#include "BackgroundComponent.h"
#include "BulletComponent.h"
#include "CaptureFeedback.h"
#include "MenuView.h"
#include "TurretComponent.h"
#include "World.h"

class FishingSession {
    Game &game_;
    MenuView menus_;
    BackgroundComponent background_;
    std::unique_ptr<World> round_;
    BulletComponent *bullets_ = nullptr;
    SoundHandle tideSound_;
    GameState previous_ = MENU;
    float elapsed_ = 0;
    int volume_ = 70;
    bool music_ = true;
    bool quit_ = false;
    static constexpr float duration = 90;
    static constexpr float firstTide = 18;
    static constexpr float tidePeriod = 32;
    static constexpr float tideDuration = 9;

    float tideAge() const { return std::fmod(elapsed_ - firstTide, tidePeriod); }
    void start() {
        round_ = std::make_unique<World>(game_);
        game_.score = 1000;
        game_.ammoLevel = 1;
        game_.catches = 0;
        game_.tide = false;
        elapsed_ = 0;
        auto &school = round_->add<FishSpawnerComponent>();
        round_->add<TurretComponent>();
        bullets_ = &round_->add<BulletComponent>(school);
        round_->add<CaptureFeedback>();
        game_.state = GAME_PLAY;
    }
    void finish() {
        game_.state = RESULTS;
        bullets_ = nullptr;
        round_.reset();
    }
    void apply(MenuAction action) {
        using A = MenuAction;
        switch (action) {
        case A::Start:
            start();
            break;
        case A::Settings:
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
    explicit FishingSession(Game &game) : game_(game), menus_(*game.resourceManager) {
        background_.setGame(&game_);
        background_.Init();
        if (IsAudioDeviceReady()) {
            SetMasterVolume(volume_ / 100.f);
            tideSound_ = game_.resourceManager->GetSound("sounds/特殊事件音效.mp3");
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
            else if (game_.state == RESULTS)
                action = MenuAction::Home;
        }
        if (action != MenuAction::None) {
            apply(action);
            return;
        }
        if (game_.state != GAME_PLAY)
            return;
        elapsed_ += dt;
        if (elapsed_ >= duration) {
            finish();
            return;
        }
        bool tide = elapsed_ >= firstTide && tideAge() < tideDuration;
        if (tide && !game_.tide && tideSound_)
            game_.audioPlayer->PlaySound(tideSound_, 0.7f);
        game_.tide = tide;
        round_->update(dt);
        if (game_.score == 0 && bullets_->empty())
            finish();
    }
    void draw() {
        background_.draw();
        if (round_)
            round_->draw();
        menus_.draw(game_, round_ != nullptr, volume_, music_, int(std::ceil(duration - elapsed_)),
                    int(std::ceil(tideDuration - tideAge())));
    }
};
