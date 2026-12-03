#pragma once
#include <string>
#include "Screen.h"
#include "Ui.h"
#include "Renderer.h"

// One comic panel of a cutscene.
struct Shot {
    int scene;              // Cutscene::SCENE_*
    const char* caption;    // narrator box, "" for none
    const char* speaker;    // "" for none
    const char* line;       // speech bubble text, "" for none
    float zoomFrom;         // camera zoom at the start (1 = whole panel)
    float panX;             // camera drift over the shot, in pixels
};

// Cutscene: full-screen comic panels with a slow camera push (zoom and pan), fades
// through black between panels, a typewriter speech bubble and a SKIP button.
// One cutscene opens each act, and one plays after the last mission.
class Cutscene : public Screen {
public:
    static const int SCENE_CITY = 0;
    static const int SCENE_CREW = 1;
    static const int SCENE_MAP = 2;
    static const int SCENE_VAULT = 3;
    static const int SCENE_CAR = 4;
    static const int SCENE_COPS = 5;

    static const int ENDING = 5;   // story index after the five acts
    static const int SHOTS = 3;

    // story: act 0..4 or ENDING. nextLevel: mission to brief afterwards, -1 = campaign map.
    Cutscene(Game& owner, int story, int nextLevel);

    void handle(const sf::Event& event, sf::Vector2f mouse) override;
    void update(float dt, sf::Vector2f mouse) override;
    void draw(sf::RenderTarget& target) override;

    void jumpTo(int shotIndex, float time);   // self test

private:
    int story;
    int next;
    int shot;
    float shotTime;
    float typed;
    float fadeOut;     // > 0 while fading to the next shot
    bool leaving;
    int lastTyped;
    Button skip;
    Renderer mapView;
    Scene mapScene;
    AnimationController mapAnim;

    Shot current() const;
    static Shot script(int story, int index);
    static Shot make(int scene, const char* caption, const char* speaker, const char* line, float zoomFrom, float panX);
    int lineLength() const;
    void advance();
    void finish();
    void drawScene(sf::RenderTarget& target, int scene);
};
