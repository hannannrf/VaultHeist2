#include "StateManager.h"
#include "Theme.h"

StateManager::StateManager() {
    active = nullptr;
    waiting = nullptr;
    wipe = 0;
    closing = false;
    wipeEnabled = true;
}

StateManager::~StateManager() {
    delete active;
    delete waiting;
}

void StateManager::setWipeEnabled(bool enabled) {
    wipeEnabled = enabled;
}

bool StateManager::busy() const {
    return waiting != nullptr || wipe > 0;
}

Screen* StateManager::current() const {
    return active;
}

void StateManager::change(Screen* screen) {
    delete waiting;
    waiting = screen;
    if (active == nullptr || !wipeEnabled) {
        swap();
        wipe = 0;
        return;
    }
    closing = true;
}

void StateManager::swap() {
    delete active;
    active = waiting;
    waiting = nullptr;
}

void StateManager::handle(const sf::Event& event, sf::Vector2f mouse) {
    if (active != nullptr && !busy()) {
        active->handle(event, mouse);
    }
}

void StateManager::update(float dt, sf::Vector2f mouse) {
    const float speed = 1.0f / 0.32f;
    if (closing) {
        wipe += dt * speed;
        if (wipe >= 1) {
            wipe = 1;
            closing = false;
            swap();
        }
    } else if (wipe > 0) {
        wipe -= dt * speed;
        if (wipe < 0) {
            wipe = 0;
        }
    }
    if (active != nullptr) {
        active->update(dt, mouse);
    }
}

void StateManager::draw(sf::RenderTarget& target) {
    if (active != nullptr) {
        active->draw(target);
    }
    if (wipe <= 0) {
        return;
    }
    // Ease in and out so the panel slams across and slows at the end.
    float t = wipe * wipe * (3 - 2 * wipe);
    float slant = 220;
    float w = (float)Theme::WIDTH + slant;
    float h = (float)Theme::HEIGHT;
    // Closing: the panel enters from the left. Opening: it leaves to the right.
    float left = -slant;
    float right = -slant + w * t;
    if (!closing) {
        left = (float)Theme::WIDTH + slant - w * t;
        right = (float)Theme::WIDTH + slant;
    }
    sf::ConvexShape edge(4);
    edge.setPoint(0, { left, 0 });
    edge.setPoint(1, { right + slant + 18, 0 });
    edge.setPoint(2, { right + 18, h });
    edge.setPoint(3, { left - slant, h });
    edge.setFillColor(Theme::yellow());
    target.draw(edge);
    sf::ConvexShape cover(4);
    cover.setPoint(0, { left, 0 });
    cover.setPoint(1, { right + slant, 0 });
    cover.setPoint(2, { right, h });
    cover.setPoint(3, { left - slant, h });
    cover.setFillColor(Theme::ink());
    target.draw(cover);
}
