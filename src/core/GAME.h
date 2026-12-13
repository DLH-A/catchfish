#pragma once
class ResourceManager;
class AudioPlayer;
class EventBus;

enum GameState { MENU, GAME_PLAY, SETTINGS, RESULTS, FISH_GUIDE, TURRET_UNLOCK };

struct Game {
    static constexpr int initialEnergy = 100;

    ResourceManager *resourceManager = nullptr;
    AudioPlayer *audioPlayer = nullptr;
    EventBus *eventBus = nullptr;
    GameState state = MENU;
    int energy = initialEnergy;
    int catches = 0;
    int ammoLevel = 1;
};
