#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "../Model/DynArray.h"
#include "../Model/Graph.h"
#include "../Model/GraphAlgorithms.h"
#include "ResourceManager.h"

// StatePanel: shows the data structure behind the current step: the queue, stack or heap
// as a row of chips, and each district's value (distance, crew, in-degree, set, disc/low).
// On mission 1.1 it shows the map as an adjacency list, an adjacency matrix or an edge list.
class StatePanel {
public:
    // How per-district values are written.
    static const int VALUES_NONE = 0;
    static const int VALUES_DIST = 1;      // number or "inf"
    static const int VALUES_HOPS = 2;      // number, blank if unreached
    static const int VALUES_ORDER = 3;     // "#3" visit number
    static const int VALUES_SET = 4;       // Union-Find set
    static const int VALUES_BLOCKERS = 5;  // in-degree left
    static const int VALUES_CREW = 6;      // "A" / "B"
    static const int VALUES_LOWLINK = 7;   // "3/1" = disc / low

    static const int TAB_LIST = 0;
    static const int TAB_MATRIX = 1;
    static const int TAB_EDGES = 2;

    void setArea(sf::FloatRect newBox);
    sf::FloatRect area() const { return box; }

    static std::string valueText(int mode, int value, int value2);
    static std::string edgeName(const Graph& graph, int edge);

    void drawStep(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const AlgoStep& step,
                  int mode) const;
    void drawRepresentation(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, int tab) const;
    // Free text lines (route so far, picks so far).
    void drawLines(sf::RenderTarget& target, const ResourceManager& res, const std::string& title,
                   const DynArray<std::string>& lines) const;
    int tabAt(sf::Vector2f mouse) const;   // -1 if none

private:
    sf::FloatRect box;

    void frame(sf::RenderTarget& target, const ResourceManager& res, const std::string& title) const;
    float chip(sf::RenderTarget& target, const ResourceManager& res, const std::string& word, float x, float y,
               sf::Color fill) const;
};
