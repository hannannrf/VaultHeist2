#include "StatePanel.h"
#include "Theme.h"
#include "Ui.h"

using namespace std;

void StatePanel::setArea(sf::FloatRect newBox) {
    box = newBox;
}

string StatePanel::valueText(int mode, int value, int value2) {
    if (mode == VALUES_DIST) {
        if (value >= GraphAlgorithms::INF) {
            return "inf";
        }
        return to_string(value);
    }
    if (mode == VALUES_HOPS) {
        if (value >= GraphAlgorithms::INF) {
            return "";
        }
        return to_string(value);
    }
    if (mode == VALUES_ORDER) {
        if (value <= 0) {
            return "";
        }
        return "#" + to_string(value);
    }
    if (mode == VALUES_SET) {
        return "set " + to_string(value);
    }
    if (mode == VALUES_BLOCKERS) {
        return "in " + to_string(value);
    }
    if (mode == VALUES_CREW) {
        if (value == 0) {
            return "A";
        }
        if (value == 1) {
            return "B";
        }
        return "";
    }
    if (mode == VALUES_LOWLINK) {
        if (value <= 0) {
            return "";
        }
        return to_string(value) + "/" + to_string(value2);
    }
    return "";
}

string StatePanel::edgeName(const Graph& graph, int edge) {
    const Edge& e = graph.edge(edge);
    string joint = "-";
    if (e.directed) {
        joint = ">";
    }
    return graph.vertex(e.from).label + joint + graph.vertex(e.to).label;
}

void StatePanel::frame(sf::RenderTarget& target, const ResourceManager& res, const string& title) const {
    Ui::panel(target, res, box, Theme::panel(), Theme::ink(), 4, 0);
    Ui::rect(target, sf::FloatRect(box.position, { box.size.x, 28 }), Theme::panelLight(), Theme::ink(), 0);
    Ui::text(target, res.display(), title, 17, box.position.x + 10, box.position.y + 3, Theme::yellow(), Ui::LEFT);
}

float StatePanel::chip(sf::RenderTarget& target, const ResourceManager& res, const string& word, float x, float y,
                       sf::Color fill) const {
    float width = Ui::measure(res.mono(), word, 15) + 14;
    Ui::rect(target, sf::FloatRect({ x, y }, { width, 24 }), fill, Theme::ink(), 2);
    Ui::text(target, res.mono(), word, 15, x + 7, y + 2, Theme::ink(), Ui::LEFT);
    return width;
}

void StatePanel::drawStep(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, const AlgoStep& step,
                          int mode) const {
    string title = step.listName;
    bool hasList = !title.empty();
    if (!hasList) {
        title = "VALUES";
    }
    frame(target, res, title);
    float left = box.position.x + 10;
    float right = box.position.x + box.size.x - 10;
    float x = left;
    float y = box.position.y + 36;
    if (!hasList) {
        // No queue or heap (Bellman-Ford checks every street each pass): values move up.
        y = box.position.y + 6;
    } else if (step.list.empty()) {
        Ui::text(target, res.mono(), "(empty)", 15, x, y + 2, Theme::muted(), Ui::LEFT);
    }
    for (int i = 0; i < step.list.size(); i++) {
        string word;
        if (step.listHoldsEdges) {
            word = edgeName(graph, step.list[i]);
        } else {
            word = graph.vertex(step.list[i]).label;
        }
        if (i < step.listKey.size()) {
            word = to_string(step.listKey[i]) + " " + word;
        }
        float width = Ui::measure(res.mono(), word, 15) + 14;
        if (x + width > right) {
            x = left;
            y += 30;
            if (y > box.position.y + 100) {
                Ui::text(target, res.mono(), "...", 15, x, y, Theme::muted(), Ui::LEFT);
                break;
            }
        }
        // The front of the queue / top of the stack / heap minimum is the gold chip.
        sf::Color fill = Theme::paper();
        if (i == 0) {
            fill = Theme::current();
        }
        x += chip(target, res, word, x, y, fill) + 6;
    }
    if (mode == VALUES_NONE) {
        return;
    }
    // Per-district values, four to a row.
    float top = box.position.y + 104;
    if (!hasList) {
        top = box.position.y + 40;
    }
    if (y + 30 > top) {
        top = y + 32;
    }
    Ui::line(target, { left, top - 6 }, { right, top - 6 }, 1, Theme::muted());
    float cell = (right - left) / 4;
    for (int v = 0; v < graph.vertexCount(); v++) {
        int value2 = 0;
        if (v < step.value2.size()) {
            value2 = step.value2[v];
        }
        string text = valueText(mode, step.value[v], value2);
        if (text.empty()) {
            text = "-";
        }
        float cx = left + (v % 4) * cell;
        float cy = top + (v / 4) * 22;
        Ui::text(target, res.mono(), graph.vertex(v).label, 14, cx, cy, Theme::muted(), Ui::LEFT);
        Ui::text(target, res.mono(), text, 14, cx + 38, cy, Theme::text(), Ui::LEFT);
    }
}

int StatePanel::tabAt(sf::Vector2f mouse) const {
    for (int i = 0; i < 3; i++) {
        sf::FloatRect tab({ box.position.x + 10 + i * 126.0f, box.position.y + 34 }, { 118, 26 });
        if (tab.contains(mouse)) {
            return i;
        }
    }
    return -1;
}

void StatePanel::drawRepresentation(sf::RenderTarget& target, const ResourceManager& res, const Graph& graph, int tab) const {
    frame(target, res, "THE MAP, THREE WAYS");
    const char* names[] = { "ADJ. LIST", "MATRIX", "EDGE LIST" };
    for (int i = 0; i < 3; i++) {
        sf::FloatRect rect({ box.position.x + 10 + i * 126.0f, box.position.y + 34 }, { 118, 26 });
        sf::Color fill = Theme::panelLight();
        sf::Color ink = Theme::text();
        if (i == tab) {
            fill = Theme::yellow();
            ink = Theme::ink();
        }
        Ui::rect(target, rect, fill, Theme::ink(), 2);
        Ui::text(target, res.display(), names[i], 15, rect.position.x + rect.size.x / 2, rect.position.y + 3, ink, Ui::CENTER);
    }
    float x = box.position.x + 12;
    float y = box.position.y + 68;
    int n = graph.vertexCount();
    if (tab == TAB_LIST) {
        for (int v = 0; v < n; v++) {
            string line = graph.vertex(v).label + ":";
            const DynArray<Link>& links = graph.links(v);
            for (int i = 0; i < links.size(); i++) {
                line += " " + graph.vertex(links[i].to).label + "(" + to_string(graph.edge(links[i].edge).weight) + ")";
            }
            Ui::text(target, res.mono(), line, 13, x, y + v * 17.0f, Theme::text(), Ui::LEFT);
        }
    } else if (tab == TAB_MATRIX) {
        DynArray<DynArray<int>> matrix = graph.matrix();
        float cell = 42;
        for (int c = 0; c < n; c++) {
            Ui::text(target, res.mono(), graph.vertex(c).label, 13, x + 44 + c * cell, y, Theme::yellow(), Ui::LEFT);
        }
        for (int r = 0; r < n; r++) {
            float rowY = y + 16 + r * 16.0f;
            Ui::text(target, res.mono(), graph.vertex(r).label, 13, x, rowY, Theme::yellow(), Ui::LEFT);
            for (int c = 0; c < n; c++) {
                string cellText = ".";
                if (matrix[r][c] != -1) {
                    cellText = to_string(graph.edge(matrix[r][c]).weight);
                }
                Ui::text(target, res.mono(), cellText, 13, x + 52 + c * cell, rowY, Theme::text(), Ui::LEFT);
            }
        }
    } else {
        int m = graph.edgeCount();
        int perColumn = (m + 1) / 2;
        for (int e = 0; e < m; e++) {
            float cx = x + (e / perColumn) * 190.0f;
            float cy = y + (e % perColumn) * 17.0f;
            string line = "(" + graph.vertex(graph.edge(e).from).label + ", " + graph.vertex(graph.edge(e).to).label + ", " +
                          to_string(graph.edge(e).weight) + ")";
            Ui::text(target, res.mono(), line, 13, cx, cy, Theme::text(), Ui::LEFT);
        }
    }
}

void StatePanel::drawLines(sf::RenderTarget& target, const ResourceManager& res, const string& title,
                           const DynArray<string>& lines) const {
    frame(target, res, title);
    float y = box.position.y + 38;
    for (int i = 0; i < lines.size(); i++) {
        string wrapped = Ui::wrap(res.mono(), lines[i], 14, box.size.x - 24);
        Ui::text(target, res.mono(), wrapped, 14, box.position.x + 12, y, Theme::text(), Ui::LEFT);
        int count = 1;
        for (int c = 0; c < (int)wrapped.size(); c++) {
            if (wrapped[c] == '\n') {
                count++;
            }
        }
        y += count * 18.0f + 4;
    }
}
