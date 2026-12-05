#include "Art.h"
#include <cmath>
#include "Theme.h"
#include "Ui.h"

using namespace std;

// The solid silhouette (coat, legs, head, hat) in one colour, with its feet at base.
void Art::body(sf::RenderTarget& target, int who, sf::Vector2f base, float h, float side, sf::Color colour) {
    // Coat: wide at the shoulders, wider at the hem.
    sf::ConvexShape coat(6);
    coat.setPoint(0, base + sf::Vector2f(-h * 0.17f, -h * 0.70f));
    coat.setPoint(1, base + sf::Vector2f(h * 0.17f, -h * 0.70f));
    coat.setPoint(2, base + sf::Vector2f(h * 0.21f, -h * 0.52f));
    coat.setPoint(3, base + sf::Vector2f(h * 0.19f, -h * 0.08f));
    coat.setPoint(4, base + sf::Vector2f(-h * 0.19f, -h * 0.08f));
    coat.setPoint(5, base + sf::Vector2f(-h * 0.21f, -h * 0.52f));
    coat.setFillColor(colour);
    target.draw(coat);
    // Legs.
    Ui::rect(target, sf::FloatRect({ base.x - h * 0.12f, base.y - h * 0.1f }, { h * 0.09f, h * 0.1f }), colour, colour, 0);
    Ui::rect(target, sf::FloatRect({ base.x + h * 0.03f, base.y - h * 0.1f }, { h * 0.09f, h * 0.1f }), colour, colour, 0);
    // Head.
    Ui::circle(target, base + sf::Vector2f(0, -h * 0.80f), h * 0.1f, colour, colour, 0);
    // Hat.
    if (who == PLANNER) {
        Ui::rect(target, sf::FloatRect({ base.x - h * 0.17f, base.y - h * 0.88f }, { h * 0.34f, h * 0.035f }), colour, colour, 0);
        Ui::rect(target, sf::FloatRect({ base.x - h * 0.1f, base.y - h * 0.99f }, { h * 0.2f, h * 0.11f }), colour, colour, 0);
    } else if (who == DRIVER) {
        Ui::rect(target, sf::FloatRect({ base.x - h * 0.11f, base.y - h * 0.92f }, { h * 0.22f, h * 0.06f }), colour, colour, 0);
        Ui::rect(target, sf::FloatRect({ base.x + side * h * 0.02f - h * 0.08f, base.y - h * 0.875f }, { h * 0.2f, h * 0.025f }),
                 colour, colour, 0);
    } else if (who == THIEF) {
        Ui::rect(target, sf::FloatRect({ base.x - h * 0.11f, base.y - h * 0.92f }, { h * 0.22f, h * 0.09f }), colour, colour, 0);
        Ui::circle(target, base + sf::Vector2f(0, -h * 0.94f), h * 0.04f, colour, colour, 0);
    } else {
        Ui::rect(target, sf::FloatRect({ base.x - h * 0.12f, base.y - h * 0.95f }, { h * 0.24f, h * 0.08f }), colour, colour, 0);
        Ui::rect(target, sf::FloatRect({ base.x - h * 0.13f, base.y - h * 0.875f }, { h * 0.26f, h * 0.02f }), colour, colour, 0);
    }
}

void Art::figure(sf::RenderTarget& target, int who, sf::Vector2f feet, float height, sf::Color rim, bool faceRight,
                 float time) {
    float h = height;
    float side = 1;
    if (!faceRight) {
        side = -1;
    }
    // Draw twice: first shifted in the rim colour, then in ink, so a thin lit edge shows.
    body(target, who, feet + sf::Vector2f(-side * 4, -2), h, side, rim);
    body(target, who, feet, h, side, Theme::ink());
    // Hat band / badge so the three figures read apart.
    if (who == PLANNER) {
        Ui::rect(target, sf::FloatRect({ feet.x - h * 0.1f, feet.y - h * 0.91f }, { h * 0.2f, h * 0.02f }), Theme::siren(),
                 Theme::siren(), 0);
        // Cigarette glow and a curl of smoke.
        sf::Vector2f tip = feet + sf::Vector2f(side * h * 0.13f, -h * 0.76f);
        float glow = 0.6f + 0.4f * sin(time * 3);
        Ui::circle(target, tip, h * 0.012f + 1, Theme::withAlpha(sf::Color(255, 120, 40), (int)(255 * glow)),
                   sf::Color::Transparent, 0);
        for (int i = 1; i <= 4; i++) {
            float rise = fmod(time * 12 + i * 9, 36.0f);
            sf::Vector2f puff = tip + sf::Vector2f(sin(time + i) * 4 + side * 2, -rise);
            Ui::circle(target, puff, 2.5f + rise * 0.08f, Theme::withAlpha(Theme::muted(), (int)(90 - rise * 2.4f)),
                       sf::Color::Transparent, 0);
        }
    } else if (who == COP) {
        Ui::circle(target, feet + sf::Vector2f(side * h * 0.08f, -h * 0.6f), h * 0.025f, Theme::yellow(), Theme::ink(), 1);
    } else if (who == THIEF) {
        // Loot bag over the shoulder, on the side away from where the thief is walking.
        sf::Vector2f bag = feet + sf::Vector2f(-side * h * 0.2f, -h * 0.6f);
        Ui::line(target, feet + sf::Vector2f(side * h * 0.05f, -h * 0.68f), bag, 2, Theme::ink());
        Ui::circle(target, bag, h * 0.11f, Theme::yellow(), Theme::ink(), 2);
        Ui::rect(target, sf::FloatRect({ bag.x - h * 0.04f, bag.y - h * 0.12f }, { h * 0.08f, h * 0.04f }), Theme::ink(),
                 Theme::ink(), 0);
    }
    // Eyes catch the light under the brim.
    Ui::rect(target, sf::FloatRect({ feet.x + side * h * 0.035f - 2, feet.y - h * 0.82f }, { 4, 2 }), Theme::white(),
             Theme::white(), 0);
}

void Art::outline(sf::RenderTarget& target, int who, sf::Vector2f feet, float height, bool faceRight, sf::Color colour,
                  float width) {
    float side = 1;
    if (!faceRight) {
        side = -1;
    }
    // The silhouette drawn eight times around the figure leaves a solid edge of the given width.
    for (int i = 0; i < 8; i++) {
        float angle = i * 3.14159265f / 4;
        body(target, who, feet + sf::Vector2f(cos(angle) * width, sin(angle) * width), height, side, colour);
    }
}

void Art::policeCar(sf::RenderTarget& target, sf::Vector2f at, float width, float time) {
    float w = width;
    Ui::rect(target, sf::FloatRect({ at.x - w / 2, at.y - w * 0.18f }, { w, w * 0.18f }), Theme::ink(), Theme::white(), 2);
    Ui::rect(target, sf::FloatRect({ at.x - w * 0.25f, at.y - w * 0.32f }, { w * 0.5f, w * 0.15f }), Theme::ink(), Theme::white(), 2);
    Ui::rect(target, sf::FloatRect({ at.x - w * 0.2f, at.y - w * 0.12f }, { w * 0.4f, w * 0.05f }), Theme::white(), Theme::white(), 0);
    bool redOn = fmod(time, 0.5f) < 0.25f;
    sf::Color left = Theme::withAlpha(Theme::siren(), 90);
    sf::Color right = Theme::police();
    if (redOn) {
        left = Theme::siren();
        right = Theme::withAlpha(Theme::police(), 90);
    }
    Ui::rect(target, sf::FloatRect({ at.x - w * 0.12f, at.y - w * 0.38f }, { w * 0.12f, w * 0.06f }), left, Theme::ink(), 1);
    Ui::rect(target, sf::FloatRect({ at.x, at.y - w * 0.38f }, { w * 0.12f, w * 0.06f }), right, Theme::ink(), 1);
    Ui::circle(target, { at.x - w * 0.3f, at.y }, w * 0.08f, Theme::ink(), Theme::muted(), 2);
    Ui::circle(target, { at.x + w * 0.3f, at.y }, w * 0.08f, Theme::ink(), Theme::muted(), 2);
}
