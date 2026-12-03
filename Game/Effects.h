#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "../Model/DynArray.h"
#include "../Model/Rng.h"
#include "ResourceManager.h"

// Effects: screen shake, colour flash, floating words and particle bursts.
// When effects are switched off (reduced motion), shake, flash and particles are skipped,
// but floating words still appear because they carry information.
class Effects {
public:
    Effects();

    void setEnabled(bool on);
    void shake(float strength, float seconds);
    void flash(sf::Color colour, float seconds);
    void floatText(const std::string& word, sf::Vector2f at, sf::Color colour, unsigned int size);
    void sparks(sf::Vector2f at, sf::Color colour, int count);

    void update(float dt);
    sf::Vector2f offset() const;   // add to the camera while shaking
    void drawWorld(sf::RenderTarget& target, const ResourceManager& res) const;   // particles and words
    void drawFlash(sf::RenderTarget& target) const;                                // full-screen tint

private:
    struct Floater {
        std::string word;
        sf::Vector2f at;
        sf::Color colour;
        unsigned int size;
        float age;
    };
    struct Spark {
        sf::Vector2f at;
        sf::Vector2f speed;
        sf::Color colour;
        float age;
        float life;
        float spin;
    };

    bool enabled;
    float shakeLeft;
    float shakeTime;
    float shakeStrength;
    float flashLeft;
    float flashTime;
    sf::Color flashColour;
    sf::Vector2f shakeOffset;
    DynArray<Floater> floaters;
    DynArray<Spark> particles;
    Rng rng;
};
