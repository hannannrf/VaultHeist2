#pragma once
#include "Screen.h"
#include "Ui.h"
#include "Effects.h"
#include "Game.h"

// Result view: success or failure, stars landing one by one, heat and mistakes,
// the player's answer next to the reference answer, why it is right, and the Validator's verdict.
class ResultScreen : public Screen {
public:
    ResultScreen(Game& owner, const Outcome& result);

    void handle(const sf::Event& event, sf::Vector2f mouse) override;
    void update(float dt, sf::Vector2f mouse) override;
    void draw(sf::RenderTarget& target) override;

    void finishAnimation();   // used by the self test

private:
    static const int NEXT = 0;
    static const int RETRY = 1;
    static const int FILES = 2;
    static const int ENDING = 3;

    Outcome outcome;
    DynArray<Button> buttons;
    Effects effects;
    float age;
    int landed;   // stars that have already landed

    float starTime(int index) const;
    void click(int id);
};
