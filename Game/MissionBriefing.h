#pragma once
#include "Screen.h"
#include "Ui.h"
#include "Renderer.h"

// Mission briefing: a comic page whose three panels slide in one after another.
// Panel 1: the planner gives the mission. Panel 2: a preview of the city map.
// Panel 3: the idea behind the mission and how to play it. Any click skips the reveal.
class MissionBriefing : public Screen {
public:
    MissionBriefing(Game& owner, int levelIndex);

    void handle(const sf::Event& event, sf::Vector2f mouse) override;
    void update(float dt, sf::Vector2f mouse) override;
    void draw(sf::RenderTarget& target) override;

    void skipReveal();

private:
    int level;
    float age;
    Button start;
    Button back;
    Renderer preview;
    Scene scene;
    AnimationController anim;

    float reveal(int panel) const;   // 0 hidden .. 1 in place
};
