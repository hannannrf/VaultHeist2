#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "../Model/DynArray.h"
#include "../Model/LevelManager.h"
#include "ResourceManager.h"
#include "StateManager.h"
#include "Backdrop.h"
#include "Progress.h"
#include "AudioManager.h"

// What the level screen hands to the result screen.
struct Outcome {
    int level;
    bool success;
    bool busted;            // heat went over capacity
    int stars;
    int heat;
    int capacity;
    int mistakes;
    bool assisted;
    std::string headline;   // "CLEAN ESCAPE", "BUSTED", ...
    std::string yours;      // what the player produced
    std::string reference;  // the reference answer computed by GraphAlgorithms
    std::string explain;    // why the reference answer is right
    std::string check;      // what the Validator said
};

// Game owns the window, the shared resources and the screen stack, and runs the main loop.
// Screens reach the shared parts through it; there are no global variables.
class Game {
public:
    Game();

    // Opens the window and runs until it closes. Returns the process exit code.
    int run();
    // Renders every screen and level into PNG files without a window (see SelfTest).
    int selfTest(const std::string& folder);
    // Plays the whole campaign by itself and saves video frames and a sound track (see Demo.cpp).
    int demo(const std::string& folder);

    // Shared parts.
    const ResourceManager& res() const { return resources; }
    const LevelManager& levels() const { return levelManager; }
    Progress& progress() { return saved; }
    Backdrop& backdrop() { return city; }
    AudioManager& audio() { return sound; }
    void saveSettings();
    bool effects() const { return effectsOn; }
    void setEffects(bool on) { effectsOn = on; }
    float time() const { return clockTime; }

    // Screen changes (each one goes through the wipe transition).
    void showMenu();
    void showCampaign();
    void showBriefing(int level);
    // Opens a mission; the first mission of an act plays the act's cutscene first (once per session).
    void playMission(int level);
    void showCutscene(int story, int nextLevel);
    void showLevel(int level);
    void showResult(const Outcome& outcome);
    void quit();

    void recordStars(int level, int stars);

private:
    sf::RenderWindow window;
    ResourceManager resources;
    LevelManager levelManager;
    Progress saved;
    StateManager states;
    Backdrop city;
    AudioManager sound;
    int actsSeen;     // bit i set = act i cutscene already shown this session
    sf::View view;
    bool effectsOn;
    bool running;
    float clockTime;
    std::string savePath;
    std::string settingsPath;

    bool loadContent(std::string& error);
    DynArray<std::string> levelIds() const;
    void fitView(unsigned int width, unsigned int height);
};
