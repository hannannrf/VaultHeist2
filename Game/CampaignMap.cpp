#include "CampaignMap.h"
#include <cmath>
#include "Game.h"
#include "Theme.h"

using namespace std;

CampaignMap::CampaignMap(Game& owner) : Screen(owner) {
    back = Button(40, 650, 170, 48, "< MENU", Button::DARK, 0);
    hover = -1;
    age = 0;
    game.audio().setMusicDuck(false);
}

sf::FloatRect CampaignMap::cardBox(int level) const {
    // Two files per act, five act columns; the second file sits lower and to the right.
    int act = level / 2;
    float x = 44 + act * 244.0f;
    float y = 170;
    if (level % 2 == 1) {
        x += 14;
        y = 400;
    }
    return sf::FloatRect({ x, y }, { 214, 196 });
}

void CampaignMap::handle(const sf::Event& event, sf::Vector2f mouse) {
    const sf::Event::KeyPressed* key = event.getIf<sf::Event::KeyPressed>();
    if (key != nullptr && key->code == sf::Keyboard::Key::Escape) {
        game.showMenu();
        return;
    }
    const sf::Event::MouseButtonPressed* press = event.getIf<sf::Event::MouseButtonPressed>();
    if (press == nullptr || press->button != sf::Mouse::Button::Left) {
        return;
    }
    if (back.contains(mouse)) {
        back.press = 1;
        game.audio().play(AudioManager::CLICK);
        game.showMenu();
        return;
    }
    for (int i = 0; i < game.levels().count(); i++) {
        if (cardBox(i).contains(mouse) && game.progress().unlocked(i)) {
            game.audio().play(AudioManager::CLICK);
            game.playMission(i);
            return;
        }
    }
}

void CampaignMap::update(float dt, sf::Vector2f mouse) {
    age += dt;
    back.update(mouse, dt);
    hover = -1;
    for (int i = 0; i < game.levels().count(); i++) {
        if (cardBox(i).contains(mouse)) {
            hover = i;
        }
    }
}

void CampaignMap::draw(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    game.backdrop().draw(target, res, 0, false);
    // Pin board: dark cork panel over the city.
    sf::FloatRect board({ 20, 20 }, { 1240, 690 });
    Ui::rect(target, board, sf::Color(40, 32, 28, 235), Theme::ink(), 0);
    Ui::halftone(target, res, board, sf::Color(0, 0, 0, 60));
    Ui::rect(target, board, sf::Color::Transparent, Theme::ink(), 6);

    Ui::comicText(target, res.display(), "THE ESCAPE NETWORK", 52, 44, 32, Theme::yellow(), Ui::LEFT, 4, 5);
    Ui::text(target, res.body(), "Clear a mission to open the next one. Click an open case file.", 19, 48, 100,
             Theme::text(), Ui::LEFT);
    Ui::text(target, res.display(), "STARS " + to_string(game.progress().totalStars()) + " / " +
             to_string(game.levels().count() * 3), 30, 1232, 40, Theme::yellow(), Ui::RIGHT);

    int count = game.levels().count();
    // Red string from file to file, drawn first so the cards sit on top of it.
    for (int i = 0; i + 1 < count; i++) {
        sf::FloatRect a = cardBox(i);
        sf::FloatRect b = cardBox(i + 1);
        sf::Vector2f from(a.position.x + a.size.x / 2, a.position.y + 8);
        sf::Vector2f to(b.position.x + b.size.x / 2, b.position.y + 8);
        Ui::line(target, from, to, 3, sf::Color(196, 30, 36));
    }
    // Act headings.
    for (int act = 0; act < LevelManager::ACTS && act * 2 < count; act++) {
        string name = game.levels().level(act * 2).act;
        int colon = (int)name.find(':');
        string number = name;
        string title = "";
        if (colon > 0) {
            number = name.substr(0, colon);
            title = name.substr(colon + 2);
        }
        float x = 44 + act * 244.0f;
        Ui::text(target, res.display(), number, 22, x, 128, Theme::yellow(), Ui::LEFT);
        Ui::text(target, res.body(), title, 15, x + 74, 133, Theme::text(), Ui::LEFT);
    }

    for (int i = 0; i < count; i++) {
        const Level& level = game.levels().level(i);
        sf::FloatRect box = cardBox(i);
        bool open = game.progress().unlocked(i);
        int stars = game.progress().stars(i);
        if (i == hover && open) {
            box.position.y -= 4;
        }
        // Each file is tilted a little, like it was pinned by hand.
        float tilt = (float)((i * 37) % 7 - 3);
        sf::Transform turn;
        turn.rotate(sf::degrees(tilt * 0.6f), box.position + box.size / 2.0f);

        sf::RectangleShape shadow(box.size);
        shadow.setPosition(box.position + sf::Vector2f(6, 8));
        shadow.setFillColor(Theme::withAlpha(Theme::ink(), 180));
        target.draw(shadow, turn);
        sf::RectangleShape paper(box.size);
        paper.setPosition(box.position);
        if (open) {
            paper.setFillColor(Theme::paper());
        } else {
            paper.setFillColor(sf::Color(120, 116, 108));
        }
        paper.setOutlineColor(Theme::ink());
        paper.setOutlineThickness(-4);
        if (i == hover && open) {
            paper.setOutlineColor(Theme::yellow());
        }
        target.draw(paper, turn);

        sf::RenderStates states(turn);
        sf::Text idText(res.display(), level.id, 40);
        idText.setFillColor(Theme::ink());
        idText.setPosition({ box.position.x + 14, box.position.y + 10 });
        target.draw(idText, states);
        string wrapped = Ui::wrap(res.body(), level.title, 19, box.size.x - 28);
        sf::Text titleText(res.body(), wrapped, 19);
        titleText.setFillColor(Theme::ink());
        titleText.setPosition({ box.position.x + 14, box.position.y + 62 });
        target.draw(titleText, states);

        string status = "OPEN";
        sf::Color statusColour = Theme::police();
        if (!open) {
            status = "LOCKED";
            statusColour = Theme::ink();
        } else if (stars > 0) {
            status = "CLEARED";
            statusColour = sf::Color(30, 130, 60);
        }
        sf::Text statusText(res.display(), status, 18);
        statusText.setFillColor(statusColour);
        statusText.setPosition({ box.position.x + 14, box.position.y + 124 });
        target.draw(statusText, states);
        // Pin.
        Ui::circle(target, { box.position.x + box.size.x / 2, box.position.y + 8 }, 8, Theme::siren(), Theme::ink(), 2);

        for (int s = 0; s < 3; s++) {
            sf::Vector2f at(box.position.x + 30 + s * 34.0f, box.position.y + 170);
            Ui::star(target, turn.transformPoint(at), 13, s < stars, 0);
        }
        if (!open) {
            Ui::stamp(target, res.display(), "LOCKED", turn.transformPoint(box.position + box.size / 2.0f), -18, 28,
                      Theme::ink());
        }
    }
    back.draw(target, res);
}
