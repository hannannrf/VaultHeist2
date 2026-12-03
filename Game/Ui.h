#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "ResourceManager.h"

// Button: a chunky comic button with an ink outline and a solid "lip" under it.
// Hover lifts it 2 px; pressing pushes it down onto the lip.
class Button {
public:
    static const int PRIMARY = 0;   // yellow, one per screen
    static const int NORMAL = 1;    // paper
    static const int DARK = 2;      // dark with a white outline
    static const int DANGER = 3;    // red

    sf::FloatRect box;
    std::string label;
    int style;
    bool enabled;
    bool hover;
    float press;      // 0..1, set on click and fades out
    int id;           // what the screen does when it is clicked

    Button();
    Button(float x, float y, float width, float height, const std::string& text, int buttonStyle, int buttonId);

    bool contains(sf::Vector2f point) const;
    void update(sf::Vector2f mouse, float dt);
    void draw(sf::RenderTarget& target, const ResourceManager& res) const;
};

// Ui: drawing helpers for the noir comic look. All positions are in the 1280 x 720 virtual screen.
class Ui {
public:
    static const int LEFT = 0;
    static const int CENTER = 1;
    static const int RIGHT = 2;

    // Plain text. Returns the width it used.
    static float text(sf::RenderTarget& target, const sf::Font& font, const std::string& line, unsigned int size,
                      float x, float y, sf::Color colour, int align);
    // Comic title text: ink outline plus a hard drop "extrusion" under it.
    static void comicText(sf::RenderTarget& target, const sf::Font& font, const std::string& line, unsigned int size,
                          float x, float y, sf::Color colour, int align, float outline, float drop);
    static float measure(const sf::Font& font, const std::string& line, unsigned int size);
    // Breaks text into lines that fit maxWidth (splits on spaces only).
    static std::string wrap(const sf::Font& font, const std::string& line, unsigned int size, float maxWidth);

    // Comic panel: fill, thick border, offset ink shadow and optional halftone dots.
    static void panel(sf::RenderTarget& target, const ResourceManager& res, sf::FloatRect box, sf::Color fill,
                      sf::Color border, float borderWidth, int dotAlpha);
    static void halftone(sf::RenderTarget& target, const ResourceManager& res, sf::FloatRect box, sf::Color colour);
    // Yellow caption box with ink border (the classic comic narrator box).
    static void caption(sf::RenderTarget& target, const ResourceManager& res, const std::string& line, unsigned int size,
                        float x, float y, float angle);
    // Paper speech bubble with a tail pointing at (tailX, tailY).
    static void bubble(sf::RenderTarget& target, sf::FloatRect box, sf::Vector2f tail);
    // Star burst ("POW") polygon.
    static void burst(sf::RenderTarget& target, sf::Vector2f centre, float radius, int points, sf::Color fill, float angle);
    static void stamp(sf::RenderTarget& target, const sf::Font& font, const std::string& word, sf::Vector2f centre,
                      float angle, unsigned int size, sf::Color colour);
    static void star(sf::RenderTarget& target, sf::Vector2f centre, float radius, bool filled, float angle);
    static void heatBar(sf::RenderTarget& target, const ResourceManager& res, sf::FloatRect box, int heat, int capacity, float flash);
    static void rect(sf::RenderTarget& target, sf::FloatRect box, sf::Color fill, sf::Color outline, float thickness);
    static void line(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, float width, sf::Color colour);
    static void dashedLine(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, float width, float dash, float gap,
                           float offset, sf::Color colour);
    static void circle(sf::RenderTarget& target, sf::Vector2f centre, float radius, sf::Color fill, sf::Color outline, float thickness);
};
