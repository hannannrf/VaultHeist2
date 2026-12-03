#pragma once
#include <string>
#include <SFML/Graphics.hpp>

// ResourceManager loads every font and texture once, at start-up, and hands out references.
// Fonts: a file in assets/fonts wins; otherwise a Windows font is used.
// Textures are drawn in code, so no picture file can ever be missing.
class ResourceManager {
public:
    // Returns false (with a reason) only if no usable font exists at all.
    bool load(std::string& error);

    const sf::Font& display() const { return displayFont; }    // comic titles and numbers
    const sf::Font& body() const { return bodyFont; }          // normal text
    const sf::Font& mono() const { return monoFont; }          // scanner and state panel
    const sf::Font& hand() const { return handFont; }          // hand-lettered speech
    const sf::Texture& halftone() const { return halftoneTexture; }
    const sf::Texture& grain() const { return grainTexture; }

private:
    sf::Font displayFont;
    sf::Font bodyFont;
    sf::Font monoFont;
    sf::Font handFont;
    sf::Texture halftoneTexture;
    sf::Texture grainTexture;

    static bool openFirst(sf::Font& font, const char* const* paths, int count);
    bool makeTextures();
};
