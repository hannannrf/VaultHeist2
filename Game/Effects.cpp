#include "Effects.h"
#include <cmath>
#include "Theme.h"
#include "Ui.h"

using namespace std;

Effects::Effects() : rng(4242) {
    enabled = true;
    shakeLeft = 0;
    shakeTime = 1;
    shakeStrength = 0;
    flashLeft = 0;
    flashTime = 1;
    flashColour = sf::Color::White;
}

void Effects::setEnabled(bool on) {
    enabled = on;
}

void Effects::shake(float strength, float seconds) {
    if (!enabled) {
        return;
    }
    shakeStrength = strength;
    shakeLeft = seconds;
    shakeTime = seconds;
}

void Effects::flash(sf::Color colour, float seconds) {
    if (!enabled) {
        return;
    }
    flashColour = colour;
    flashLeft = seconds;
    flashTime = seconds;
}

void Effects::floatText(const string& word, sf::Vector2f at, sf::Color colour, unsigned int size) {
    Floater item;
    item.word = word;
    item.at = at;
    item.colour = colour;
    item.size = size;
    item.age = 0;
    floaters.push(item);
}

void Effects::sparks(sf::Vector2f at, sf::Color colour, int count) {
    if (!enabled) {
        return;
    }
    for (int i = 0; i < count; i++) {
        Spark spark;
        float angle = rng.range(0, 628) / 100.0f;
        float speed = (float)rng.range(120, 340);
        spark.at = at;
        spark.speed = { cos(angle) * speed, sin(angle) * speed - 120 };
        spark.colour = colour;
        spark.age = 0;
        spark.life = rng.range(50, 90) / 100.0f;
        spark.spin = (float)rng.range(-400, 400);
        particles.push(spark);
    }
}

void Effects::update(float dt) {
    if (shakeLeft > 0) {
        shakeLeft -= dt;
        // Decaying shake: strong at first, then settles.
        float power = shakeStrength * (shakeLeft / shakeTime);
        shakeOffset = { (float)rng.range(-100, 100) / 100.0f * power, (float)rng.range(-100, 100) / 100.0f * power };
    } else {
        shakeOffset = { 0, 0 };
    }
    if (flashLeft > 0) {
        flashLeft -= dt;
    }
    for (int i = floaters.size() - 1; i >= 0; i--) {
        floaters[i].age += dt;
        floaters[i].at.y -= 38 * dt;
        if (floaters[i].age > 1.3f) {
            floaters.removeAt(i);
        }
    }
    for (int i = particles.size() - 1; i >= 0; i--) {
        Spark& spark = particles[i];
        spark.age += dt;
        spark.speed.y += 620 * dt;
        spark.at += spark.speed * dt;
        if (spark.age > spark.life) {
            particles.removeAt(i);
        }
    }
}

sf::Vector2f Effects::offset() const {
    return shakeOffset;
}

void Effects::drawWorld(sf::RenderTarget& target, const ResourceManager& res) const {
    for (int i = 0; i < particles.size(); i++) {
        const Spark& spark = particles[i];
        float left = 1 - spark.age / spark.life;
        // Fade only in the last 30% of the life.
        float alpha = 1;
        if (left < 0.3f) {
            alpha = left / 0.3f;
        }
        sf::RectangleShape bit({ 7, 7 });
        bit.setOrigin({ 3.5f, 3.5f });
        bit.setPosition(spark.at);
        bit.setRotation(sf::degrees(spark.spin * spark.age));
        bit.setFillColor(Theme::withAlpha(spark.colour, (int)(255 * alpha)));
        bit.setOutlineColor(Theme::withAlpha(Theme::ink(), (int)(255 * alpha)));
        bit.setOutlineThickness(1.5f);
        target.draw(bit);
    }
    for (int i = 0; i < floaters.size(); i++) {
        const Floater& item = floaters[i];
        // Pop to 1.4x, settle to 1x, then fade.
        float scale = 1;
        if (item.age < 0.12f) {
            scale = 0.6f + item.age / 0.12f * 0.8f;
        } else if (item.age < 0.3f) {
            scale = 1.4f - (item.age - 0.12f) / 0.18f * 0.4f;
        }
        int alpha = 255;
        if (item.age > 0.8f) {
            alpha = (int)(255 * (1.3f - item.age) / 0.5f);
        }
        sf::Text shape(res.display(), sf::String::fromUtf8(item.word.begin(), item.word.end()), item.size);
        sf::FloatRect bounds = shape.getLocalBounds();
        shape.setOrigin({ bounds.position.x + bounds.size.x / 2, bounds.position.y + bounds.size.y / 2 });
        shape.setPosition(item.at);
        shape.setScale({ scale, scale });
        shape.setFillColor(Theme::withAlpha(item.colour, alpha));
        shape.setOutlineColor(Theme::withAlpha(Theme::ink(), alpha));
        shape.setOutlineThickness(3);
        target.draw(shape);
    }
}

void Effects::drawFlash(sf::RenderTarget& target) const {
    if (flashLeft <= 0) {
        return;
    }
    float t = flashLeft / flashTime;
    Ui::rect(target, sf::FloatRect({ 0, 0 }, { (float)Theme::WIDTH, (float)Theme::HEIGHT }),
             Theme::withAlpha(flashColour, (int)(110 * t)), sf::Color::Transparent, 0);
}
