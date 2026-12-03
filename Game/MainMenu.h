#pragma once
#include "Screen.h"
#include "Ui.h"
#include "../Model/DynArray.h"

// Title screen: animated logo over the noir city, Start / How to play / Effects / Exit.
// "How to play" opens an instructions panel with the colour legend.
class MainMenu : public Screen {
public:
    MainMenu(Game& owner);

    void handle(const sf::Event& event, sf::Vector2f mouse) override;
    void update(float dt, sf::Vector2f mouse) override;
    void draw(sf::RenderTarget& target) override;

    void openInstructions();   // used by the self test
    void openSettings();       // used by the self test

private:
    static const int START = 0;
    static const int HELP = 1;
    static const int SETTINGS = 2;
    static const int EXIT = 3;
    static const int CLOSE = 4;
    static const int MUSIC_DOWN = 5;
    static const int MUSIC_UP = 6;
    static const int SOUND_DOWN = 7;
    static const int SOUND_UP = 8;
    static const int EFFECTS = 9;
    static const int MUTE = 10;

    DynArray<Button> buttons;
    Button close;
    DynArray<Button> options;
    bool showHelp;
    bool showSettings;
    float age;
    float shift;

    void click(int id);
    void drawHelp(sf::RenderTarget& target);
    void drawSettings(sf::RenderTarget& target);
};
