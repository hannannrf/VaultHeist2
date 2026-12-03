#include "ResultScreen.h"
#include <cmath>
#include "Theme.h"
#include "Art.h"
#include "Cutscene.h"

using namespace std;

ResultScreen::ResultScreen(Game& owner, const Outcome& result) : Screen(owner) {
    outcome = result;
    age = 0;
    landed = 0;
    effects.setEnabled(game.effects());
    game.recordStars(outcome.level, outcome.stars);

    bool hasNext = outcome.level + 1 < game.levels().count();
    bool finale = outcome.success && !hasNext;
    if (finale) {
        buttons.push(Button(1010, 648, 230, 54, "THE ENDING >", Button::PRIMARY, ENDING));
        buttons.push(Button(790, 650, 200, 50, "RETRY", Button::NORMAL, RETRY));
    } else if (outcome.success && hasNext) {
        buttons.push(Button(1010, 648, 230, 54, "NEXT MISSION >", Button::PRIMARY, NEXT));
        buttons.push(Button(790, 650, 200, 50, "RETRY", Button::NORMAL, RETRY));
    } else {
        buttons.push(Button(1010, 648, 230, 54, "RETRY", Button::PRIMARY, RETRY));
    }
    buttons.push(Button(40, 650, 200, 50, "< CASE FILES", Button::DARK, FILES));
    if (outcome.success) {
        game.audio().play(AudioManager::WIN);
    } else {
        game.audio().play(AudioManager::BUST);
        game.audio().play(AudioManager::SIREN);
        effects.shake(10, 0.35f);
        effects.flash(Theme::siren(), 0.4f);
    }
}

float ResultScreen::starTime(int index) const {
    return 0.55f + index * 0.35f;
}

void ResultScreen::finishAnimation() {
    while (age < 3) {
        update(0.05f, { 0, 0 });
    }
}

void ResultScreen::click(int id) {
    if (id == NEXT) {
        game.playMission(outcome.level + 1);
    } else if (id == ENDING) {
        game.showCutscene(Cutscene::ENDING, -1);
    } else if (id == RETRY) {
        game.showLevel(outcome.level);
    } else {
        game.showCampaign();
    }
}

void ResultScreen::handle(const sf::Event& event, sf::Vector2f mouse) {
    const sf::Event::KeyPressed* key = event.getIf<sf::Event::KeyPressed>();
    if (key != nullptr) {
        if (key->code == sf::Keyboard::Key::Escape) {
            game.showCampaign();
        } else if (key->code == sf::Keyboard::Key::Enter) {
            click(buttons[0].id);
        }
        return;
    }
    const sf::Event::MouseButtonPressed* press = event.getIf<sf::Event::MouseButtonPressed>();
    if (press == nullptr || press->button != sf::Mouse::Button::Left) {
        return;
    }
    for (int i = 0; i < buttons.size(); i++) {
        if (buttons[i].contains(mouse)) {
            buttons[i].press = 1;
            game.audio().play(AudioManager::CLICK);
            click(buttons[i].id);
            return;
        }
    }
}

void ResultScreen::update(float dt, sf::Vector2f mouse) {
    age += dt;
    // Each star lands with a thud: a shake and a spray of sparks.
    while (landed < outcome.stars && age >= starTime(landed) + 0.18f) {
        sf::Vector2f at(560 + landed * 80.0f, 196);
        effects.sparks(at, Theme::yellow(), 16);
        effects.shake(5, 0.12f);
        game.audio().play(AudioManager::STAR, 1 + landed * 0.12f);
        landed++;
    }
    effects.update(dt);
    for (int i = 0; i < buttons.size(); i++) {
        buttons[i].update(mouse, dt);
    }
}

void ResultScreen::draw(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    sf::View shaken = target.getView();
    sf::View original = shaken;
    shaken.move(effects.offset());
    target.setView(shaken);

    game.backdrop().draw(target, res, 0, !outcome.success);
    Ui::rect(target, sf::FloatRect({ 0, 0 }, { (float)Theme::WIDTH, (float)Theme::HEIGHT }), Theme::withAlpha(Theme::ink(), 140),
             sf::Color::Transparent, 0);

    const Level& data = game.levels().level(outcome.level);
    Ui::text(target, res.display(), "MISSION " + data.id + "  " + data.title, 24, 40, 24, Theme::text(), Ui::LEFT);

    // Headline stamp slams in.
    float slam = 1;
    if (age < 0.3f) {
        slam = 2.2f - age / 0.3f * 1.2f;
    }
    sf::Color headColour = Theme::accepted();
    if (!outcome.success) {
        headColour = Theme::siren();
    }
    sf::Text head(res.display(), outcome.headline, 76);
    sf::FloatRect bounds = head.getLocalBounds();
    head.setOrigin({ bounds.position.x + bounds.size.x / 2, bounds.position.y + bounds.size.y / 2 });
    head.setPosition({ 640, 110 });
    head.setScale({ slam, slam });
    head.setRotation(sf::degrees(-4));
    head.setFillColor(headColour);
    head.setOutlineColor(Theme::ink());
    head.setOutlineThickness(6);
    target.draw(head);

    // Stars.
    for (int i = 0; i < 3; i++) {
        sf::Vector2f at(560 + i * 80.0f, 196);
        bool filled = i < outcome.stars && age >= starTime(i);
        float size = 30;
        if (filled && age < starTime(i) + 0.18f) {
            size = 30 * (2.2f - (age - starTime(i)) / 0.18f * 1.2f);
        }
        Ui::star(target, at, size, filled, 0);
    }

    // Left: the getaway crew or the arrest.
    sf::FloatRect scenePanel({ 40, 250 }, { 300, 380 });
    Ui::panel(target, res, scenePanel, Theme::night(), Theme::paperDark(), 4, 0);
    if (outcome.success) {
        Art::figure(target, Art::PLANNER, { 140, 610 }, 230, Theme::window(), true, game.time());
        Art::figure(target, Art::DRIVER, { 250, 610 }, 200, Theme::window(), false, game.time());
    } else {
        Art::figure(target, Art::COP, { 110, 610 }, 220, Theme::police(), true, game.time());
        Art::policeCar(target, { 250, 600 }, 150, game.time());
    }

    // Stats with count-up numbers.
    float count = (age - 0.3f) / 0.6f;
    if (count < 0) count = 0;
    if (count > 1) count = 1;
    sf::FloatRect stats({ 360, 250 }, { 880, 70 });
    Ui::panel(target, res, stats, Theme::panel(), Theme::ink(), 4, 0);
    Ui::text(target, res.display(), "HEAT", 20, 380, 272, Theme::muted(), Ui::LEFT);
    Ui::heatBar(target, res, sf::FloatRect({ 440, 270 }, { 260, 28 }), (int)(outcome.heat * count), outcome.capacity, 0);
    Ui::text(target, res.display(), "MISTAKES " + to_string((int)(outcome.mistakes * count + 0.5f)), 22, 820, 272,
             Theme::text(), Ui::LEFT);
    if (outcome.assisted) {
        Ui::text(target, res.display(), "RUN USED: MAX 1 STAR", 20, 1220, 274, Theme::yellow(), Ui::RIGHT);
    }

    // Answer comparison.
    sf::FloatRect answers({ 360, 336 }, { 880, 294 });
    Ui::panel(target, res, answers, Theme::paper(), Theme::ink(), 5, 25);
    float y = 348;
    const char* titles[] = { "YOUR RESULT", "REFERENCE ANSWER", "WHY", "VALIDATOR" };
    string bodies[] = { outcome.yours, outcome.reference, outcome.explain, outcome.check };
    for (int i = 0; i < 4; i++) {
        Ui::text(target, res.display(), titles[i], 17, 380, y, Theme::siren(), Ui::LEFT);
        string wrapped = Ui::wrap(res.body(), bodies[i], 17, 680);
        Ui::text(target, res.body(), wrapped, 17, 540, y, Theme::ink(), Ui::LEFT);
        int lines = 1;
        for (int c = 0; c < (int)wrapped.size(); c++) {
            if (wrapped[c] == '\n') {
                lines++;
            }
        }
        y += lines * 22 + 14;
    }

    effects.drawWorld(target, res);
    target.setView(original);
    for (int i = 0; i < buttons.size(); i++) {
        buttons[i].draw(target, res);
    }
    effects.drawFlash(target);
}
