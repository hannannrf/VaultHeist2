#pragma once
#include <SFML/Graphics.hpp>
#include "Screen.h"

// StateManager owns the current screen and swaps screens behind a comic "wipe":
// an ink panel with a yellow edge slides across, the screen changes while it is
// covered, and the panel slides away. Input is ignored during the wipe.
class StateManager {
public:
    StateManager();
    ~StateManager();

    // Takes ownership of the new screen.
    void change(Screen* screen);
    void setWipeEnabled(bool enabled);
    bool busy() const;
    Screen* current() const;

    void handle(const sf::Event& event, sf::Vector2f mouse);
    void update(float dt, sf::Vector2f mouse);
    void draw(sf::RenderTarget& target);

private:
    Screen* active;
    Screen* waiting;
    float wipe;        // 0 = open, 1 = fully covered
    bool closing;
    bool wipeEnabled;

    void swap();
};
