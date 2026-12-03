#pragma once
#include <SFML/Graphics.hpp>
#include "../Model/DynArray.h"
#include "ResourceManager.h"

// Backdrop: the living noir city behind the menus. A night sky, a moon, sweeping
// searchlights, two parallax skyline layers with lit windows, rain, police lights,
// a vignette and film grain. Everything is drawn in code.
class Backdrop {
public:
    Backdrop();

    void update(float dt);
    // shift: -1..1, moves the skyline layers a little (parallax), for example with the mouse.
    void draw(sf::RenderTarget& target, const ResourceManager& res, float shift, bool sirens) const;
    // Vignette and grain only (also used on top of the level screen).
    void drawOverlay(sf::RenderTarget& target, const ResourceManager& res) const;

private:
    struct Building {
        float x;
        float width;
        float height;
        bool far;
    };
    struct Light {
        float x;
        float y;
        float phase;
        bool far;
    };
    struct Drop {
        float x;
        float y;
        float speed;
    };

    DynArray<Building> buildings;
    DynArray<Light> lights;
    DynArray<Drop> rain;
    float time;
    float grainShift;

    void drawSkyline(sf::RenderTarget& target, bool far, float offset) const;
};
