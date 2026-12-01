#pragma once
class ResourceManager;
class AudioPlayer;
class EventBus;

enum GameState { MENU, GAME_PLAY, SETTINGS, RESULTS };

struct Game {
    ResourceManager *resourceManager = nullptr;
    AudioPlayer *audioPlayer = nullptr;
    EventBus *eventBus = nullptr;
    GameState state = MENU;
    int score = 1000;
    int catches = 0;
    int ammoLevel = 1;
    bool tide = false;
};
