#include "LevelManager.h"
#include <fstream>
#include <sstream>
#include "Json.h"

using namespace std;

bool LevelManager::readFile(const string& path, string& text) {
    ifstream file(path, ios::binary);
    if (!file) {
        return false;
    }
    stringstream buffer;
    buffer << file.rdbuf();
    text = buffer.str();
    return true;
}

bool LevelManager::loadFolder(const string& folder, string& error) {
    levels.clear();
    for (int act = 1; act <= ACTS; act++) {
        string path = folder + "/act" + to_string(act) + ".json";
        string text;
        if (!readFile(path, text)) {
            error = "Cannot open " + path;
            return false;
        }
        if (!loadText(text, error)) {
            error = path + ": " + error;
            return false;
        }
    }
    return true;
}

bool LevelManager::loadText(const string& text, string& error) {
    JsonValue* root = JsonValue::parse(text, error);
    if (root == nullptr) {
        return false;
    }
    bool ok = true;
    string act = root->getString("act", "");
    JsonValue* list = root->get("levels");
    if (list == nullptr || list->type != JsonValue::TYPE_ARRAY) {
        error = "Missing \"levels\" array.";
        ok = false;
    }
    for (int i = 0; ok && i < list->items.size(); i++) {
        Level level;
        if (!readLevel(*list->items[i], act, level, error) || !checkLevel(level, error)) {
            if (!level.id.empty()) {
                error = "Level " + level.id + ": " + error;
            }
            ok = false;
        } else {
            levels.push(level);
        }
    }
    delete root;
    return ok;
}

bool LevelManager::readLevel(const JsonValue& item, const string& act, Level& level, string& error) {
    level.id = item.getString("id", "");
    level.act = act;
    level.title = item.getString("title", "");
    level.mission = item.getString("mission", "");
    level.topic = item.getString("topic", "");
    level.briefing = item.getString("briefing", "");
    level.kind = LevelKind::fromName(item.getString("kind", ""));
    level.penalty = item.getInt("penalty", 2);
    level.mistakesAllowed = item.getInt("mistakesAllowed", 3);
    level.source = -1;
    level.target = -1;
    level.extraFrom = -1;
    level.extraTo = -1;
    if (level.id.empty() || level.title.empty()) {
        error = "Every level needs an id and a title.";
        return false;
    }
    if (level.kind == -1) {
        error = "Unknown kind \"" + item.getString("kind", "") + "\".";
        return false;
    }

    JsonValue* directed = item.get("directed");
    level.graph.setDirected(directed != nullptr && directed->type == JsonValue::TYPE_BOOL && directed->flag);

    JsonValue* districts = item.get("districts");
    if (districts == nullptr || districts->type != JsonValue::TYPE_ARRAY || districts->items.empty()) {
        error = "Missing \"districts\".";
        return false;
    }
    for (int i = 0; i < districts->items.size(); i++) {
        const JsonValue& d = *districts->items[i];
        string label = d.getString("label", "");
        if (label.empty() || level.graph.findVertex(label) != -1) {
            error = "District labels must be present and unique.";
            return false;
        }
        int x = d.getInt("x", -1);
        int y = d.getInt("y", -1);
        if (x < 0 || x > MAP_WIDTH || y < 0 || y > MAP_HEIGHT) {
            error = "District " + label + " is outside the 800 x 560 map.";
            return false;
        }
        level.graph.addVertex(label, d.getString("name", label), x, y);
    }

    JsonValue* streets = item.get("streets");
    if (streets != nullptr && streets->type == JsonValue::TYPE_ARRAY) {
        for (int i = 0; i < streets->items.size(); i++) {
            const JsonValue& s = *streets->items[i];
            int from = level.graph.findVertex(s.getString("from", ""));
            int to = level.graph.findVertex(s.getString("to", ""));
            if (from == -1 || to == -1) {
                error = "A street uses an unknown district.";
                return false;
            }
            if (level.graph.findEdge(from, to) != -1) {
                error = "Two streets join the same districts.";
                return false;
            }
            if (level.graph.addEdge(from, to, s.getInt("cost", 1), s.getInt("capacity", 0)) == -1) {
                error = "A street must join two different districts.";
                return false;
            }
        }
    }

    string source = item.getString("source", "");
    string target = item.getString("target", "");
    if (!source.empty()) {
        level.source = level.graph.findVertex(source);
        if (level.source == -1) {
            error = "Unknown source " + source + ".";
            return false;
        }
    }
    if (!target.empty()) {
        level.target = level.graph.findVertex(target);
        if (level.target == -1) {
            error = "Unknown target " + target + ".";
            return false;
        }
    }

    JsonValue* extra = item.get("extraStreet");
    if (extra != nullptr) {
        level.extraFrom = level.graph.findVertex(extra->getString("from", ""));
        level.extraTo = level.graph.findVertex(extra->getString("to", ""));
        if (level.extraFrom == -1 || level.extraTo == -1 || level.extraFrom == level.extraTo) {
            error = "extraStreet must join two known districts.";
            return false;
        }
    }

    JsonValue* questions = item.get("questions");
    if (questions != nullptr && questions->type == JsonValue::TYPE_ARRAY) {
        for (int i = 0; i < questions->items.size(); i++) {
            const JsonValue& q = *questions->items[i];
            Question question;
            question.text = q.getString("text", "");
            question.vertex = -1;
            question.answer = -1;
            string kind = q.getString("kind", "");
            if (kind == "neighbours") {
                question.kind = QuestionKind::NEIGHBOURS;
                question.vertex = level.graph.findVertex(q.getString("district", ""));
                if (question.vertex == -1) {
                    error = "A neighbours question needs a known district.";
                    return false;
                }
            } else if (kind == "mostStreets") {
                question.kind = QuestionKind::MOST_STREETS;
            } else if (kind == "choice") {
                question.kind = QuestionKind::CHOICE;
                JsonValue* options = q.get("options");
                if (options != nullptr && options->type == JsonValue::TYPE_ARRAY) {
                    for (int k = 0; k < options->items.size(); k++) {
                        question.options.push(options->items[k]->text);
                    }
                }
                question.answer = q.getInt("answer", -1);
                if (question.options.size() < 2 || question.answer < 0 || question.answer >= question.options.size()) {
                    error = "A choice question needs at least two options and a valid answer.";
                    return false;
                }
            } else {
                error = "Unknown question kind \"" + kind + "\".";
                return false;
            }
            if (question.text.empty()) {
                error = "A question has no text.";
                return false;
            }
            level.questions.push(question);
        }
    }
    return true;
}

// Rules each algorithm needs from its graph (PDF section 5.1).
bool LevelManager::checkLevel(const Level& level, string& error) {
    const Graph& g = level.graph;
    int kind = level.kind;
    bool needsDirected = kind == LevelKind::TOPO || kind == LevelKind::MAX_FLOW || kind == LevelKind::BELLMAN_FORD;
    bool needsUndirected = kind == LevelKind::SCOUT || kind == LevelKind::KRUSKAL || kind == LevelKind::PRIM ||
                           kind == LevelKind::BIPARTITE || kind == LevelKind::WEAK_POINTS;
    if (needsDirected && !g.isDirected()) {
        error = "This mission needs one-way streets (\"directed\": true).";
        return false;
    }
    if (needsUndirected && g.isDirected()) {
        error = "This mission needs two-way streets (\"directed\": false).";
        return false;
    }
    bool needsSource = kind == LevelKind::SCOUT || kind == LevelKind::DIJKSTRA || kind == LevelKind::BELLMAN_FORD ||
                       kind == LevelKind::PRIM || kind == LevelKind::MAX_FLOW;
    if (needsSource && level.source == -1) {
        error = "This mission needs a \"source\".";
        return false;
    }
    if ((kind == LevelKind::DIJKSTRA || kind == LevelKind::MAX_FLOW) && (level.target == -1 || level.target == level.source)) {
        error = "This mission needs a \"target\" different from the source.";
        return false;
    }
    if (kind == LevelKind::DIJKSTRA && g.hasNegativeWeight()) {
        error = "Dijkstra missions cannot have negative costs.";
        return false;
    }
    if (kind == LevelKind::MAX_FLOW) {
        for (int e = 0; e < g.edgeCount(); e++) {
            if (g.edge(e).capacity <= 0) {
                error = "Every street in a flow mission needs a capacity above 0.";
                return false;
            }
        }
    }
    if (level.penalty < 0 || level.mistakesAllowed < 1) {
        error = "penalty must be 0 or more and mistakesAllowed at least 1.";
        return false;
    }
    return true;
}

int LevelManager::count() const {
    return levels.size();
}

const Level& LevelManager::level(int index) const {
    return levels[index];
}

int LevelManager::find(const string& id) const {
    for (int i = 0; i < levels.size(); i++) {
        if (levels[i].id == id) {
            return i;
        }
    }
    return -1;
}
