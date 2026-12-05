#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "../Model/DynArray.h"
#include "../Model/Graph.h"
#include "ResourceManager.h"

// Scene: everything the renderer needs to draw one frame of the city map.
// Gameplay fills it from the current algorithm step plus the player's own picks.
struct Scene {
    DynArray<int> vertexMark;           // Mark:: per vertex
    DynArray<int> edgeMark;             // Mark:: per edge
    DynArray<std::string> badge;        // per vertex: value text ("d=3", "crew A"), empty for none
    DynArray<std::string> edgeText;     // per edge: label override ("4/7"), empty = cost
    DynArray<bool> picked;              // per vertex: chosen by the player (multi-select)
    DynArray<bool> edgePicked;          // per edge: chosen by the player (multi-select)
    int hoverVertex;
    int hoverEdge;
    int focusVertex;
    int focusEdge;
    int source;                         // drawn with a START tag, -1 if none
    int target;                         // drawn with an EXIT tag, -1 if none
    bool showCost;                      // draw street costs
    int car;                            // vertex where the getaway car is, -1 if none

    void reset(const Graph& graph);
};

// AnimationController: eases colours between steps so a change is seen, not just swapped.
// A street that turns green "grows" from one end, and a district that becomes NOW pops.
class AnimationController {
public:
    void reset(const Graph& graph);
    void update(float dt, const Scene& scene, bool enabled);

    sf::Color vertexColour(int v) const;
    sf::Color edgeColour(int e) const;
    float vertexPop(int v) const;    // 1 = normal size
    float edgeGrow(int e) const;     // 0..1 of the line drawn

private:
    DynArray<sf::Color> vertexShown;
    DynArray<sf::Color> edgeShown;
    DynArray<int> vertexLast;
    DynArray<int> edgeLast;
    DynArray<float> pop;
    DynArray<float> grow;
};

// Renderer: draws the city map (graph) inside a box of the virtual screen.
// Level coordinates (800 x 560) are scaled into the box, so any box size works.
class Renderer {
public:
    Renderer();

    void setArea(sf::FloatRect newBox);
    sf::FloatRect area() const { return box; }
    sf::Vector2f point(const Graph& graph, int vertex) const;
    float radius() const;
    int vertexAt(const Graph& graph, sf::Vector2f mouse) const;   // -1 if none
    int edgeAt(const Graph& graph, sf::Vector2f mouse) const;     // -1 if none

    void draw(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
              const AnimationController& anim, float time) const;
    // draw() in two layers, so something can walk on the streets under the districts and their tags.
    void drawStreets(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
                     const AnimationController& anim, float time) const;
    void drawDistricts(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
                       const AnimationController& anim, float time) const;

private:
    sf::FloatRect box;
    float scale;
    sf::Vector2f origin;

    void edgeEnds(const Graph& graph, int e, sf::Vector2f& a, sf::Vector2f& b) const;
    void drawBoard(sf::RenderTarget& target, const ResourceManager& res) const;
    void drawEdge(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
                  const AnimationController& anim, int e, float time) const;
    void drawVertex(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const Scene& scene,
                    const AnimationController& anim, int v, float time) const;
    static void pill(sf::RenderTarget& target, const sf::Font& font, const std::string& word, unsigned int size,
                     sf::Vector2f centre, sf::Color fill, sf::Color ink);
};
