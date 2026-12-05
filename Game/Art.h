#pragma once
#include <SFML/Graphics.hpp>

// Art: noir silhouettes drawn with shapes, so no picture file is needed.
// Each figure is ink black with a coloured rim light on one side.
class Art {
public:
    static const int PLANNER = 0;   // fedora and trench coat
    static const int DRIVER = 1;    // flat cap
    static const int COP = 2;       // police cap and badge
    static const int THIEF = 3;     // knit cap and a loot bag

    // feet: the point between the feet. height: total height in pixels.
    static void figure(sf::RenderTarget& target, int who, sf::Vector2f feet, float height, sf::Color rim, bool faceRight,
                       float time);
    // A solid edge of the given colour and width around the figure; draw it before figure().
    static void outline(sf::RenderTarget& target, int who, sf::Vector2f feet, float height, bool faceRight, sf::Color colour,
                        float width);
    // Simple police car seen from the side, with a flashing light bar.
    static void policeCar(sf::RenderTarget& target, sf::Vector2f at, float width, float time);

private:
    static void body(sf::RenderTarget& target, int who, sf::Vector2f base, float h, float side, sf::Color colour);
};
