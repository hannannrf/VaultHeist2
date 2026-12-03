#include "MainMenu.h"
#include <cmath>
#include "Game.h"
#include "Theme.h"

using namespace std;

MainMenu::MainMenu(Game& owner) : Screen(owner) {
    buttons.push(Button(96, 410, 320, 58, "START THE HEIST", Button::PRIMARY, START));
    buttons.push(Button(96, 484, 320, 50, "HOW TO PLAY", Button::NORMAL, HELP));
    buttons.push(Button(96, 548, 320, 50, "SETTINGS", Button::DARK, SETTINGS));
    buttons.push(Button(96, 612, 320, 50, "EXIT", Button::DANGER, EXIT));
    close = Button(540, 618, 200, 50, "GOT IT", Button::PRIMARY, CLOSE);
    options.push(Button(700, 236, 56, 50, "-", Button::NORMAL, MUSIC_DOWN));
    options.push(Button(1000, 236, 56, 50, "+", Button::NORMAL, MUSIC_UP));
    options.push(Button(700, 306, 56, 50, "-", Button::NORMAL, SOUND_DOWN));
    options.push(Button(1000, 306, 56, 50, "+", Button::NORMAL, SOUND_UP));
    options.push(Button(700, 376, 356, 50, "SOUND: ON", Button::DARK, MUTE));
    options.push(Button(700, 446, 356, 50, "EFFECTS: ON", Button::DARK, EFFECTS));
    showHelp = false;
    showSettings = false;
    game.audio().setMusicDuck(false);
    age = 0;
    shift = 0;
}

void MainMenu::openInstructions() {
    showHelp = true;
}

void MainMenu::openSettings() {
    showSettings = true;
}

void MainMenu::click(int id) {
    AudioManager& audio = game.audio();
    audio.play(AudioManager::CLICK);
    if (id == START) {
        game.showCampaign();
    } else if (id == HELP) {
        showHelp = true;
    } else if (id == SETTINGS) {
        showSettings = true;
    } else if (id == EFFECTS) {
        game.setEffects(!game.effects());
    } else if (id == MUTE) {
        audio.setMuted(!audio.muted());
    } else if (id == MUSIC_DOWN) {
        audio.setMusicVolume(audio.musicVolume() - 10);
    } else if (id == MUSIC_UP) {
        audio.setMusicVolume(audio.musicVolume() + 10);
    } else if (id == SOUND_DOWN) {
        audio.setSoundVolume(audio.soundVolume() - 10);
    } else if (id == SOUND_UP) {
        audio.setSoundVolume(audio.soundVolume() + 10);
    } else if (id == EXIT) {
        game.quit();
    } else if (id == CLOSE) {
        if (showSettings) {
            game.saveSettings();
        }
        showHelp = false;
        showSettings = false;
    }
}

void MainMenu::handle(const sf::Event& event, sf::Vector2f mouse) {
    const sf::Event::KeyPressed* key = event.getIf<sf::Event::KeyPressed>();
    if (key != nullptr) {
        if (key->code == sf::Keyboard::Key::Escape && (showHelp || showSettings)) {
            click(CLOSE);
        } else if (key->code == sf::Keyboard::Key::Enter && !showHelp && !showSettings) {
            game.showCampaign();
        }
        return;
    }
    const sf::Event::MouseButtonPressed* press = event.getIf<sf::Event::MouseButtonPressed>();
    if (press == nullptr || press->button != sf::Mouse::Button::Left) {
        return;
    }
    if (showSettings) {
        for (int i = 0; i < options.size(); i++) {
            if (options[i].contains(mouse)) {
                options[i].press = 1;
                click(options[i].id);
                return;
            }
        }
    }
    if (showHelp || showSettings) {
        if (close.contains(mouse)) {
            close.press = 1;
            click(CLOSE);
        }
        return;
    }
    for (int i = 0; i < buttons.size(); i++) {
        if (buttons[i].enabled && buttons[i].contains(mouse)) {
            buttons[i].press = 1;
            click(buttons[i].id);
            return;
        }
    }
}

void MainMenu::update(float dt, sf::Vector2f mouse) {
    age += dt;
    // Parallax follows the mouse a little, eased so it never snaps.
    float wanted = (mouse.x / Theme::WIDTH - 0.5f) * 2;
    shift += (wanted - shift) * dt * 3;
    if (game.effects()) {
        options[5].label = "EFFECTS: ON";
    } else {
        options[5].label = "EFFECTS: OFF";
    }
    if (game.audio().muted()) {
        options[4].label = "SOUND: OFF";
    } else {
        options[4].label = "SOUND: ON";
    }
    for (int i = 0; i < options.size(); i++) {
        options[i].update(mouse, dt);
    }
    for (int i = 0; i < buttons.size(); i++) {
        buttons[i].update(mouse, dt);
    }
    close.update(mouse, dt);
}

void MainMenu::draw(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    game.backdrop().draw(target, res, shift, true);

    // Logo drops in with an overshoot, then bobs slowly.
    float drop = 1;
    if (age < 0.6f) {
        float t = age / 0.6f;
        float back = 1.70158f;
        float u = t - 1;
        drop = 1 + (back + 1) * u * u * u + back * u * u;
    }
    float bob = 0;
    if (game.effects()) {
        bob = sin(age * 1.6f) * 4;
    }
    float logoY = -160 + 230 * drop + bob;
    Ui::comicText(target, res.display(), "VAULT", 132, 92, logoY - 10, Theme::yellow(), Ui::LEFT, 6, 9);
    Ui::comicText(target, res.display(), "HEIST", 132, 92, logoY + 118, Theme::white(), Ui::LEFT, 6, 9);
    Ui::caption(target, res, "THE ESCAPE NETWORK", 30, 100, logoY + 268, -3);

    // Case file card on the right: progress at a glance.
    sf::FloatRect card({ 830, 410 }, { 360, 230 });
    Ui::panel(target, res, card, Theme::paper(), Theme::ink(), 4, 40);
    Ui::text(target, res.display(), "CASE FILE 25-3D", 26, 852, 424, Theme::ink(), Ui::LEFT);
    Ui::line(target, { 852, 462 }, { 1168, 462 }, 3, Theme::ink());
    int total = game.progress().totalStars();
    int cleared = 0;
    for (int i = 0; i < game.levels().count(); i++) {
        if (game.progress().stars(i) > 0) {
            cleared++;
        }
    }
    Ui::text(target, res.body(), "Missions cleared: " + to_string(cleared) + " / " + to_string(game.levels().count()), 20,
             852, 474, Theme::ink(), Ui::LEFT);
    Ui::text(target, res.body(), "Stars earned: " + to_string(total) + " / " + to_string(game.levels().count() * 3), 20,
             852, 504, Theme::ink(), Ui::LEFT);
    Ui::text(target, res.hand(), "\"Ten jobs. Five nights.", 19, 852, 548, Theme::ink(), Ui::LEFT);
    Ui::text(target, res.hand(), "One way out.\"", 19, 852, 576, Theme::ink(), Ui::LEFT);
    Ui::stamp(target, res.display(), "WANTED", { 1110, 590 }, -14, 26, Theme::siren());

    for (int i = 0; i < buttons.size(); i++) {
        buttons[i].draw(target, res);
    }
    Ui::text(target, res.body(), "Enter = start    Esc = back", 15, 96, 690, Theme::muted(), Ui::LEFT);

    if (showHelp) {
        drawHelp(target);
    }
    if (showSettings) {
        drawSettings(target);
    }
}

void MainMenu::drawHelp(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    Ui::rect(target, sf::FloatRect({ 0, 0 }, { (float)Theme::WIDTH, (float)Theme::HEIGHT }),
             Theme::withAlpha(Theme::ink(), 200), sf::Color::Transparent, 0);
    sf::FloatRect box({ 140, 50 }, { 1000, 640 });
    Ui::panel(target, res, box, Theme::paper(), Theme::ink(), 5, 30);
    Ui::caption(target, res, "HOW TO PLAY", 30, 160, 34, -2);

    const char* lines[] = {
        "Each mission is a city map: districts are vertices, streets are edges.",
        "A graph algorithm runs on the map one step at a time. When it needs a decision,",
        "the crew asks you: click a district, click a street, or press an answer button.",
        "",
        "STEP  shows the next step.   AUTO  plays the steps by itself.",
        "RUN  solves the rest for you, but then the mission earns at most 1 star.",
        "RESTART  starts the mission again.   Esc  pauses.",
        "",
        "A wrong answer adds HEAT. If heat goes over capacity, the crew is BUSTED.",
        "Route missions: capacity = ceil(1.5 x best cost) + 2. Driving a street adds its cost.",
        "Stars: 3 = best answer and no mistakes, 2 = close, 1 = finished.",
    };
    float y = 96;
    for (int i = 0; i < 11; i++) {
        Ui::text(target, res.body(), lines[i], 19, 172, y, Theme::ink(), Ui::LEFT);
        y += 29;
    }

    // Colour legend: each colour also has a word, so colour is never the only cue.
    Ui::text(target, res.display(), "MAP LEGEND", 24, 172, 428, Theme::ink(), Ui::LEFT);
    const int marks[] = { Mark::UNSEEN, Mark::FRONTIER, Mark::CURRENT, Mark::DONE, Mark::ACCEPTED, Mark::REJECTED };
    const char* meaning[] = { "not visited", "waiting (queue, stack, heap)", "looking at now",
                              "visited / settled", "accepted (path, tree, order)", "rejected / conflict" };
    for (int i = 0; i < 6; i++) {
        float x = 172.0f + (i % 3) * 320;
        float rowY = 474.0f + (i / 3) * 60;
        Ui::circle(target, { x + 18, rowY + 16 }, 17, Theme::mark(marks[i]), Theme::ink(), 3);
        string word = Theme::markWord(marks[i]);
        if (word.empty()) {
            word = "-";
        }
        Ui::text(target, res.display(), word, 15, x + 44, rowY, Theme::ink(), Ui::LEFT);
        Ui::text(target, res.body(), meaning[i], 16, x + 44, rowY + 18, Theme::ink(), Ui::LEFT);
    }
    Ui::text(target, res.body(), "Streets: dashed = waiting, thick gold = now, green with a tick = accepted, red with an X = rejected.",
             16, 172, 588, Theme::ink(), Ui::LEFT);
    close.draw(target, res);
}

void MainMenu::drawSettings(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    Ui::rect(target, sf::FloatRect({ 0, 0 }, { (float)Theme::WIDTH, (float)Theme::HEIGHT }),
             Theme::withAlpha(Theme::ink(), 200), sf::Color::Transparent, 0);
    Ui::panel(target, res, sf::FloatRect({ 200, 150 }, { 880, 540 }), Theme::panel(), Theme::ink(), 5, 0);
    Ui::caption(target, res, "SETTINGS", 30, 220, 134, -2);
    const char* names[] = { "MUSIC", "SOUND EFFECTS" };
    int levels[] = { game.audio().musicVolume(), game.audio().soundVolume() };
    for (int row = 0; row < 2; row++) {
        float y = 236 + row * 70.0f;
        Ui::text(target, res.display(), names[row], 24, 250, y + 10, Theme::text(), Ui::LEFT);
        // Ten segments, so the level reads without the number too.
        for (int k = 0; k < 10; k++) {
            sf::Color fill = Theme::panelLight();
            if (k < levels[row] / 10) {
                fill = Theme::yellow();
            }
            Ui::rect(target, sf::FloatRect({ 770 + k * 22.0f, y + 10 }, { 18, 30 }), fill, Theme::ink(), 2);
        }
        Ui::text(target, res.display(), to_string(levels[row]), 20, 1070, y + 12, Theme::muted(), Ui::LEFT);
    }
    Ui::text(target, res.display(), "ALL AUDIO", 24, 250, 386, Theme::text(), Ui::LEFT);
    Ui::text(target, res.display(), "SHAKE, FLASH, PARTICLES", 24, 250, 456, Theme::text(), Ui::LEFT);
    Ui::text(target, res.body(), "Turn effects off for reduced motion. Settings are saved to escape_settings.txt.", 17, 250, 530,
             Theme::muted(), Ui::LEFT);
    for (int i = 0; i < options.size(); i++) {
        options[i].draw(target, res);
    }
    close.draw(target, res);
}
