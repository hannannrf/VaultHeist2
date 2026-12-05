#include "Cutscene.h"
#include <cmath>
#include "Game.h"
#include "Theme.h"
#include "Art.h"

using namespace std;

Shot Cutscene::make(int scene, const char* caption, const char* speaker, const char* line, float zoomFrom, float panX) {
    Shot s;
    s.scene = scene;
    s.caption = caption;
    s.speaker = speaker;
    s.line = line;
    s.zoomFrom = zoomFrom;
    s.panX = panX;
    return s;
}

Shot Cutscene::script(int story, int index) {
    if (story == 0) {
        if (index == 0) return make(SCENE_CITY, "Harbor City. 2 a.m. Rain like it owes somebody money.", "", "", 1.15f, -40);
        if (index == 1) return make(SCENE_CREW, "", "THE PLANNER", "Ten jobs. Five nights. First we learn every street in this town.", 1.12f, 30);
        return make(SCENE_MAP, "Every district is a dot. Every street is a line. The city is a graph.", "", "", 1.2f, 0);
    }
    if (story == 1) {
        if (index == 0) return make(SCENE_VAULT, "Night one. The vault is open. Now comes the hard part.", "", "", 1.18f, 20);
        if (index == 1) return make(SCENE_CAR, "", "THE DRIVER", "Give me the cheapest way out. Every block we drive, the heat goes up.", 1.1f, -50);
        return make(SCENE_COPS, "Across town, a police radio crackles to life.", "", "", 1.15f, 40);
    }
    if (story == 2) {
        if (index == 0) return make(SCENE_MAP, "To vanish, the crew needs tunnels. Digging costs money.", "", "", 1.2f, -30);
        if (index == 1) return make(SCENE_CREW, "", "THE PLANNER", "Connect every hideout. No loops, no waste. The cheapest tree wins.", 1.12f, 20);
        return make(SCENE_CITY, "Below the streets, the shovels start.", "", "", 1.1f, 50);
    }
    if (story == 3) {
        if (index == 0) return make(SCENE_CREW, "A plan is only as good as its order.", "", "", 1.15f, -30);
        if (index == 1) return make(SCENE_CREW, "", "THE PLANNER", "Some jobs wait for others. And some of this crew won't share a van.", 1.2f, 40);
        return make(SCENE_CAR, "Two vans. Eight egos. One night.", "", "", 1.1f, -40);
    }
    if (story == 4) {
        if (index == 0) return make(SCENE_COPS, "The police have the map now. They're hunting for the weak spots.", "", "", 1.15f, -30);
        if (index == 1) return make(SCENE_CREW, "", "THE PLANNER", "So are we. Find what splits the city, then push every bag to the airfield.", 1.12f, 30);
        return make(SCENE_CAR, "Final night. Everything on the line.", "", "", 1.15f, 50);
    }
    if (index == 0) return make(SCENE_CAR, "The airfield. Engines warm. Sirens far behind.", "", "", 1.12f, -40);
    if (index == 1) return make(SCENE_CREW, "", "THE PLANNER", "Ten jobs. Ten graphs. Not one wasted street.", 1.15f, 20);
    return make(SCENE_CITY, "THE END. ...for now.", "", "", 1.2f, 0);
}

Cutscene::Cutscene(Game& owner, int storyIndex, int nextLevel) : Screen(owner) {
    story = storyIndex;
    next = nextLevel;
    shot = 0;
    shotTime = 0;
    typed = 0;
    fadeOut = 0;
    leaving = false;
    lastTyped = 0;
    skip = Button(1110, 664, 150, 44, "SKIP >>", Button::DARK, 0);
    int mapLevel = story * 2;
    if (story == ENDING || mapLevel >= game.levels().count()) {
        mapLevel = 0;
    }
    const Graph& graph = game.levels().level(mapLevel).graph;
    mapScene.reset(graph);
    mapScene.showCost = false;
    mapAnim.reset(graph);
    game.audio().setMusicDuck(false);
}

Shot Cutscene::current() const {
    return script(story, shot);
}

int Cutscene::lineLength() const {
    Shot s = current();
    return (int)string(s.line).size() + (int)string(s.caption).size();
}

void Cutscene::jumpTo(int shotIndex, float time) {
    shot = shotIndex;
    shotTime = time;
    typed = 1000;
    fadeOut = 0;
}

void Cutscene::finish() {
    if (leaving) {
        return;
    }
    leaving = true;
    if (next >= 0) {
        game.showBriefing(next);
    } else {
        game.showCampaign();
    }
}

void Cutscene::advance() {
    // First press completes the typing; the next one moves on.
    if (typed < lineLength()) {
        typed = (float)lineLength();
        return;
    }
    if (fadeOut <= 0) {
        fadeOut = 0.35f;
    }
}

void Cutscene::handle(const sf::Event& event, sf::Vector2f mouse) {
    const sf::Event::KeyPressed* key = event.getIf<sf::Event::KeyPressed>();
    if (key != nullptr) {
        if (key->code == sf::Keyboard::Key::Escape) {
            finish();
        } else {
            advance();
        }
        return;
    }
    const sf::Event::MouseButtonPressed* press = event.getIf<sf::Event::MouseButtonPressed>();
    if (press == nullptr || press->button != sf::Mouse::Button::Left) {
        return;
    }
    if (skip.contains(mouse)) {
        skip.press = 1;
        game.audio().play(AudioManager::CLICK);
        finish();
    } else {
        advance();
    }
}

void Cutscene::update(float dt, sf::Vector2f mouse) {
    skip.update(mouse, dt);
    mapAnim.update(dt, mapScene, game.effects());
    if (leaving) {
        return;
    }
    shotTime += dt;
    if (shotTime > 0.4f) {
        typed += dt * 38;
        int shown = (int)typed;
        if (shown < lineLength() && shown / 3 != lastTyped / 3) {
            game.audio().play(AudioManager::TYPE, 0.9f + (shown % 5) * 0.05f);
        }
        lastTyped = shown;
    }
    if (shot == 0 && shotTime - dt <= 0 && (current().scene == SCENE_COPS || story == 1)) {
        game.audio().play(AudioManager::RADIO);
    }
    if (current().scene == SCENE_COPS && shotTime > 0.6f && shotTime - dt <= 0.6f) {
        game.audio().play(AudioManager::SIREN);
    }
    // Panels move on by themselves a few seconds after the text is complete.
    if (typed >= lineLength() && fadeOut <= 0 && shotTime > 2.2f + lineLength() / 38.0f) {
        fadeOut = 0.35f;
    }
    if (fadeOut > 0) {
        fadeOut -= dt;
        if (fadeOut <= 0) {
            fadeOut = 0;
            shot++;
            shotTime = 0;
            typed = 0;
            lastTyped = 0;
            if (shot >= SHOTS) {
                shot = SHOTS - 1;
                finish();
            } else {
                game.audio().play(AudioManager::WIPE);
            }
        }
    }
}

void Cutscene::drawScene(sf::RenderTarget& target, int scene) {
    const ResourceManager& res = game.res();
    float t = game.time();
    float w = (float)Theme::WIDTH;
    float h = (float)Theme::HEIGHT;
    if (scene == SCENE_CITY) {
        game.backdrop().draw(target, res, 0, false);
        // Street lamp and a lone figure under it.
        Ui::rect(target, sf::FloatRect({ 900, 300 }, { 10, 420 }), Theme::ink(), Theme::ink(), 0);
        Ui::rect(target, sf::FloatRect({ 870, 292 }, { 70, 14 }), Theme::ink(), Theme::ink(), 0);
        sf::ConvexShape cone(3);
        cone.setPoint(0, { 905, 306 });
        cone.setPoint(1, { 770, 720 });
        cone.setPoint(2, { 1040, 720 });
        cone.setFillColor(Theme::withAlpha(Theme::window(), 45));
        target.draw(cone);
        Art::figure(target, Art::PLANNER, { 960, 700 }, 300, Theme::window(), false, t);
    } else if (scene == SCENE_CREW) {
        Ui::rect(target, sf::FloatRect({ 0, 0 }, { w, h }), sf::Color(26, 22, 24), Theme::ink(), 0);
        // Window blinds: stripes of streetlight on the back wall.
        for (int i = 0; i < 9; i++) {
            Ui::rect(target, sf::FloatRect({ 760, 80 + i * 34.0f }, { 380, 14 }), Theme::withAlpha(Theme::window(), 40),
                     Theme::ink(), 0);
        }
        sf::ConvexShape cone(3);
        cone.setPoint(0, { 640, 60 });
        cone.setPoint(1, { 320, 600 });
        cone.setPoint(2, { 960, 600 });
        cone.setFillColor(Theme::withAlpha(Theme::window(), 55));
        target.draw(cone);
        Ui::rect(target, sf::FloatRect({ 600, 40 }, { 80, 26 }), Theme::ink(), Theme::window(), 2);
        Art::figure(target, Art::PLANNER, { 640, 640 }, 380, Theme::window(), true, t);
        Art::figure(target, Art::DRIVER, { 330, 700 }, 330, Theme::siren(), true, t);
        Art::figure(target, Art::DRIVER, { 960, 700 }, 340, Theme::police(), false, t);
        Ui::rect(target, sf::FloatRect({ 220, 600 }, { 840, 120 }), sf::Color(40, 30, 26), Theme::ink(), 4);
    } else if (scene == SCENE_MAP) {
        Ui::rect(target, sf::FloatRect({ 0, 0 }, { w, h }), sf::Color(48, 36, 30), Theme::ink(), 0);
        Ui::halftone(target, res, sf::FloatRect({ 0, 0 }, { w, h }), sf::Color(0, 0, 0, 70));
        sf::FloatRect paper({ 160, 80 }, { 960, 560 });
        Ui::panel(target, res, paper, Theme::paper(), Theme::ink(), 5, 20);
        mapView.setArea(sf::FloatRect({ paper.position.x + 20, paper.position.y + 20 }, { paper.size.x - 40, paper.size.y - 40 }));
        const Graph& graph = game.levels().level(0).graph;
        int mapLevel = story * 2;
        if (story != ENDING && mapLevel < game.levels().count()) {
            mapView.draw(target, res, game.levels().level(mapLevel).graph, mapScene, mapAnim, t);
        } else {
            mapView.draw(target, res, graph, mapScene, mapAnim, t);
        }
        Ui::stamp(target, res.display(), "CLASSIFIED", { 1000, 140 }, 12, 34, Theme::siren());
    } else if (scene == SCENE_VAULT) {
        Ui::rect(target, sf::FloatRect({ 0, 0 }, { w, h }), sf::Color(30, 32, 40), Theme::ink(), 0);
        sf::Vector2f centre(560, 360);
        Ui::circle(target, centre, 300, sf::Color(70, 74, 88), Theme::ink(), 8);
        Ui::circle(target, centre, 250, sf::Color(54, 58, 70), Theme::ink(), 6);
        // Gold glinting through the open door.
        Ui::rect(target, sf::FloatRect({ 820, 220 }, { 380, 300 }), Theme::ink(), Theme::ink(), 0);
        for (int i = 0; i < 6; i++) {
            float x = 860 + (i % 3) * 100.0f;
            float y = 420 - (i / 3) * 50.0f;
            Ui::rect(target, sf::FloatRect({ x, y }, { 90, 40 }), Theme::yellow(), Theme::ink(), 3);
        }
        float spin = t * 0.4f;
        for (int i = 0; i < 6; i++) {
            float a = spin + i * 1.0472f;
            Ui::line(target, centre, centre + sf::Vector2f(cos(a) * 150, sin(a) * 150), 16, Theme::ink());
            Ui::circle(target, centre + sf::Vector2f(cos(a) * 150, sin(a) * 150), 18, Theme::paperDark(), Theme::ink(), 4);
        }
        Ui::circle(target, centre, 46, Theme::paperDark(), Theme::ink(), 5);
    } else if (scene == SCENE_CAR) {
        Ui::rect(target, sf::FloatRect({ 0, 0 }, { w, h }), Theme::night(), Theme::ink(), 0);
        game.backdrop().draw(target, res, -0.6f, false);
        Ui::rect(target, sf::FloatRect({ 0, 520 }, { w, 200 }), Theme::road(), Theme::ink(), 0);
        // Road markings rushing past.
        float slide = fmod(t * 900, 240.0f);
        for (int i = -1; i < 7; i++) {
            Ui::rect(target, sf::FloatRect({ i * 240.0f - slide, 610 }, { 120, 10 }), Theme::paper(), Theme::ink(), 0);
        }
        // Headlight beam and the getaway car.
        sf::ConvexShape beam(3);
        beam.setPoint(0, { 900, 520 });
        beam.setPoint(1, { 1280, 440 });
        beam.setPoint(2, { 1280, 640 });
        beam.setFillColor(Theme::withAlpha(Theme::window(), 70));
        target.draw(beam);
        float bounce = sin(t * 30) * 2;
        Ui::rect(target, sf::FloatRect({ 420, 460 + bounce }, { 490, 90 }), Theme::yellow(), Theme::ink(), 5);
        Ui::rect(target, sf::FloatRect({ 520, 390 + bounce }, { 260, 80 }), Theme::yellow(), Theme::ink(), 5);
        Ui::rect(target, sf::FloatRect({ 540, 404 + bounce }, { 100, 56 }), Theme::sky(), Theme::ink(), 3);
        Ui::rect(target, sf::FloatRect({ 656, 404 + bounce }, { 106, 56 }), Theme::sky(), Theme::ink(), 3);
        Ui::circle(target, { 520, 560 }, 44, Theme::ink(), Theme::muted(), 5);
        Ui::circle(target, { 810, 560 }, 44, Theme::ink(), Theme::muted(), 5);
        for (int i = 0; i < 5; i++) {
            float y = 410 + i * 34.0f;
            Ui::line(target, { 120 + i * 20.0f, y }, { 360 + i * 10.0f, y }, 4, Theme::withAlpha(Theme::paper(), 140));
        }
    } else {
        game.backdrop().draw(target, res, 0.5f, true);
        Ui::rect(target, sf::FloatRect({ 0, 560 }, { w, 160 }), Theme::road(), Theme::ink(), 0);
        Art::policeCar(target, { 820, 560 }, 520, t);
        Art::figure(target, Art::COP, { 330, 700 }, 360, Theme::police(), true, t);
    }
    Ui::halftone(target, res, sf::FloatRect({ 0, 0 }, { w, h }), sf::Color(0, 0, 0, 40));
}

void Cutscene::draw(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    Shot s = current();
    sf::View original = target.getView();

    // Slow camera push: zoom from zoomFrom to 1 with a sideways drift (eased).
    float progress = shotTime / 5.0f;
    if (progress > 1) {
        progress = 1;
    }
    float eased = 1 - (1 - progress) * (1 - progress);
    sf::View camera = original;
    if (game.effects()) {
        float zoom = s.zoomFrom + (1 - s.zoomFrom) * eased;
        camera.zoom(1 / zoom);
        camera.move({ s.panX * (eased - 0.5f), 0 });
    }
    target.setView(camera);
    drawScene(target, s.scene);
    target.setView(original);

    float w = (float)Theme::WIDTH;
    // Cinema bars and the comic panel border.
    Ui::rect(target, sf::FloatRect({ 0, 0 }, { w, 46 }), Theme::ink(), Theme::ink(), 0);
    Ui::rect(target, sf::FloatRect({ 0, 650 }, { w, 70 }), Theme::ink(), Theme::ink(), 0);
    Ui::rect(target, sf::FloatRect({ 14, 52 }, { w - 28, 592 }), sf::Color::Transparent, Theme::paper(), 5);

    int shown = (int)typed;
    string caption = s.caption;
    string line = s.line;
    if (!caption.empty()) {
        int count = shown;
        if (count > (int)caption.size()) {
            count = (int)caption.size();
        }
        string part = caption.substr(0, count);
        if (!part.empty()) {
            string wrapped = Ui::wrap(res.display(), part, 26, 760);
            sf::Text measure(res.display(), Ui::wrap(res.display(), caption, 26, 760), 26);
            sf::FloatRect bounds = measure.getLocalBounds();
            sf::FloatRect box({ 40, 72 }, { bounds.size.x + 40, bounds.size.y + 34 });
            Ui::rect(target, sf::FloatRect({ box.position.x + 6, box.position.y + 7 }, box.size), Theme::ink(), Theme::ink(), 0);
            Ui::rect(target, box, Theme::yellow(), Theme::ink(), 4);
            Ui::text(target, res.display(), wrapped, 26, box.position.x + 20, box.position.y + 10, Theme::ink(), Ui::LEFT);
        }
    }
    if (!line.empty()) {
        int count = shown - (int)caption.size();
        if (count > (int)line.size()) {
            count = (int)line.size();
        }
        if (count > 0) {
            string full = Ui::wrap(res.hand(), line, 26, 640);
            sf::Text measure(res.hand(), full, 26);
            sf::FloatRect bounds = measure.getLocalBounds();
            sf::FloatRect box({ 560, 80 }, { bounds.size.x + 50, bounds.size.y + 50 });
            // The tail points at whoever talks: the planner, or the car window.
            sf::Vector2f tail(640, 330);
            if (s.scene == SCENE_CAR) {
                tail = sf::Vector2f(660, 400);
            }
            Ui::bubble(target, box, tail);
            Ui::text(target, res.hand(), Ui::wrap(res.hand(), line.substr(0, count), 26, 640), 26, box.position.x + 24,
                     box.position.y + 16, Theme::ink(), Ui::LEFT);
            Ui::caption(target, res, s.speaker, 18, box.position.x + 10, box.position.y - 20, -3);
        }
    }

    // Page counter and hint.
    Ui::text(target, res.display(), to_string(shot + 1) + " / " + to_string(SHOTS), 20, 40, 670, Theme::muted(), Ui::LEFT);
    Ui::text(target, res.body(), "Click or Space = next     Esc = skip", 16, 640, 674, Theme::muted(), Ui::CENTER);
    skip.draw(target, res);

    // Fade in at the start of each shot and out before the next one.
    float black = 0;
    if (shotTime < 0.4f) {
        black = 1 - shotTime / 0.4f;
    }
    if (fadeOut > 0) {
        black = 1 - fadeOut / 0.35f;
    }
    if (black > 0) {
        Ui::rect(target, sf::FloatRect({ 0, 0 }, { w, (float)Theme::HEIGHT }), Theme::withAlpha(Theme::ink(), (int)(255 * black)),
                 sf::Color::Transparent, 0);
    }
}

