#include "Ui.h"
#include <cmath>
#include "Theme.h"

using namespace std;

// ---------------------------------------------------------------- Button

Button::Button() {
    style = NORMAL;
    enabled = true;
    hover = false;
    press = 0;
    id = 0;
}

Button::Button(float x, float y, float width, float height, const string& text, int buttonStyle, int buttonId) {
    box = sf::FloatRect({ x, y }, { width, height });
    label = text;
    style = buttonStyle;
    enabled = true;
    hover = false;
    press = 0;
    id = buttonId;
}

bool Button::contains(sf::Vector2f point) const {
    return enabled && box.contains(point);
}

void Button::update(sf::Vector2f mouse, float dt) {
    hover = contains(mouse);
    press -= dt * 6;
    if (press < 0) {
        press = 0;
    }
}

void Button::draw(sf::RenderTarget& target, const ResourceManager& res) const {
    float lip = 6;
    float lift = 0;
    if (hover) {
        lift = 2;
    }
    float sink = press * lip;
    sf::Color fill = Theme::paper();
    sf::Color textColour = Theme::ink();
    sf::Color outline = Theme::ink();
    if (style == PRIMARY) {
        fill = Theme::yellow();
    } else if (style == DARK) {
        fill = Theme::panel();
        textColour = Theme::text();
        outline = Theme::white();
    } else if (style == DANGER) {
        fill = Theme::siren();
        textColour = Theme::white();
    }
    if (!enabled) {
        fill = Theme::mix(fill, Theme::panelLight(), 0.65f);
        textColour = Theme::muted();
    } else if (hover) {
        fill = Theme::mix(fill, Theme::white(), 0.15f);
    }
    float x = box.position.x;
    float y = box.position.y - lift + sink;
    // The lip: a solid ink block under the button.
    Ui::rect(target, sf::FloatRect({ box.position.x, box.position.y + lip }, box.size), Theme::ink(), Theme::ink(), 0);
    Ui::rect(target, sf::FloatRect({ x, y }, box.size), fill, outline, 3);
    unsigned int size = (unsigned int)(box.size.y * 0.5f);
    if (size > 26) {
        size = 26;
    }
    Ui::text(target, res.display(), label, size, x + box.size.x / 2, y + box.size.y / 2 - size * 0.62f, textColour, Ui::CENTER);
}

// ---------------------------------------------------------------- text

float Ui::measure(const sf::Font& font, const string& line, unsigned int size) {
    sf::Text shape(font, sf::String::fromUtf8(line.begin(), line.end()), size);
    return shape.getLocalBounds().size.x;
}

float Ui::text(sf::RenderTarget& target, const sf::Font& font, const string& line, unsigned int size,
               float x, float y, sf::Color colour, int align) {
    sf::Text shape(font, sf::String::fromUtf8(line.begin(), line.end()), size);
    shape.setFillColor(colour);
    float width = shape.getLocalBounds().size.x;
    if (align == CENTER) {
        x -= width / 2;
    } else if (align == RIGHT) {
        x -= width;
    }
    shape.setPosition({ floor(x), floor(y) });
    target.draw(shape);
    return width;
}

void Ui::comicText(sf::RenderTarget& target, const sf::Font& font, const string& line, unsigned int size,
                   float x, float y, sf::Color colour, int align, float outline, float drop) {
    sf::Text shape(font, sf::String::fromUtf8(line.begin(), line.end()), size);
    float width = shape.getLocalBounds().size.x;
    if (align == CENTER) {
        x -= width / 2;
    } else if (align == RIGHT) {
        x -= width;
    }
    shape.setOutlineColor(Theme::ink());
    shape.setOutlineThickness(outline);
    if (drop > 0) {
        shape.setFillColor(Theme::ink());
        shape.setPosition({ floor(x), floor(y + drop) });
        target.draw(shape);
    }
    shape.setFillColor(colour);
    shape.setPosition({ floor(x), floor(y) });
    target.draw(shape);
}

string Ui::wrap(const sf::Font& font, const string& line, unsigned int size, float maxWidth) {
    string result;
    string current;
    string word;
    for (int i = 0; i <= (int)line.size(); i++) {
        bool end = i == (int)line.size();
        char ch = ' ';
        if (!end) {
            ch = line[i];
        }
        if (ch == '\n') {
            if (!current.empty() || !word.empty()) {
                if (!current.empty() && !word.empty()) {
                    current += " ";
                }
                current += word;
            }
            result += current + "\n";
            current = "";
            word = "";
            continue;
        }
        if (ch != ' ') {
            word += ch;
            continue;
        }
        if (word.empty()) {
            continue;
        }
        string trial = current;
        if (!trial.empty()) {
            trial += " ";
        }
        trial += word;
        if (!current.empty() && measure(font, trial, size) > maxWidth) {
            result += current + "\n";
            current = word;
        } else {
            current = trial;
        }
        word = "";
    }
    result += current;
    return result;
}

// ---------------------------------------------------------------- shapes

void Ui::rect(sf::RenderTarget& target, sf::FloatRect box, sf::Color fill, sf::Color outline, float thickness) {
    sf::RectangleShape shape(box.size);
    shape.setPosition(box.position);
    shape.setFillColor(fill);
    if (thickness > 0) {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(-thickness);
    }
    target.draw(shape);
}

void Ui::circle(sf::RenderTarget& target, sf::Vector2f centre, float radius, sf::Color fill, sf::Color outline, float thickness) {
    sf::CircleShape shape(radius, 40);
    shape.setOrigin({ radius, radius });
    shape.setPosition(centre);
    shape.setFillColor(fill);
    if (thickness > 0) {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(thickness);
    }
    target.draw(shape);
}

void Ui::line(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, float width, sf::Color colour) {
    sf::Vector2f d = b - a;
    float length = sqrt(d.x * d.x + d.y * d.y);
    if (length < 0.01f) {
        return;
    }
    sf::RectangleShape shape({ length, width });
    shape.setOrigin({ 0, width / 2 });
    shape.setPosition(a);
    shape.setRotation(sf::radians(atan2(d.y, d.x)));
    shape.setFillColor(colour);
    target.draw(shape);
}

void Ui::dashedLine(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, float width, float dash, float gap,
                    float offset, sf::Color colour) {
    sf::Vector2f d = b - a;
    float length = sqrt(d.x * d.x + d.y * d.y);
    if (length < 0.01f) {
        return;
    }
    sf::Vector2f unit = d / length;
    float period = dash + gap;
    float start = fmod(offset, period) - period;
    for (float s = start; s < length; s += period) {
        float from = s;
        float to = s + dash;
        if (from < 0) from = 0;
        if (to > length) to = length;
        if (to > from) {
            line(target, a + unit * from, a + unit * to, width, colour);
        }
    }
}

void Ui::halftone(sf::RenderTarget& target, const ResourceManager& res, sf::FloatRect box, sf::Color colour) {
    sf::Sprite dots(res.halftone());
    dots.setTextureRect(sf::IntRect({ (int)box.position.x, (int)box.position.y }, { (int)box.size.x, (int)box.size.y }));
    dots.setPosition(box.position);
    dots.setColor(colour);
    target.draw(dots);
}

void Ui::panel(sf::RenderTarget& target, const ResourceManager& res, sf::FloatRect box, sf::Color fill,
               sf::Color border, float borderWidth, int dotAlpha) {
    rect(target, sf::FloatRect({ box.position.x + 6, box.position.y + 7 }, box.size), Theme::withAlpha(Theme::ink(), 200), Theme::ink(), 0);
    rect(target, box, fill, border, 0);
    if (dotAlpha > 0) {
        halftone(target, res, box, sf::Color(0, 0, 0, (unsigned char)dotAlpha));
    }
    rect(target, box, sf::Color::Transparent, border, borderWidth);
}

void Ui::caption(sf::RenderTarget& target, const ResourceManager& res, const string& line, unsigned int size,
                 float x, float y, float angle) {
    sf::Text shape(res.display(), sf::String::fromUtf8(line.begin(), line.end()), size);
    shape.setFillColor(Theme::ink());
    sf::FloatRect bounds = shape.getLocalBounds();
    float padX = 12;
    float padY = 7;
    sf::Vector2f boxSize(bounds.size.x + padX * 2, (float)size * 1.25f + padY * 2 - 6);
    sf::Transform turn;
    turn.rotate(sf::degrees(angle), { x, y });
    sf::RectangleShape shadow(boxSize);
    shadow.setPosition({ x + 4, y + 5 });
    shadow.setFillColor(Theme::ink());
    target.draw(shadow, turn);
    sf::RectangleShape back(boxSize);
    back.setPosition({ x, y });
    back.setFillColor(Theme::yellow());
    back.setOutlineColor(Theme::ink());
    back.setOutlineThickness(-3);
    target.draw(back, turn);
    shape.setPosition({ x + padX - bounds.position.x, y + padY - 2 });
    target.draw(shape, turn);
}

void Ui::bubble(sf::RenderTarget& target, sf::FloatRect box, sf::Vector2f tail) {
    sf::Vector2f centre = box.position + box.size / 2.0f;
    sf::ConvexShape pointer(3);
    sf::Vector2f toTail = tail - centre;
    float length = sqrt(toTail.x * toTail.x + toTail.y * toTail.y);
    sf::Vector2f side(0, 0);
    if (length > 0.01f) {
        side = sf::Vector2f(-toTail.y, toTail.x) / length * 14.0f;
    }
    pointer.setPoint(0, centre + side);
    pointer.setPoint(1, centre - side);
    pointer.setPoint(2, tail);
    pointer.setFillColor(Theme::paper());
    pointer.setOutlineColor(Theme::ink());
    pointer.setOutlineThickness(3);
    target.draw(pointer);
    rect(target, sf::FloatRect({ box.position.x + 4, box.position.y + 5 }, box.size), Theme::ink(), Theme::ink(), 0);
    rect(target, box, Theme::paper(), Theme::ink(), 3);
    // Cover the tail's outline inside the box.
    pointer.setOutlineThickness(0);
    sf::ConvexShape inner(3);
    inner.setPoint(0, centre + side * 0.7f);
    inner.setPoint(1, centre - side * 0.7f);
    inner.setPoint(2, centre + (tail - centre) * 0.5f);
    inner.setFillColor(Theme::paper());
    target.draw(inner);
}

void Ui::burst(sf::RenderTarget& target, sf::Vector2f centre, float radius, int points, sf::Color fill, float angle) {
    sf::ConvexShape shape(points * 2);
    for (int i = 0; i < points * 2; i++) {
        float a = angle + 3.14159265f * i / points;
        float r = radius;
        if (i % 2 == 1) {
            r = radius * 0.62f;
        }
        shape.setPoint(i, { centre.x + cos(a) * r, centre.y + sin(a) * r });
    }
    shape.setFillColor(fill);
    shape.setOutlineColor(Theme::ink());
    shape.setOutlineThickness(4);
    target.draw(shape);
}

void Ui::stamp(sf::RenderTarget& target, const sf::Font& font, const string& word, sf::Vector2f centre,
               float angle, unsigned int size, sf::Color colour) {
    sf::Text shape(font, word, size);
    sf::FloatRect bounds = shape.getLocalBounds();
    shape.setOrigin({ bounds.position.x + bounds.size.x / 2, bounds.position.y + bounds.size.y / 2 });
    shape.setPosition(centre);
    shape.setRotation(sf::degrees(angle));
    shape.setFillColor(colour);
    sf::RectangleShape frame({ bounds.size.x + 24, bounds.size.y + 18 });
    frame.setOrigin(frame.getSize() / 2.0f);
    frame.setPosition(centre);
    frame.setRotation(sf::degrees(angle));
    frame.setFillColor(sf::Color::Transparent);
    frame.setOutlineColor(colour);
    frame.setOutlineThickness(4);
    target.draw(frame);
    target.draw(shape);
}

void Ui::star(sf::RenderTarget& target, sf::Vector2f centre, float radius, bool filled, float angle) {
    sf::ConvexShape shape(10);
    for (int i = 0; i < 10; i++) {
        float a = angle - 3.14159265f / 2 + 3.14159265f * i / 5;
        float r = radius;
        if (i % 2 == 1) {
            r = radius * 0.45f;
        }
        shape.setPoint(i, { centre.x + cos(a) * r, centre.y + sin(a) * r });
    }
    if (filled) {
        shape.setFillColor(Theme::yellow());
    } else {
        shape.setFillColor(Theme::panelLight());
    }
    shape.setOutlineColor(Theme::ink());
    shape.setOutlineThickness(3);
    target.draw(shape);
}

void Ui::heatBar(sf::RenderTarget& target, const ResourceManager& res, sf::FloatRect box, int heat, int capacity, float flash) {
    rect(target, box, Theme::ink(), Theme::white(), 2);
    float fraction = 0;
    if (capacity > 0) {
        fraction = (float)heat / (float)capacity;
    }
    if (fraction > 1) {
        fraction = 1;
    }
    sf::Color fill = Theme::mix(Theme::siren(), Theme::white(), flash);
    rect(target, sf::FloatRect({ box.position.x + 3, box.position.y + 3 }, { (box.size.x - 6) * fraction, box.size.y - 6 }),
         fill, fill, 0);
    // Tick marks every quarter, so the bar reads without colour too.
    for (int i = 1; i < 4; i++) {
        float x = box.position.x + box.size.x * i / 4;
        line(target, { x, box.position.y + 2 }, { x, box.position.y + box.size.y - 2 }, 2, Theme::withAlpha(Theme::white(), 90));
    }
    text(target, res.display(), to_string(heat) + " / " + to_string(capacity), 17,
         box.position.x + box.size.x + 10, box.position.y + box.size.y / 2 - 12, Theme::text(), LEFT);
}
