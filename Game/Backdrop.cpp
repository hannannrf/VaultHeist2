#include "Backdrop.h"
#include <cmath>
#include "../Model/Rng.h"
#include "Theme.h"
#include "Ui.h"

using namespace std;

Backdrop::Backdrop() {
    time = 0;
    grainShift = 0;
    Rng rng(1987);
    // Two rows of buildings; the far row is taller and paler.
    for (int layer = 0; layer < 2; layer++) {
        bool far = layer == 0;
        float x = -60;
        while (x < Theme::WIDTH + 60) {
            Building b;
            b.x = x;
            b.width = (float)rng.range(50, 120);
            if (far) {
                b.height = (float)rng.range(200, 380);
            } else {
                b.height = (float)rng.range(90, 250);
            }
            b.far = far;
            buildings.push(b);
            // Lit windows on a grid inside the building.
            for (float wy = Theme::HEIGHT - b.height + 18; wy < Theme::HEIGHT - 30; wy += 22) {
                for (float wx = b.x + 10; wx < b.x + b.width - 12; wx += 16) {
                    if (rng.range(0, 99) < 16) {
                        Light l;
                        l.x = wx;
                        l.y = wy;
                        l.phase = (float)rng.range(0, 628) / 100.0f;
                        l.far = far;
                        lights.push(l);
                    }
                }
            }
            x += b.width + (float)rng.range(0, 14);
        }
    }
    for (int i = 0; i < 150; i++) {
        Drop d;
        d.x = (float)rng.range(0, Theme::WIDTH);
        d.y = (float)rng.range(0, Theme::HEIGHT);
        d.speed = (float)rng.range(520, 900);
        rain.push(d);
    }
}

void Backdrop::update(float dt) {
    time += dt;
    grainShift += dt * 60;
    for (int i = 0; i < rain.size(); i++) {
        rain[i].y += rain[i].speed * dt;
        rain[i].x -= rain[i].speed * dt * 0.18f;
        if (rain[i].y > Theme::HEIGHT) {
            rain[i].y -= Theme::HEIGHT + 20;
            rain[i].x += Theme::WIDTH * 0.18f;
        }
        if (rain[i].x < 0) {
            rain[i].x += Theme::WIDTH;
        }
    }
}

void Backdrop::drawSkyline(sf::RenderTarget& target, bool far, float offset) const {
    sf::Color colour = Theme::skyline();
    if (far) {
        colour = Theme::skylineFar();
    }
    for (int i = 0; i < buildings.size(); i++) {
        const Building& b = buildings[i];
        if (b.far != far) {
            continue;
        }
        Ui::rect(target, sf::FloatRect({ b.x + offset, Theme::HEIGHT - b.height }, { b.width, b.height }), colour, colour, 0);
        // A water tank or antenna on some roofs gives the skyline character.
        if ((int)b.width % 3 == 0) {
            Ui::rect(target, sf::FloatRect({ b.x + offset + b.width * 0.3f, Theme::HEIGHT - b.height - 16 }, { 18, 16 }), colour, colour, 0);
        } else if ((int)b.width % 3 == 1) {
            Ui::line(target, { b.x + offset + b.width * 0.6f, Theme::HEIGHT - b.height },
                     { b.x + offset + b.width * 0.6f, Theme::HEIGHT - b.height - 34 }, 3, colour);
        }
    }
    for (int i = 0; i < lights.size(); i++) {
        const Light& l = lights[i];
        if (l.far != far) {
            continue;
        }
        float glow = 0.55f + 0.45f * sin(time * 0.7f + l.phase);
        int alpha = (int)(70 + 150 * glow);
        if (far) {
            alpha = alpha / 2;
        }
        Ui::rect(target, sf::FloatRect({ l.x + offset, l.y }, { 7, 10 }), Theme::withAlpha(Theme::window(), alpha), Theme::ink(), 0);
    }
}

void Backdrop::draw(sf::RenderTarget& target, const ResourceManager& res, float shift, bool sirens) const {
    // Sky: dark at the top, a little lighter near the horizon.
    sf::VertexArray sky(sf::PrimitiveType::TriangleStrip, 4);
    sky[0] = sf::Vertex{ { 0, 0 }, Theme::night() };
    sky[1] = sf::Vertex{ { (float)Theme::WIDTH, 0 }, Theme::night() };
    sky[2] = sf::Vertex{ { 0, (float)Theme::HEIGHT }, Theme::sky() };
    sky[3] = sf::Vertex{ { (float)Theme::WIDTH, (float)Theme::HEIGHT }, Theme::sky() };
    target.draw(sky);

    // Moon with a crescent bite.
    Ui::circle(target, { 1040, 120 }, 70, Theme::withAlpha(Theme::paper(), 18), Theme::ink(), 0);
    Ui::circle(target, { 1040, 120 }, 46, Theme::paperDark(), Theme::ink(), 0);
    Ui::circle(target, { 1024, 108 }, 44, Theme::night(), Theme::ink(), 0);

    // Two searchlights sweeping the clouds.
    for (int i = 0; i < 2; i++) {
        float baseX = 300.0f + i * 560.0f;
        float angle = -1.5708f + sin(time * 0.35f + i * 2.1f) * 0.55f;
        sf::ConvexShape beam(3);
        beam.setPoint(0, { baseX, (float)Theme::HEIGHT });
        beam.setPoint(1, { baseX + cos(angle - 0.07f) * 900, Theme::HEIGHT + sin(angle - 0.07f) * 900 });
        beam.setPoint(2, { baseX + cos(angle + 0.07f) * 900, Theme::HEIGHT + sin(angle + 0.07f) * 900 });
        beam.setFillColor(Theme::withAlpha(Theme::yellow(), 16));
        target.draw(beam);
    }

    drawSkyline(target, true, shift * -10);
    drawSkyline(target, false, shift * -24);

    // Rain: thin slanted streaks.
    sf::VertexArray streaks(sf::PrimitiveType::Lines);
    for (int i = 0; i < rain.size(); i++) {
        sf::Color drop = sf::Color(150, 170, 210, 70);
        streaks.append(sf::Vertex{ { rain[i].x, rain[i].y }, drop });
        streaks.append(sf::Vertex{ { rain[i].x - 4, rain[i].y + 18 }, drop });
    }
    target.draw(streaks);

    if (sirens) {
        // Police lights wash the street from below: red and blue take turns.
        float pulse = 0.5f + 0.5f * sin(time * 7);
        sf::VertexArray glow(sf::PrimitiveType::Triangles);
        sf::Color red = Theme::withAlpha(Theme::siren(), (int)(95 * pulse));
        sf::Color blue = Theme::withAlpha(Theme::police(), (int)(95 * (1 - pulse)));
        sf::Color none = sf::Color(0, 0, 0, 0);
        float top = Theme::HEIGHT - 150.0f;
        float half = Theme::WIDTH / 2.0f;
        float bottom = (float)Theme::HEIGHT;
        glow.append(sf::Vertex{ { 0, top }, none });
        glow.append(sf::Vertex{ { half, top }, none });
        glow.append(sf::Vertex{ { 0, bottom }, red });
        glow.append(sf::Vertex{ { half, top }, none });
        glow.append(sf::Vertex{ { half, bottom }, red });
        glow.append(sf::Vertex{ { 0, bottom }, red });
        glow.append(sf::Vertex{ { half, top }, none });
        glow.append(sf::Vertex{ { (float)Theme::WIDTH, top }, none });
        glow.append(sf::Vertex{ { half, bottom }, blue });
        glow.append(sf::Vertex{ { (float)Theme::WIDTH, top }, none });
        glow.append(sf::Vertex{ { (float)Theme::WIDTH, bottom }, blue });
        glow.append(sf::Vertex{ { half, bottom }, blue });
        target.draw(glow);
    }
    drawOverlay(target, res);
}

void Backdrop::drawOverlay(sf::RenderTarget& target, const ResourceManager& res) const {
    // Vignette: dark edges fading toward the middle.
    float w = (float)Theme::WIDTH;
    float h = (float)Theme::HEIGHT;
    float edge = 180;
    sf::Color dark = sf::Color(0, 0, 0, 170);
    sf::Color clear = sf::Color(0, 0, 0, 0);
    sf::VertexArray shade(sf::PrimitiveType::Triangles);
    sf::Vector2f outer[4] = { { 0, 0 }, { w, 0 }, { w, h }, { 0, h } };
    sf::Vector2f inner[4] = { { edge, edge * 0.6f }, { w - edge, edge * 0.6f }, { w - edge, h - edge * 0.6f }, { edge, h - edge * 0.6f } };
    for (int i = 0; i < 4; i++) {
        int j = (i + 1) % 4;
        shade.append(sf::Vertex{ outer[i], dark });
        shade.append(sf::Vertex{ outer[j], dark });
        shade.append(sf::Vertex{ inner[i], clear });
        shade.append(sf::Vertex{ outer[j], dark });
        shade.append(sf::Vertex{ inner[j], clear });
        shade.append(sf::Vertex{ inner[i], clear });
    }
    target.draw(shade);

    sf::Sprite grain(res.grain());
    int offset = (int)grainShift % 128;
    grain.setTextureRect(sf::IntRect({ offset * 7 % 128, offset * 3 % 128 }, { Theme::WIDTH, Theme::HEIGHT }));
    grain.setColor(sf::Color(255, 255, 255, 120));
    target.draw(grain);
}
