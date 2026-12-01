#include "FishingSession.h"

int main() {
    InitWindow(800, 600, "深海渔场");
    SetExitKey(KEY_NULL);
    InitAudioDevice();
    SetTargetFPS(60);
    {
        ResourceManager resources;
        AudioPlayer audio;
        EventBus events;
        resources.Init("assets");
        Game game;
        game.resourceManager = &resources;
        game.audioPlayer = &audio;
        game.eventBus = &events;
        FishingSession session(game);
        while (!WindowShouldClose() && !session.quitting()) {
            session.update(GetFrameTime());
            audio.Update();
            BeginDrawing();
            session.draw();
            EndDrawing();
        }
    }
    if (IsAudioDeviceReady())
        CloseAudioDevice();
    CloseWindow();
}
