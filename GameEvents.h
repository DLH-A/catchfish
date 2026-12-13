#pragma once
#include "EventBus.h"

struct FishCaughtEvent final : BaseEvent {
    Vector2 position;
    int reward;
    FishCaughtEvent(Vector2 at, int points) : position(at), reward(points) {}
    EventType GetType() const override { return EVENT_FISH_CAUGHT; }
};

struct NetOpenedEvent final : BaseEvent {
    Vector2 position;
    float diameter;
    NetOpenedEvent(Vector2 at, float size) : position(at), diameter(size) {}
    EventType GetType() const override { return EVENT_NET_OPENED; }
};
