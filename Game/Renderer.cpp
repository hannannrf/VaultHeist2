#include "Renderer.h"
#include <cmath>
#include "../Model/GraphAlgorithms.h"
#include "../Model/LevelManager.h"
#include "Theme.h"
#include "Ui.h"

using namespace std;

// ---------------------------------------------------------------- Scene

void Scene::reset(const Graph& graph) {
    int n = graph.vertexCount();
    int m = graph.edgeCount();
    vertexMark.clear();
    vertexMark.resize(n, Mark::UNSEEN);
    edgeMark.clear();
    edgeMark.resize(m, Mark::UNSEEN);
    badge.clear();
    badge.resize(n, "");
    edgeText.clear();
    edgeText.resize(m, "");
    picked.clear();
    picked.resize(n, false);
    edgePicked.clear();
    edgePicked.resize(m, false);
    hoverVertex = -1;
    hoverEdge = -1;
    focusVertex = -1;
    focusEdge = -1;
    source = -1;
    target = -1;
    showCost = true;
    car = -1;
}

// ---------------------------------------------------------------- AnimationController

void AnimationController::reset(const Graph& graph) {
    int n = graph.vertexCount();
    int m = graph.edgeCount();
    vertexShown.clear();
    vertexShown.resize(n, Theme::unseen());
    edgeShown.clear();
    edgeShown.resize(m, Theme::unseen());
    vertexLast.clear();
    vertexLast.resize(n, Mark::UNSEEN);
    edgeLast.clear();
    edgeLast.resize(m, Mark::UNSEEN);
    pop.clear();
    pop.resize(n, 0.0f);
    grow.clear();
    grow.resize(m, 1.0f);
}

void AnimationController::update(float dt, const Scene& scene, bool enabled) {
    // Exponential easing: about 90% of the way in a quarter of a second.
    float blend = 1 - exp(-dt * 10);
    if (!enabled) {
        blend = 1;
    }
    for (int v = 0; v < vertexShown.size(); v++) {
        int mark = scene.vertexMark[v];
        if (mark != vertexLast[v]) {
            if (mark == Mark::CURRENT || mark == Mark::ACCEPTED || mark == Mark::REJECTED) {
                pop[v] = 1;
            }
            vertexLast[v] = mark;
        }
        vertexShown[v] = Theme::mix(vertexShown[v], Theme::mark(mark), blend);
        pop[v] -= dt * 3;
        if (pop[v] < 0 || !enabled) {
            pop[v] = 0;
        }
    }
    for (int e = 0; e < edgeShown.size(); e++) {
        int mark = scene.edgeMark[e];
        if (mark != edgeLast[e]) {
            if (mark == Mark::ACCEPTED && enabled) {
                grow[e] = 0;
            }
            edgeLast[e] = mark;
        }
        edgeShown[e] = Theme::mix(edgeShown[e], Theme::mark(mark), blend);
        grow[e] += dt * 2.5f;
        if (grow[e] > 1) {
            grow[e] = 1;
        }
    }
}

sf::Color AnimationController::vertexColour(int v) const {
    return vertexShown[v];
}

sf::Color AnimationController::edgeColour(int e) const {
    return edgeShown[e];
}

float AnimationController::vertexPop(int v) const {
    // Overshoot: the district swells a little, then settles back.
    float t = pop[v];
    return 1 + 0.22f * sin(t * 3.14159265f) * t;
}

float AnimationController::edgeGrow(int e) const {
    return grow[e];
}

// ---------------------------------------------------------------- Renderer

Renderer::Renderer() {
    setArea(sf::FloatRect({ 0, 0 }, { (float)LevelManager::MAP_WIDTH, (float)LevelManager::MAP_HEIGHT }));
}

void Renderer::setArea(sf::FloatRect newBox) {
    box = newBox;
    float sx = box.size.x / LevelManager::MAP_WIDTH;
    float sy = box.size.y / LevelManager::MAP_HEIGHT;
    scale = sx;
    if (sy < sx) {
        scale = sy;
    }
    origin.x = box.position.x + (box.size.x - LevelManager::MAP_WIDTH * scale) / 2;
    origin.y = box.position.y + (box.size.y - LevelManager::MAP_HEIGHT * scale) / 2;
}

sf::Vector2f Renderer::point(const Graph& graph, int vertex) const {
    const Vertex& v = graph.vertex(vertex);
    return { origin.x + v.x * scale, origin.y + v.y * scale };
}

float Renderer::radius() const {
    return 26 * scale;
}

int Renderer::vertexAt(const Graph& graph, sf::Vector2f mouse) const {
    float r = radius() + 6;
    for (int v = 0; v < graph.vertexCount(); v++) {
        sf::Vector2f d = point(graph, v) - mouse;
        if (d.x * d.x + d.y * d.y <= r * r) {
            return v;
        }
    }
    return -1;
}

int Renderer::edgeAt(const Graph& graph, sf::Vector2f mouse) const {
    if (vertexAt(graph, mouse) != -1) {
        return -1;
    }
    int best = -1;
    float bestDistance = 12;
    for (int e = 0; e < graph.edgeCount(); e++) {
        sf::Vector2f a;
        sf::Vector2f b;
        edgeEnds(graph, e, a, b);
        sf::Vector2f ab = b - a;
        float lengthSquared = ab.x * ab.x + ab.y * ab.y;
        if (lengthSquared <= 0) {
            continue;
        }
        // Distance from the mouse to the closest point on the segment.
        float t = ((mouse.x - a.x) * ab.x + (mouse.y - a.y) * ab.y) / lengthSquared;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        sf::Vector2f closest = a + ab * t;
        sf::Vector2f d = mouse - closest;
        float distance = sqrt(d.x * d.x + d.y * d.y);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = e;
        }
    }
    return best;
}

void Renderer::edgeEnds(const Graph& graph, int e, sf::Vector2f& a, sf::Vector2f& b) const {
    const Edge& edge = graph.edge(e);
    a = point(graph, edge.from);
    b = point(graph, edge.to);
    // Two opposite one-way streets would overlap, so each moves a little to its own side.
    if (edge.directed && graph.findEdge(edge.to, edge.from) != -1) {
        sf::Vector2f d = b - a;
        float length = sqrt(d.x * d.x + d.y * d.y);
        if (length > 0) {
            sf::Vector2f side(-d.y / length * 9, d.x / length * 9);
            a += side;
            b += side;
        }
    }
}

void Renderer::pill(sf::RenderTarget& target, const sf::Font& font, const string& word, unsigned int size,
                    sf::Vector2f centre, sf::Color fill, sf::Color ink) {
    sf::Text shape(font, word, size);
    sf::FloatRect bounds = shape.getLocalBounds();
    float w = bounds.size.x + 12;
    float h = (float)size + 8;
    Ui::rect(target, sf::FloatRect({ floor(centre.x - w / 2), floor(centre.y - h / 2) }, { w, h }), fill, Theme::ink(), 2);
    shape.setFillColor(ink);
    shape.setPosition({ floor(centre.x - bounds.size.x / 2 - bounds.position.x),
                        floor(centre.y - bounds.size.y / 2 - bounds.position.y) });
    target.draw(shape);
}

void Renderer::drawBoard(sf::RenderTarget& target, const ResourceManager& res) const {
    Ui::rect(target, box, Theme::block(), Theme::ink(), 0);
    // Faint city grid, like a planner's street map.
    for (float x = box.position.x + 20; x < box.position.x + box.size.x; x += 40) {
        Ui::line(target, { x, box.position.y }, { x, box.position.y + box.size.y }, 1, Theme::withAlpha(Theme::panelLight(), 140));
    }
    for (float y = box.position.y + 20; y < box.position.y + box.size.y; y += 40) {
        Ui::line(target, { box.position.x, y }, { box.position.x + box.size.x, y }, 1, Theme::withAlpha(Theme::panelLight(), 140));
    }
    Ui::halftone(target, res, box, sf::Color(0, 0, 0, 50));
    Ui::rect(target, box, sf::Color::Transparent, Theme::ink(), 4);
}

void Renderer::drawEdge(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
                        const AnimationController& anim, int e, float time) const {
    sf::Vector2f a;
    sf::Vector2f b;
    edgeEnds(graph, e, a, b);
    sf::Vector2f d = b - a;
    float length = sqrt(d.x * d.x + d.y * d.y);
    if (length <= 0) {
        return;
    }
    sf::Vector2f unit = d / length;
    float r = radius();
    sf::Vector2f start = a + unit * r;
    sf::Vector2f end = b - unit * r;
    const Edge& edge = graph.edge(e);
    if (edge.directed) {
        end -= unit * 6.0f;
    }
    int mark = scene.edgeMark[e];
    sf::Color colour = anim.edgeColour(e);

    // Hover and player picks first, so they glow from under the street.
    if (scene.hoverEdge == e) {
        Ui::line(target, start, end, 26, Theme::withAlpha(Theme::yellow(), 120));
    }
    if (scene.edgePicked[e]) {
        Ui::line(target, start, end, 28, Theme::withAlpha(Theme::police(), 170));
    }
    // The road itself.
    Ui::line(target, start, end, 18, Theme::ink());
    Ui::line(target, start, end, 13, Theme::road());

    if (mark == Mark::UNSEEN) {
        Ui::dashedLine(target, start, end, 2, 8, 8, 0, Theme::withAlpha(Theme::paper(), 90));
    } else if (mark == Mark::FRONTIER) {
        Ui::dashedLine(target, start, end, 6, 12, 8, time * 24, colour);
    } else if (mark == Mark::CURRENT) {
        Ui::line(target, start, end, 10, colour);
    } else if (mark == Mark::ACCEPTED) {
        sf::Vector2f tip = start + (end - start) * anim.edgeGrow(e);
        Ui::line(target, start, tip, 8, colour);
    } else {
        Ui::line(target, start, end, 6, colour);
    }

    if (edge.directed) {
        sf::Color arrow = colour;
        if (mark == Mark::UNSEEN) {
            arrow = Theme::paperDark();
        }
        sf::Vector2f side(-unit.y, unit.x);
        sf::Vector2f tip = b - unit * r;
        sf::ConvexShape head(3);
        head.setPoint(0, tip);
        head.setPoint(1, tip - unit * 18.0f + side * 9.0f);
        head.setPoint(2, tip - unit * 18.0f - side * 9.0f);
        head.setFillColor(arrow);
        head.setOutlineColor(Theme::ink());
        head.setOutlineThickness(2);
        target.draw(head);
    }

    // Second cue beside the colour: a tick for accepted, an X for rejected.
    sf::Vector2f iconAt = start + (end - start) * 0.3f;
    if (mark == Mark::ACCEPTED && anim.edgeGrow(e) >= 1) {
        Ui::circle(target, iconAt, 10, Theme::accepted(), Theme::ink(), 2);
        Ui::line(target, iconAt + sf::Vector2f(-5, 0), iconAt + sf::Vector2f(-1, 4), 3, Theme::ink());
        Ui::line(target, iconAt + sf::Vector2f(-1, 4), iconAt + sf::Vector2f(5, -4), 3, Theme::ink());
    } else if (mark == Mark::REJECTED) {
        Ui::circle(target, iconAt, 10, Theme::rejected(), Theme::ink(), 2);
        Ui::line(target, iconAt + sf::Vector2f(-4, -4), iconAt + sf::Vector2f(4, 4), 3, Theme::white());
        Ui::line(target, iconAt + sf::Vector2f(-4, 4), iconAt + sf::Vector2f(4, -4), 3, Theme::white());
    }

    string label = scene.edgeText[e];
    if (label.empty() && scene.showCost) {
        label = to_string(edge.weight);
    }
    if (!label.empty()) {
        sf::Vector2f middle = (start + end) / 2.0f;
        sf::Color fill = Theme::paper();
        if (mark == Mark::CURRENT) {
            fill = Theme::yellow();
        }
        pill(target, res.mono(), label, 15, middle, fill, Theme::ink());
    }
}

void Renderer::drawVertex(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
                          const AnimationController& anim, int v, float time) const {
    sf::Vector2f at = point(graph, v);
    float r = radius() * anim.vertexPop(v);
    int mark = scene.vertexMark[v];

    if (scene.focusVertex == v) {
        float pulse = 0.5f + 0.5f * sin(time * 6);
        Ui::circle(target, at, r * 1.55f + pulse * 4, Theme::withAlpha(Theme::yellow(), 60 + (int)(pulse * 50)),
                   sf::Color::Transparent, 0);
    }
    if (scene.picked[v]) {
        Ui::circle(target, at, r + 9, sf::Color::Transparent, Theme::police(), 5);
    }
    if (scene.hoverVertex == v) {
        Ui::circle(target, at, r + 5, sf::Color::Transparent, Theme::yellow(), 3);
    }
    Ui::circle(target, at + sf::Vector2f(3, 4), r, Theme::ink(), sf::Color::Transparent, 0);
    Ui::circle(target, at, r, anim.vertexColour(v), Theme::ink(), 4);

    const Vertex& vertex = graph.vertex(v);
    // Text shrinks with the map (briefing preview), but never below a readable size.
    float textScale = scale;
    if (textScale > 1) {
        textScale = 1;
    }
    if (textScale < 0.7f) {
        textScale = 0.7f;
    }
    sf::Text label(res.display(), vertex.label, (unsigned int)(18 * textScale));
    sf::FloatRect bounds = label.getLocalBounds();
    label.setPosition({ floor(at.x - bounds.size.x / 2 - bounds.position.x), floor(at.y - bounds.size.y / 2 - bounds.position.y) });
    label.setFillColor(Theme::ink());
    target.draw(label);

    pill(target, res.body(), vertex.name, (unsigned int)(13 * textScale), at + sf::Vector2f(0, r + 14), Theme::withAlpha(Theme::ink(), 220), Theme::text());

    string word = Theme::markWord(mark);
    if (!word.empty()) {
        pill(target, res.display(), word, 12, at + sf::Vector2f(r + 10, -r + 2), Theme::ink(), Theme::mark(mark));
    }
    if (!scene.badge[v].empty()) {
        pill(target, res.mono(), scene.badge[v], 14, at + sf::Vector2f(-r - 18, -r + 2), Theme::paper(), Theme::ink());
    }
    if (scene.source == v) {
        pill(target, res.display(), "START", 12, at + sf::Vector2f(0, -r - 14), Theme::yellow(), Theme::ink());
    } else if (scene.target == v) {
        pill(target, res.display(), "EXIT", 12, at + sf::Vector2f(0, -r - 14), Theme::accepted(), Theme::ink());
    }
}

void Renderer::draw(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
                    const AnimationController& anim, float time) const {
    drawStreets(target, res, graph, scene, anim, time);
    drawDistricts(target, res, graph, scene, anim, time);
}

void Renderer::drawStreets(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
                           const AnimationController& anim, float time) const {
    drawBoard(target, res);
    for (int e = 0; e < graph.edgeCount(); e++) {
        drawEdge(target, res, graph, scene, anim, e, time);
    }
}

void Renderer::drawDistricts(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
                             const AnimationController& anim, float time) const {
    for (int v = 0; v < graph.vertexCount(); v++) {
        drawVertex(target, res, graph, scene, anim, v, time);
    }
    if (scene.car != -1) {
        // The getaway car parks beside the district it is in.
        sf::Vector2f at = point(graph, scene.car) + sf::Vector2f(-radius() - 30, radius() - 2);
        Ui::rect(target, sf::FloatRect({ at.x - 18, at.y - 6 }, { 36, 14 }), Theme::yellow(), Theme::ink(), 2);
        Ui::rect(target, sf::FloatRect({ at.x - 9, at.y - 14 }, { 18, 9 }), Theme::yellow(), Theme::ink(), 2);
        Ui::circle(target, { at.x - 10, at.y + 9 }, 5, Theme::ink(), Theme::ink(), 0);
        Ui::circle(target, { at.x + 10, at.y + 9 }, 5, Theme::ink(), Theme::ink(), 0);
    }
}
