#pragma once
#include "EventBus.h"

struct FishCaughtEvent final : BaseEvent {
    Vector2 position;
    int reward;
    float width;
    FishCaughtEvent(Vector2 at, int points, float fishWidth)
        : position(at), reward(points), width(fishWidth) {}
    EventType GetType() const override { return EVENT_FISH_CAUGHT; }
};
