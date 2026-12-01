#pragma once
#include "Component.h"
#include <memory>
#include <utility>
#include <vector>

class World {
    Game &game_;
    std::vector<std::unique_ptr<Component>> components_;

  public:
    explicit World(Game &game) : game_(game) {}
    ~World() {
        for (auto it = components_.rbegin(); it != components_.rend(); ++it)
            (*it)->destroy();
    }

    template <class T, class... Args> T &add(Args &&...args) {
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        component->setGame(&game_);
        component->Init();
        T &instance = *component;
        components_.push_back(std::move(component));
        return instance;
    }
    void update(float dt) {
        for (auto &c : components_)
            if (c->isActive)
                c->update(dt);
    }
    void draw() {
        for (auto &c : components_)
            if (c->isActive)
                c->draw();
    }
};
