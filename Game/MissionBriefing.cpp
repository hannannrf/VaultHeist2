#include "MissionBriefing.h"
#include <cmath>
#include "Game.h"
#include "Theme.h"
#include "Art.h"

using namespace std;

MissionBriefing::MissionBriefing(Game& owner, int levelIndex) : Screen(owner) {
    level = levelIndex;
    age = 0;
    start = Button(1010, 646, 230, 54, "START MISSION", Button::PRIMARY, 0);
    back = Button(40, 646, 170, 50, "< CASE FILES", Button::DARK, 1);
    const Level& data = game.levels().level(level);
    preview.setArea(sf::FloatRect({ 668, 92 }, { 560, 300 }));
    scene.reset(data.graph);
    scene.source = data.source;
    scene.target = data.target;
    scene.showCost = data.kind != LevelKind::SCOUT && data.kind != LevelKind::TOPO && data.kind != LevelKind::BIPARTITE &&
                     data.kind != LevelKind::WEAK_POINTS;
    anim.reset(data.graph);
}

void MissionBriefing::skipReveal() {
    if (age < 2) {
        age = 2;
    }
}

float MissionBriefing::reveal(int panel) const {
    float t = (age - panel * 0.28f) / 0.35f;
    if (t < 0) return 0;
    if (t > 1) return 1;
    return 1 - (1 - t) * (1 - t) * (1 - t);
}

void MissionBriefing::handle(const sf::Event& event, sf::Vector2f mouse) {
    const sf::Event::KeyPressed* key = event.getIf<sf::Event::KeyPressed>();
    if (key != nullptr) {
        if (key->code == sf::Keyboard::Key::Escape) {
            game.showCampaign();
        } else if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space) {
            if (age < 1.2f) {
                skipReveal();
            } else {
                game.showLevel(level);
            }
        }
        return;
    }
    const sf::Event::MouseButtonPressed* press = event.getIf<sf::Event::MouseButtonPressed>();
    if (press == nullptr || press->button != sf::Mouse::Button::Left) {
        return;
    }
    if (back.contains(mouse)) {
        back.press = 1;
        game.showCampaign();
    } else if (start.contains(mouse)) {
        start.press = 1;
        game.audio().play(AudioManager::CLICK);
        game.showLevel(level);
    } else {
        skipReveal();
    }
}

void MissionBriefing::update(float dt, sf::Vector2f mouse) {
    age += dt;
    start.update(mouse, dt);
    back.update(mouse, dt);
    anim.update(dt, scene, game.effects());
}

void MissionBriefing::draw(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    const Level& data = game.levels().level(level);
    game.backdrop().draw(target, res, 0, false);
    Ui::rect(target, sf::FloatRect({ 0, 0 }, { (float)Theme::WIDTH, (float)Theme::HEIGHT }), Theme::withAlpha(Theme::ink(), 150),
             sf::Color::Transparent, 0);

    // Header strip.
    Ui::comicText(target, res.display(), "MISSION " + data.id, 44, 40, 14, Theme::yellow(), Ui::LEFT, 4, 4);
    Ui::text(target, res.display(), data.act, 22, 1240, 26, Theme::text(), Ui::RIGHT);

    // Panel 1: the planner in the rain, with the mission in a speech bubble.
    float t1 = reveal(0);
    if (t1 > 0) {
        sf::FloatRect box({ 40 - (1 - t1) * 500, 80 }, { 600, 312 });
        Ui::panel(target, res, box, Theme::night(), Theme::ink(), 5, 0);
        // Lamp light cone behind the planner.
        sf::ConvexShape cone(3);
        cone.setPoint(0, box.position + sf::Vector2f(120, 4));
        cone.setPoint(1, box.position + sf::Vector2f(20, 306));
        cone.setPoint(2, box.position + sf::Vector2f(240, 306));
        cone.setFillColor(Theme::withAlpha(Theme::window(), 40));
        target.draw(cone);
        Art::figure(target, Art::PLANNER, box.position + sf::Vector2f(124, 300), 250, Theme::window(), true, game.time());
        sf::FloatRect talk({ box.position.x + 236, box.position.y + 26 }, { 346, 200 });
        Ui::bubble(target, talk, box.position + sf::Vector2f(176, 92));
        string said = Ui::wrap(res.hand(), data.mission, 19, talk.size.x - 30);
        Ui::text(target, res.hand(), said, 19, talk.position.x + 16, talk.position.y + 14, Theme::ink(), Ui::LEFT);
        Ui::caption(target, res, "THE PLANNER", 18, box.position.x + 14, box.position.y + 262, -3);
        Ui::comicText(target, res.display(), data.title, 30, box.position.x + 250, box.position.y + 250, Theme::white(), Ui::LEFT, 3, 3);
    }

    // Panel 2: preview of the city map.
    float t2 = reveal(1);
    if (t2 > 0) {
        sf::FloatRect box({ 660 + (1 - t2) * 640, 80 }, { 580, 324 });
        Ui::panel(target, res, box, Theme::block(), Theme::ink(), 5, 0);
        preview.setArea(sf::FloatRect({ box.position.x + 10, box.position.y + 10 }, { box.size.x - 20, box.size.y - 20 }));
        preview.draw(target, res, data.graph, scene, anim, game.time());
        string shape = to_string(data.graph.vertexCount()) + " districts, " + to_string(data.graph.edgeCount()) + " streets";
        if (data.graph.isDirected()) {
            shape += ", one-way";
        }
        Ui::caption(target, res, shape, 16, box.position.x + 16, box.position.y + box.size.y - 34, 0);
    }

    // Panel 3: the idea and the rules of play.
    float t3 = reveal(2);
    if (t3 > 0) {
        sf::FloatRect box({ 40, 420 + (1 - t3) * 320 }, { 1200, 206 });
        Ui::panel(target, res, box, Theme::paper(), Theme::ink(), 5, 30);
        Ui::text(target, res.display(), "THE IDEA", 22, box.position.x + 24, box.position.y + 14, Theme::siren(), Ui::LEFT);
        Ui::text(target, res.body(), Ui::wrap(res.body(), data.topic, 19, 1140), 19, box.position.x + 24, box.position.y + 44,
                 Theme::ink(), Ui::LEFT);
        Ui::text(target, res.display(), "HOW TO PLAY", 22, box.position.x + 24, box.position.y + 84, Theme::siren(), Ui::LEFT);
        Ui::text(target, res.body(), Ui::wrap(res.body(), data.briefing, 18, 1140), 18, box.position.x + 24, box.position.y + 114,
                 Theme::ink(), Ui::LEFT);
    }

    back.draw(target, res);
    start.draw(target, res);
    if (age < 1.2f) {
        Ui::text(target, res.body(), "Click to skip", 15, 640, 664, Theme::muted(), Ui::CENTER);
    }
}
