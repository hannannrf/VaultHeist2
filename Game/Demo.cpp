// Demo recording: plays the whole campaign by itself at a fixed 30 frames per second and saves
// every frame as a JPG plus the mixed sound track as a WAV, so a video can be made from them:
//   EscapeNetwork --demo DIR
//   ffmpeg -framerate 30 -i DIR/f%05d.jpg -i DIR/audio.wav -c:v libx264 -pix_fmt yuv420p -c:a aac demo.mp4
// It drives the real screens through the same calls the buttons make, so nothing is faked.
#include "Game.h"
#include "Theme.h"
#include "MainMenu.h"
#include "CampaignMap.h"
#include "MissionBriefing.h"
#include "Gameplay.h"
#include "ResultScreen.h"
#include "Cutscene.h"

using namespace std;

int Game::demo(const string& folder) {
    string error;
    if (!loadContent(error)) {
        sf::err() << error << "\n";
        return 1;
    }
    // Start from an empty campaign and keep the player's real save file untouched.
    savePath = folder + "/demo_save.txt";
    saved.reset(levelManager.count());

    sf::RenderTexture canvas;
    if (!canvas.resize({ (unsigned int)Theme::WIDTH, (unsigned int)Theme::HEIGHT })) {
        sf::err() << "Could not create the off-screen canvas.\n";
        return 1;
    }
    sound.load();
    sound.startRecording();
    sound.startMusic();

    const float dt = 1.0f / 30;
    // The mouse stays below the screen, so no button looks hovered.
    const sf::Vector2f mouse = { 640, 900 };
    const float ACTION_GAP = 0.6f;    // seconds between the crew's moves in a mission
    const float BRIEF_TIME = 4.5f;
    const float RESULT_TIME = 5.5f;

    int level = 0;
    int stage = 0;        // 0 menu, 1 campaign, 2 missions, 3 ending, 4 final board, 5 done
    float stageTime = 0;
    float screenTime = 0;
    Screen* lastScreen = nullptr;
    float actionTimer = 0;
    int actions = 0;
    bool mistakeShown = false;
    int frame = 0;

    showMenu();
    while (stage < 5 && frame < 30 * 60 * 12) {
        Screen* screen = states.current();
        if (screen != lastScreen) {
            lastScreen = screen;
            screenTime = 0;
            actionTimer = 0;
            actions = 0;
        }
        bool settled = !states.busy();

        if (stage == 0 && stageTime > 4.5f) {
            showCampaign();
            stage = 1;
            stageTime = 0;
        } else if (stage == 1 && stageTime > 3.5f) {
            playMission(level);
            stage = 2;
            stageTime = 0;
        } else if (stage >= 2 && settled) {
            MissionBriefing* briefing = dynamic_cast<MissionBriefing*>(screen);
            Gameplay* play = dynamic_cast<Gameplay*>(screen);
            ResultScreen* result = dynamic_cast<ResultScreen*>(screen);
            CampaignMap* board = dynamic_cast<CampaignMap*>(screen);
            if (briefing != nullptr && screenTime > BRIEF_TIME) {
                showLevel(level);
            } else if (play != nullptr && !play->complete()) {
                actionTimer += dt;
                if (screenTime > 1.2f && actionTimer >= ACTION_GAP) {
                    actionTimer = 0;
                    actions++;
                    // One wrong answer on the getaway (2.1) shows the heat and the shake.
                    if (level == 2 && actions == 6 && !mistakeShown) {
                        mistakeShown = true;
                        play->makeMistakeForTest();
                    } else {
                        play->autoAction();
                    }
                }
            } else if (result != nullptr && screenTime > RESULT_TIME) {
                if (level + 1 < levelManager.count()) {
                    level++;
                    playMission(level);
                } else {
                    showCutscene(Cutscene::ENDING, -1);
                    stage = 3;
                }
            } else if (board != nullptr && stage == 3) {
                stage = 4;
                stageTime = 0;
            }
        }
        if (stage == 4 && stageTime > 4) {
            stage = 5;
        }

        clockTime += dt;
        stageTime += dt;
        screenTime += dt;
        sound.setRecordTime(frame * dt);
        city.update(dt);
        states.update(dt, mouse);

        canvas.clear(sf::Color::Black);
        states.draw(canvas);
        canvas.display();
        string name = to_string(frame);
        while (name.size() < 5) {
            name = "0" + name;
        }
        if (!canvas.getTexture().copyToImage().saveToFile(folder + "/f" + name + ".jpg")) {
            sf::err() << "Could not write frames to " << folder << " (does the folder exist?)\n";
            return 1;
        }
        frame++;
        if (frame % 300 == 0) {
            sf::err() << "  " << frame / 30 << " s recorded\n";
        }
    }
    float seconds = frame * dt;
    if (!sound.writeRecording(folder + "/audio.wav", seconds)) {
        sf::err() << "Could not write the sound track.\n";
        return 1;
    }
    sf::err() << "Demo done: " << frame << " frames (" << (int)seconds << " s) and audio.wav in " << folder << "\n";
    return 0;
}
