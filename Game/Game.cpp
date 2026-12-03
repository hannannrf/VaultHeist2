#include "Game.h"
#include <optional>
#include "Theme.h"
#include "MainMenu.h"
#include "CampaignMap.h"
#include "MissionBriefing.h"
#include "Gameplay.h"
#include "ResultScreen.h"
#include "Cutscene.h"

using namespace std;

Game::Game() {
    effectsOn = true;
    running = true;
    clockTime = 0;
    savePath = "escape_save.txt";
    settingsPath = "escape_settings.txt";
    actsSeen = 0;
    view.setSize({ (float)Theme::WIDTH, (float)Theme::HEIGHT });
    view.setCenter({ Theme::WIDTH / 2.0f, Theme::HEIGHT / 2.0f });
}

bool Game::loadContent(string& error) {
    if (!resources.load(error)) {
        return false;
    }
    // The game may be started from the project folder, bin/ or bin/Release.
    const char* folders[] = { "levels", "../levels", "../../levels" };
    string firstError;
    bool loaded = false;
    for (int i = 0; i < 3 && !loaded; i++) {
        LevelManager attempt;
        string reason;
        if (attempt.loadFolder(folders[i], reason)) {
            levelManager = attempt;
            loaded = true;
        } else if (firstError.empty()) {
            firstError = reason;
        }
    }
    if (!loaded) {
        error = "Could not load the missions: " + firstError;
        return false;
    }
    saved.reset(levelManager.count());
    saved.load(savePath, levelIds());
    return true;
}

DynArray<string> Game::levelIds() const {
    DynArray<string> ids;
    for (int i = 0; i < levelManager.count(); i++) {
        ids.push(levelManager.level(i).id);
    }
    return ids;
}

void Game::fitView(unsigned int width, unsigned int height) {
    if (width == 0 || height == 0) {
        return;
    }
    // Letterbox: keep the 16:9 virtual screen and fill the rest with black bars.
    float windowRatio = (float)width / (float)height;
    float viewRatio = (float)Theme::WIDTH / (float)Theme::HEIGHT;
    float sizeX = 1;
    float sizeY = 1;
    if (windowRatio > viewRatio) {
        sizeX = viewRatio / windowRatio;
    } else {
        sizeY = windowRatio / viewRatio;
    }
    view.setViewport(sf::FloatRect({ (1 - sizeX) / 2, (1 - sizeY) / 2 }, { sizeX, sizeY }));
}

int Game::run() {
    string error;
    if (!loadContent(error)) {
        // No window yet, so the console is the only place to say what went wrong.
        sf::err() << error << "\n";
        return 1;
    }
    window.create(sf::VideoMode({ (unsigned int)Theme::WIDTH, (unsigned int)Theme::HEIGHT }),
                  "Vault Heist: The Escape Network", sf::Style::Default);
    window.setFramerateLimit(60);
    window.setMinimumSize(sf::Vector2u(640, 360));
    fitView(window.getSize().x, window.getSize().y);
    sound.load();
    sound.loadSettings(settingsPath);
    sound.startMusic();

    showMenu();
    sf::Clock clock;
    while (running && window.isOpen()) {
        sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window), view);
        while (true) {
            optional<sf::Event> event = window.pollEvent();
            if (!event) {
                break;
            }
            if (event->is<sf::Event::Closed>()) {
                running = false;
            }
            const sf::Event::Resized* resized = event->getIf<sf::Event::Resized>();
            if (resized != nullptr) {
                fitView(resized->size.x, resized->size.y);
            }
            states.handle(*event, mouse);
        }
        // Clamp dt so a dragged window or a breakpoint does not make everything jump.
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) {
            dt = 0.05f;
        }
        clockTime += dt;
        city.update(dt);
        states.update(dt, mouse);

        window.clear(sf::Color::Black);
        window.setView(view);
        states.draw(window);
        window.display();
    }
    window.close();
    return 0;
}

void Game::showMenu() {
    sound.play(AudioManager::WIPE);
    states.change(new MainMenu(*this));
}

void Game::showCampaign() {
    sound.play(AudioManager::WIPE);
    states.change(new CampaignMap(*this));
}

void Game::showBriefing(int level) {
    sound.play(AudioManager::WIPE);
    states.change(new MissionBriefing(*this, level));
}

void Game::playMission(int level) {
    int act = level / 2;
    if (level % 2 == 0 && (actsSeen & (1 << act)) == 0) {
        actsSeen |= 1 << act;
        showCutscene(act, level);
        return;
    }
    showBriefing(level);
}

void Game::showCutscene(int story, int nextLevel) {
    sound.play(AudioManager::WIPE);
    states.change(new Cutscene(*this, story, nextLevel));
}

void Game::saveSettings() {
    sound.saveSettings(settingsPath);
}

void Game::showLevel(int level) {
    sound.play(AudioManager::WIPE);
    states.change(new Gameplay(*this, level));
}

void Game::showResult(const Outcome& outcome) {
    sound.play(AudioManager::WIPE);
    states.change(new ResultScreen(*this, outcome));
}

void Game::quit() {
    running = false;
}

void Game::recordStars(int level, int stars) {
    saved.record(level, stars);
    saved.save(savePath, levelIds());
}
