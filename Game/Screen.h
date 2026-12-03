#pragma once
#include <SFML/Graphics.hpp>

class Game;

// Screen: one game state (menu, campaign map, briefing, level, result).
// The mouse position is already converted to the 1280 x 720 virtual screen.
class Screen {
public:
    Screen(Game& owner) : game(owner) {}
    virtual ~Screen() {}

    virtual void handle(const sf::Event& event, sf::Vector2f mouse) = 0;
    virtual void update(float dt, sf::Vector2f mouse) = 0;
    virtual void draw(sf::RenderTarget& target) = 0;

protected:
    Game& game;
};
