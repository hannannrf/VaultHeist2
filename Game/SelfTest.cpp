// Self test: plays every mission with correct answers (no window), saves screenshots of each
// screen as PNG files and writes a short report. Run with: EscapeNetwork --selftest
#include <fstream>
#include "Game.h"
#include "Theme.h"
#include "MainMenu.h"
#include "CampaignMap.h"
#include "MissionBriefing.h"
#include "Gameplay.h"
#include "ResultScreen.h"
#include "Cutscene.h"

using namespace std;

class Shooter {
public:
    Shooter(sf::RenderTexture& texture, const string& folderPath, Game& owner) : canvas(texture), game(owner) {
        folder = folderPath;
        failures = 0;
    }

    // Lets a screen animate for 'seconds', then saves it.
    void shoot(Screen& screen, const string& name, float seconds) {
        float t = 0;
        while (t < seconds) {
            game.backdrop().update(1.0f / 30);
            screen.update(1.0f / 30, { 640, 700 });
            t += 1.0f / 30;
        }
        canvas.clear(sf::Color::Black);
        screen.draw(canvas);
        canvas.display();
        sf::Image image = canvas.getTexture().copyToImage();
        if (!image.saveToFile(folder + "/" + name + ".png")) {
            failures++;
        }
    }

    int failures;

private:
    sf::RenderTexture& canvas;
    Game& game;
    string folder;
};

int Game::selfTest(const string& folder) {
    string error;
    if (!loadContent(error)) {
        sf::err() << error << "\n";
        return 1;
    }
    // Keep the player's real save file untouched.
    savePath = folder + "/selftest_save.txt";
    saved.reset(levelManager.count());
    states.setWipeEnabled(false);

    sf::RenderTexture canvas;
    if (!canvas.resize({ (unsigned int)Theme::WIDTH, (unsigned int)Theme::HEIGHT })) {
        sf::err() << "Could not create the off-screen canvas.\n";
        return 1;
    }
    ofstream report(folder + "/report.txt");
    if (!report) {
        sf::err() << "Could not write to " << folder << " (does the folder exist?)\n";
        return 1;
    }
    Shooter shooter(canvas, folder, *this);
    // Build every generated sound and the music loop (nothing is played).
    sound.load();
    report << "Audio: " << AudioManager::COUNT << " sounds and 1 music loop generated, " << sound.sampleCount()
           << " samples at 22050 Hz\n";

    MainMenu menu(*this);
    shooter.shoot(menu, "01_menu", 1.2f);
    menu.openInstructions();
    shooter.shoot(menu, "02_instructions", 0.1f);
    MainMenu options(*this);
    options.openSettings();
    shooter.shoot(options, "02_settings", 0.1f);

    // One panel from each cutscene (act intros and the ending).
    for (int story = 0; story <= Cutscene::ENDING; story++) {
        Cutscene scene(*this, story, -1);
        scene.jumpTo(story % Cutscene::SHOTS, 1.6f);
        shooter.shoot(scene, "C" + to_string(story + 1) + "_cutscene", 0.1f);
    }

    int failed = 0;
    for (int i = 0; i < levelManager.count(); i++) {
        string id = levelManager.level(i).id;
        if (i == 0 || i == 2) {
            MissionBriefing briefing(*this, i);
            briefing.skipReveal();
            shooter.shoot(briefing, "L" + id + "_a_briefing", 0.3f);
        }
        // First count the actions of a perfect run, then replay and photograph the middle.
        int total = 0;
        {
            Gameplay counter(*this, i);
            while (counter.autoAction() && total < 2000) {
                total++;
            }
        }
        Gameplay play(*this, i);
        int actions = 0;
        while (actions < total * 2 / 5 && play.autoAction()) {
            actions++;
        }
        shooter.shoot(play, "L" + id + "_b_playing", 0.5f);
        while (play.autoAction() && actions < 2000) {
            actions++;
        }
        Outcome result = play.outcome();
        ResultScreen screen(*this, result);
        screen.finishAnimation();
        shooter.shoot(screen, "L" + id + "_c_result", 0.1f);
        report << "Level " << id << ": complete=" << play.complete() << " success=" << result.success
               << " stars=" << result.stars << " heat=" << result.heat << "/" << result.capacity
               << " actions=" << (actions + 1) << "\n  yours: " << result.yours << "\n  reference: " << result.reference
               << "\n  validator: " << result.check << "\n";
        if (!result.success || result.stars != 3) {
            failed++;
        }
    }

    // A busted run: keep answering wrong on 2.1 until the heat runs out.
    Gameplay bust(*this, 2);
    int tries = 0;
    while (!bust.complete() && tries < 100) {
        bust.makeMistakeForTest();
        tries++;
    }
    shooter.shoot(bust, "X_busted_level", 0.3f);
    Outcome lost = bust.outcome();
    ResultScreen lostScreen(*this, lost);
    lostScreen.finishAnimation();
    shooter.shoot(lostScreen, "X_busted_result", 0.1f);
    report << "Busted run: success=" << lost.success << " stars=" << lost.stars << " heat=" << lost.heat << "/" << lost.capacity
           << " after " << tries << " mistakes\n";
    if (lost.success || lost.stars != 0) {
        failed++;
    }

    CampaignMap map(*this);
    shooter.shoot(map, "03_campaign", 0.3f);

    report << "Missions not perfect or wrong: " << failed << ", screenshots failed: " << shooter.failures << "\n";
    sf::err() << "Self test done: " << failed << " problems, " << shooter.failures << " screenshot failures. See "
              << folder << "/report.txt\n";
    if (failed > 0 || shooter.failures > 0) {
        return 1;
    }
    return 0;
}
