#include "ResourceManager.h"
#include <cmath>
#include <fstream>
#include "../Model/Rng.h"

using namespace std;

bool ResourceManager::openFirst(sf::Font& font, const char* const* paths, int count) {
    for (int i = 0; i < count; i++) {
        // Check the file first so SFML does not print an error for every missing option.
        std::ifstream probe(paths[i]);
        if (probe.good() && font.openFromFile(paths[i])) {
            return true;
        }
    }
    return false;
}

bool ResourceManager::load(string& error) {
    const char* bodyPaths[] = { "assets/fonts/body.ttf", "C:/Windows/Fonts/seguisb.ttf",
                                "C:/Windows/Fonts/segoeuib.ttf", "C:/Windows/Fonts/arialbd.ttf",
                                "C:/Windows/Fonts/arial.ttf" };
    if (!openFirst(bodyFont, bodyPaths, 5)) {
        error = "No font found. Put a .ttf file at assets/fonts/body.ttf.";
        return false;
    }
    const char* displayPaths[] = { "assets/fonts/display.ttf", "C:/Windows/Fonts/impact.ttf",
                                   "C:/Windows/Fonts/arialbd.ttf" };
    if (!openFirst(displayFont, displayPaths, 3)) {
        displayFont = bodyFont;
    }
    const char* monoPaths[] = { "assets/fonts/mono.ttf", "C:/Windows/Fonts/courbd.ttf",
                                "C:/Windows/Fonts/consolab.ttf", "C:/Windows/Fonts/cour.ttf" };
    if (!openFirst(monoFont, monoPaths, 4)) {
        monoFont = bodyFont;
    }
    const char* handPaths[] = { "assets/fonts/hand.ttf", "C:/Windows/Fonts/segoeprb.ttf",
                                "C:/Windows/Fonts/comicbd.ttf" };
    if (!openFirst(handFont, handPaths, 3)) {
        handFont = bodyFont;
    }
    if (!makeTextures()) {
        error = "Could not create the halftone textures.";
        return false;
    }
    return true;
}

bool ResourceManager::makeTextures() {
    // Halftone: one soft dot per 8 x 8 cell, repeated over comic panels.
    sf::Image dots({ 8, 8 }, sf::Color::Transparent);
    for (unsigned int y = 0; y < 8; y++) {
        for (unsigned int x = 0; x < 8; x++) {
            float dx = (float)x - 3.5f;
            float dy = (float)y - 3.5f;
            float distance = sqrt(dx * dx + dy * dy);
            if (distance < 1.8f) {
                dots.setPixel({ x, y }, sf::Color(255, 255, 255, 255));
            } else if (distance < 2.4f) {
                dots.setPixel({ x, y }, sf::Color(255, 255, 255, 110));
            }
        }
    }
    if (!halftoneTexture.loadFromImage(dots)) {
        return false;
    }
    halftoneTexture.setRepeated(true);

    // Film grain: random speckles, drawn faintly over the whole screen.
    Rng rng(77);
    sf::Image speckle({ 128, 128 }, sf::Color::Transparent);
    for (unsigned int y = 0; y < 128; y++) {
        for (unsigned int x = 0; x < 128; x++) {
            int roll = rng.range(0, 99);
            if (roll < 6) {
                speckle.setPixel({ x, y }, sf::Color(255, 255, 255, (unsigned char)rng.range(20, 70)));
            } else if (roll < 12) {
                speckle.setPixel({ x, y }, sf::Color(0, 0, 0, (unsigned char)rng.range(30, 90)));
            }
        }
    }
    if (!grainTexture.loadFromImage(speckle)) {
        return false;
    }
    grainTexture.setRepeated(true);
    return true;
}
