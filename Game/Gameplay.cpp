#include "Gameplay.h"
#include <cmath>
#include "Theme.h"
#include "Art.h"
#include "../Model/Validator.h"

using namespace std;

// ---------------------------------------------------------------- set-up

Gameplay::Gameplay(Game& owner, int index) : Screen(owner), level(owner.levels().level(index)) {
    levelIndex = index;
    // Seeded from the play time so the remarks differ between runs.
    remarkRng.setSeed((unsigned int)(owner.time() * 1000) + (unsigned int)index * 7919 + 1);
    lastRemark = -1;
    renderer.setArea(sf::FloatRect({ 16, 76 }, { 840, 540 }));
    panel.setArea(sf::FloatRect({ 868, 348 }, { 396, 180 }));
    controls.push(Button(16, 642, 170, 56, "STEP >", Button::PRIMARY, B_STEP));
    controls.push(Button(198, 644, 160, 52, "AUTO: OFF", Button::NORMAL, B_AUTO));
    controls.push(Button(370, 644, 130, 52, "RUN", Button::DARK, B_RUN));
    controls.push(Button(512, 644, 150, 52, "RESTART", Button::NORMAL, B_RESTART));
    controls.push(Button(1124, 644, 140, 52, "PAUSE", Button::DARK, B_PAUSE));
    pauseButtons.push(Button(500, 300, 280, 54, "RESUME", Button::PRIMARY, B_RESUME));
    pauseButtons.push(Button(500, 366, 280, 50, "RESTART", Button::NORMAL, B_RESTART));
    pauseButtons.push(Button(500, 428, 280, 50, "EFFECTS: ON", Button::DARK, B_EFFECTS));
    pauseButtons.push(Button(500, 490, 280, 50, "SOUND: ON", Button::DARK, B_SOUND));
    pauseButtons.push(Button(500, 552, 280, 50, "CASE FILES", Button::DANGER, B_FILES));
    restart();
}

void Gameplay::restart() {
    const Graph& graph = level.graph;
    score = ScoreManager();
    phases.clear();
    phase = 0;
    stepIndex = 0;
    kahnPicks.clear();
    log.clear();
    route.clear();
    routeCost = 0;
    optimalCost = 0;
    autoOn = false;
    autoTimer = 0;
    paused = false;
    done = false;
    busted = false;
    reported = false;
    endTimer = 0;
    heatFlash = 0;
    age = 0;
    tab = StatePanel::TAB_LIST;
    effects.setEnabled(game.effects());
    buildPhases();
    if (level.kind == LevelKind::DIJKSTRA) {
        AlgoResult best = GraphAlgorithms::dijkstra(graph, level.source, false);
        optimalCost = best.dist[level.target];
        score.startRoute(optimalCost, level.penalty);
    } else {
        score.startSelection(level.mistakesAllowed, level.penalty);
    }
    scene.reset(graph);
    anim.reset(graph);
    streakGood = 0;
    streakBad = 0;
    remarkWait = 0;
    remarkLeft = 0;
    remarkGood = true;
    resetThief();
    game.audio().setMusicDuck(true);
    say("Mission " + level.id + ": " + level.title + ". " + level.mission);
    startPhase();
}

AlgoResult Gameplay::runAlgo(int algo) const {
    const Graph& graph = level.graph;
    int source = level.source;
    if (source < 0) {
        source = 0;
    }
    if (algo == ALGO_BFS) return GraphAlgorithms::bfs(graph, source);
    if (algo == ALGO_DFS) return GraphAlgorithms::dfs(graph, source);
    if (algo == ALGO_DIJKSTRA) return GraphAlgorithms::dijkstra(graph, source);
    if (algo == ALGO_BELLMAN_FORD) return GraphAlgorithms::bellmanFord(graph, source);
    if (algo == ALGO_KRUSKAL) return GraphAlgorithms::kruskal(graph);
    if (algo == ALGO_PRIM) return GraphAlgorithms::prim(graph, source);
    if (algo == ALGO_KAHN) return GraphAlgorithms::kahn(graph, kahnPicks);
    if (algo == ALGO_BIPARTITE) return GraphAlgorithms::bipartite(graph);
    if (algo == ALGO_BRIDGES) return GraphAlgorithms::bridges(graph);
    return GraphAlgorithms::edmondsKarp(graph, source, level.target);
}

Phase Gameplay::makeAlgo(int algo, const string& title, const string& text, int valueMode, const string& explain) {
    Phase p;
    p.type = Phase::ALGO;
    p.title = title;
    p.text = text;
    p.answer = -1;
    p.algo = algo;
    p.valueMode = valueMode;
    p.explain = explain;
    p.run = runAlgo(algo);
    return p;
}

void Gameplay::buildPhases() {
    const Graph& graph = level.graph;
    int n = graph.vertexCount();
    // Quiz questions from the level file come first (1.1, and the check in 2.2).
    for (int i = 0; i < level.questions.size(); i++) {
        const Question& q = level.questions[i];
        Phase p;
        p.text = q.text;
        p.answer = -1;
        p.algo = -1;
        p.valueMode = StatePanel::VALUES_NONE;
        if (q.kind == QuestionKind::NEIGHBOURS) {
            p.type = Phase::NEIGHBOURS;
            p.title = "NEIGHBOURS";
            const DynArray<Link>& links = graph.links(q.vertex);
            for (int k = 0; k < links.size(); k++) {
                p.answers.push(links[k].to);
            }
            p.answer = q.vertex;
            p.explain = "Right. The adjacency list row of " + graph.vertex(q.vertex).label + " lists exactly these.";
        } else if (q.kind == QuestionKind::MOST_STREETS) {
            p.type = Phase::MOST;
            p.title = "BUSIEST DISTRICT";
            int best = 0;
            for (int v = 0; v < n; v++) {
                if (graph.degree(v) > best) {
                    best = graph.degree(v);
                }
            }
            for (int v = 0; v < n; v++) {
                if (graph.degree(v) == best) {
                    p.answers.push(v);
                }
            }
            p.explain = "Right. Degree = number of streets, the length of the district's list.";
        } else {
            p.type = Phase::CHOICE;
            p.title = "QUESTION";
            p.options = q.options;
            p.answer = q.answer;
            p.explain = "Correct: " + q.options[q.answer] + ".";
        }
        phases.push(p);
    }

    int kind = level.kind;
    if (kind == LevelKind::SCOUT) {
        phases.push(makeAlgo(ALGO_BFS, "BFS SCOUT", "Breadth-first search with a queue.", StatePanel::VALUES_HOPS,
                             "BFS reached every district of this area in rings of distance."));
        phases.push(makeAlgo(ALGO_DFS, "DFS SCOUT", "Depth-first search with a stack.", StatePanel::VALUES_ORDER,
                             "DFS went deep down one street before backing up."));
        int areas = GraphAlgorithms::countComponents(graph, -1, -1);
        Phase count;
        count.type = Phase::CHOICE;
        count.title = "COUNT THE AREAS";
        count.text = "Some districts were never reached. How many separate areas (connected components) does the city have?";
        int top = 4;
        if (areas > top) {
            top = areas;
        }
        for (int i = 1; i <= top; i++) {
            count.options.push(to_string(i));
        }
        count.answer = areas - 1;
        count.algo = -1;
        count.valueMode = StatePanel::VALUES_NONE;
        count.explain = "Yes: " + to_string(areas) + " areas. Running a new search from each unreached district counts them.";
        phases.push(count);
        Phase loop;
        loop.type = Phase::PICK_EDGE;
        loop.title = "FIND A LOOP";
        loop.text = "Click a street that lies on a loop (a cycle). Removing it would not cut anyone off.";
        loop.answer = -1;
        loop.algo = -1;
        loop.valueMode = StatePanel::VALUES_NONE;
        for (int e = 0; e < graph.edgeCount(); e++) {
            if (GraphAlgorithms::countComponents(graph, -1, e) == areas) {
                loop.answers.push(e);
            }
        }
        loop.explain = "Right. DFS finds a loop when it meets a visited district that is not its parent.";
        phases.push(loop);
    } else if (kind == LevelKind::DIJKSTRA) {
        phases.push(makeAlgo(ALGO_DIJKSTRA, "PLAN THE ROUTE", "Dijkstra with a min-heap.", StatePanel::VALUES_DIST,
                             "Every cost is now final. The small numbers are the cheapest costs from the Vault."));
        Phase drive;
        drive.type = Phase::ROUTE;
        drive.title = "DRIVE!";
        drive.text = "Drive the getaway car to the EXIT: click the next district along a street. Each street adds its cost as heat.";
        drive.answer = -1;
        drive.algo = -1;
        drive.valueMode = StatePanel::VALUES_DIST;
        drive.explain = "The car made it to the exit.";
        phases.push(drive);
    } else if (kind == LevelKind::BELLMAN_FORD) {
        phases.push(makeAlgo(ALGO_BELLMAN_FORD, "TOLL TRAP", "Bellman-Ford: relax every street, pass after pass.",
                             StatePanel::VALUES_DIST, "The red loop costs less than nothing, so costs never settle."));
    } else if (kind == LevelKind::KRUSKAL) {
        phases.push(makeAlgo(ALGO_KRUSKAL, "CHEAPEST NETWORK", "Kruskal with Union-Find.", StatePanel::VALUES_SET,
                             "Every district is now in one set: the tree is done."));
    } else if (kind == LevelKind::PRIM) {
        phases.push(makeAlgo(ALGO_PRIM, "GROW THE GRID", "Prim with a min-heap of streets.", StatePanel::VALUES_NONE,
                             "The tree now reaches every district."));
    } else if (kind == LevelKind::TOPO) {
        phases.push(makeAlgo(ALGO_KAHN, "SCHEDULE", "Kahn's algorithm: in-degree counting.", StatePanel::VALUES_BLOCKERS,
                             "Every job is scheduled and no arrow points backwards."));
    }
    if (kind == LevelKind::TOPO && level.extraFrom != -1 && level.extraTo != -1) {
        // Optional twist: one more demand (extraStreet in the level file). Does an order still exist?
        Graph bigger = graph;
        bigger.addEdge(level.extraFrom, level.extraTo, 1, 1);
        AlgoResult check = GraphAlgorithms::kahn(bigger, DynArray<int>(), false);
        Phase twist;
        twist.type = Phase::CHOICE;
        twist.title = "NEW DEMAND";
        twist.text = "The crew now says '" + graph.vertex(level.extraFrom).name + "' must come before '" +
                     graph.vertex(level.extraTo).name + "'. Can every job still be put in order?";
        twist.options.push("Yes, still possible");
        twist.options.push("No, it makes a loop");
        twist.answer = 0;
        twist.explain = "Yes: Kahn still schedules every job.";
        if (check.order.size() < n) {
            twist.answer = 1;
            twist.explain = "Right: the new arrow closes a loop. Kahn gets stuck with jobs that are never free.";
        }
        twist.algo = -1;
        twist.valueMode = StatePanel::VALUES_NONE;
        phases.push(twist);
    }
    if (kind == LevelKind::BIPARTITE) {
        phases.push(makeAlgo(ALGO_BIPARTITE, "SPLIT THE CREW", "BFS two-colouring.", StatePanel::VALUES_CREW,
                             "An odd loop of rivals means two vans can never work."));
    } else if (kind == LevelKind::WEAK_POINTS) {
        phases.push(makeAlgo(ALGO_BRIDGES, "FIND WEAK POINTS", "DFS with discovery time and low-link (shown disc/low).",
                             StatePanel::VALUES_LOWLINK, "Now you know every district's disc and low values."));
        AlgoResult run = phases.back().run;
        Phase pick;
        pick.type = Phase::SELECT;
        pick.title = "MARK THE WEAK POINTS";
        pick.text = "Click every weak district and every bridge street, then press SUBMIT. Street u-v is a bridge if low[v] > disc[u].";
        pick.answers = run.vertices;
        pick.answerEdges = run.edges;
        pick.answer = -1;
        pick.algo = -1;
        pick.valueMode = StatePanel::VALUES_LOWLINK;
        pick.explain = "Exactly right: cut any of these and the city splits.";
        phases.push(pick);
    } else if (kind == LevelKind::MAX_FLOW) {
        phases.push(makeAlgo(ALGO_FLOW, "MOVE THE LOOT", "Edmonds-Karp: BFS for the shortest route with space left.",
                             StatePanel::VALUES_NONE, "No route with space is left: the flow is maximal."));
    }
}

void Gameplay::startPhase() {
    stepIndex = 0;
    autoTimer = 0;
    pickV.clear();
    pickV.resize(level.graph.vertexCount(), false);
    pickE.clear();
    pickE.resize(level.graph.edgeCount(), false);
    const Phase& p = phases[phase];
    if (p.type == Phase::ROUTE) {
        route.clear();
        route.push(level.source);
        routeCost = 0;
    }
    game.audio().play(AudioManager::RADIO);
    if (p.type == Phase::ALGO) {
        say(p.title + ": " + p.text);
        say(p.run.steps[0].note);
    } else {
        say(p.text);
    }
    layoutAnswers();
}

void Gameplay::nextPhase() {
    if (!phases[phase].explain.empty()) {
        say(phases[phase].explain);
    }
    phase++;
    if (phase >= phases.size()) {
        phase = phases.size() - 1;
        finish(false);
        return;
    }
    startPhase();
}

void Gameplay::say(const string& line) {
    if (line.empty()) {
        return;
    }
    log.push(line);
    if (log.size() > 40) {
        log.removeAt(0);
    }
}

const AlgoStep* Gameplay::currentStep() const {
    const Phase& p = phases[phase];
    if (p.type == Phase::ALGO) {
        return &p.run.steps[stepIndex];
    }
    return nullptr;
}

int Gameplay::currentAsk() const {
    const AlgoStep* step = currentStep();
    if (step == nullptr || done) {
        return Ask::NONE;
    }
    return step->ask;
}

bool Gameplay::atLastStep() const {
    const Phase& p = phases[phase];
    return p.type == Phase::ALGO && stepIndex >= p.run.steps.size() - 1;
}

void Gameplay::layoutAnswers() {
    answers.clear();
    if (done) {
        return;
    }
    const Phase& p = phases[phase];
    float left = 884;
    float bottom = 76 + 260 - 14;
    if (p.type == Phase::CHOICE) {
        int rows = (p.options.size() + 1) / 2;
        for (int i = 0; i < p.options.size(); i++) {
            float x = left + (i % 2) * 186.0f;
            float y = bottom - rows * 46.0f + (i / 2) * 46.0f;
            answers.push(Button(x, y, 176, 40, p.options[i], Button::NORMAL, B_ANSWER + i));
        }
    } else if (p.type == Phase::NEIGHBOURS || p.type == Phase::SELECT) {
        answers.push(Button(left, bottom - 46, 200, 42, "SUBMIT", Button::PRIMARY, B_SUBMIT));
    } else if (p.type == Phase::ALGO) {
        int ask = currentAsk();
        if (ask == Ask::ACCEPT_SKIP) {
            answers.push(Button(left, bottom - 46, 176, 42, "BUILD IT", Button::NORMAL, B_ANSWER + 1));
            answers.push(Button(left + 186, bottom - 46, 176, 42, "SKIP IT", Button::NORMAL, B_ANSWER + 0));
        } else if (ask == Ask::GROUP) {
            answers.push(Button(left, bottom - 46, 176, 42, "VAN A", Button::NORMAL, B_ANSWER + 0));
            answers.push(Button(left + 186, bottom - 46, 176, 42, "VAN B", Button::NORMAL, B_ANSWER + 1));
        }
    }
}

// ---------------------------------------------------------------- actions

void Gameplay::stepForward() {
    if (done || paused) {
        return;
    }
    const Phase& p = phases[phase];
    if (p.type != Phase::ALGO) {
        say("This part needs your answer: " + p.text);
        return;
    }
    if (currentAsk() != Ask::NONE) {
        say("The crew is waiting for your answer: " + p.run.steps[stepIndex].question);
        return;
    }
    if (atLastStep()) {
        nextPhase();
        return;
    }
    stepIndex++;
    game.audio().play(AudioManager::STEP);
    const AlgoStep& step = phases[phase].run.steps[stepIndex];
    if (step.ask != Ask::NONE) {
        say(step.question);
    } else {
        say(step.note);
    }
    layoutAnswers();
}

void Gameplay::solvePhase() {
    if (done || paused) {
        return;
    }
    score.markAssisted();
    Phase& p = phases[phase];
    say("RUN: the crew solved this part for you. This mission can earn at most 1 star.");
    if (p.type == Phase::ALGO) {
        stepIndex = p.run.steps.size() - 1;
        say(p.run.steps[stepIndex].note);
        layoutAnswers();
        return;
    }
    if (p.type == Phase::CHOICE) {
        say("Answer: " + p.options[p.answer]);
    } else if (p.type == Phase::NEIGHBOURS || p.type == Phase::SELECT || p.type == Phase::MOST || p.type == Phase::PICK_EDGE) {
        say("Answer: " + vertexList(p.answers) + " " + edgeList(p.answerEdges));
    } else if (p.type == Phase::ROUTE) {
        // Drive the rest of the cheapest route from where the car is now.
        AlgoResult best = GraphAlgorithms::dijkstra(level.graph, route.back(), false);
        DynArray<int> path = GraphAlgorithms::pathTo(best, level.target);
        for (int i = 1; i < path.size(); i++) {
            int e = level.graph.findEdge(path[i - 1], path[i]);
            route.push(path[i]);
            routeCost += level.graph.edge(e).weight;
            score.addTravel(level.graph.edge(e).weight);
        }
        if (score.exhausted()) {
            finish(true);
            return;
        }
    }
    nextPhase();
}

void Gameplay::correct(const string& line) {
    say(line);
    streak(true);
    game.audio().play(AudioManager::GOOD);
    effects.sparks(lastMouse, Theme::accepted(), 10);
    effects.floatText("GOOD", lastMouse + sf::Vector2f(0, -30), Theme::accepted(), 26);
}

void Gameplay::wrong(const string& line) {
    score.addMistake();
    say("WRONG: " + line);
    game.audio().play(AudioManager::WRONG);
    effects.shake(9, 0.22f);
    effects.flash(Theme::rejected(), 0.3f);
    effects.floatText("+" + to_string(level.penalty) + " HEAT", lastMouse + sf::Vector2f(0, -30), Theme::rejected(), 30);
    heatFlash = 1;
    if (score.exhausted()) {
        finish(true);
        return;
    }
    streak(false);
}

void Gameplay::clickVertex(int v) {
    Phase& p = phases[phase];
    const Graph& graph = level.graph;
    if (p.type == Phase::ALGO) {
        if (currentAsk() != Ask::PICK_VERTEX) {
            return;
        }
        const AlgoStep& step = p.run.steps[stepIndex];
        if (!step.answers.contains(v)) {
            string hint = "the gold chip in the state panel";
            if (step.listName.empty()) {
                hint = "the question";
            }
            wrong(graph.vertex(v).name + " is not the answer. Look at " + hint + ".");
            return;
        }
        if (p.algo == ALGO_KAHN) {
            kahnPicks.push(v);
            p.run = runAlgo(ALGO_KAHN);
        }
        correct(graph.vertex(v).name + ". Correct.");
        stepIndex++;
        say(p.run.steps[stepIndex].note);
        layoutAnswers();
    } else if (p.type == Phase::MOST) {
        if (p.answers.contains(v)) {
            correct(graph.vertex(v).name + " has " + to_string(graph.degree(v)) + " streets.");
            nextPhase();
        } else {
            wrong(graph.vertex(v).name + " has only " + to_string(graph.degree(v)) + " streets.");
        }
    } else if (p.type == Phase::NEIGHBOURS || p.type == Phase::SELECT) {
        pickV[v] = !pickV[v];
    } else if (p.type == Phase::ROUTE) {
        int here = route.back();
        int e = graph.findEdge(here, v);
        if (e == -1) {
            effects.floatText("NO STREET", lastMouse + sf::Vector2f(0, -30), Theme::muted(), 22);
            return;
        }
        int cost = graph.edge(e).weight;
        route.push(v);
        routeCost += cost;
        score.addTravel(cost);
        game.audio().play(AudioManager::STEP, 0.8f);
        effects.floatText("+" + to_string(cost) + " HEAT", lastMouse + sf::Vector2f(0, -30), Theme::yellow(), 26);
        say("Drove " + graph.vertex(here).label + " > " + graph.vertex(v).label + " (cost " + to_string(cost) +
            "). Route cost " + to_string(routeCost) + ".");
        if (score.exhausted()) {
            finish(true);
            return;
        }
        if (v == level.target) {
            correct("Made it to the exit with route cost " + to_string(routeCost) + ".");
            nextPhase();
        }
    }
}

void Gameplay::clickEdge(int e) {
    Phase& p = phases[phase];
    string name = StatePanel::edgeName(level.graph, e);
    if (p.type == Phase::ALGO) {
        if (currentAsk() != Ask::PICK_EDGE) {
            return;
        }
        const AlgoStep& step = p.run.steps[stepIndex];
        if (!step.answers.contains(e)) {
            wrong("Street " + name + " is not the answer.");
            return;
        }
        correct("Street " + name + ". Correct.");
        stepIndex++;
        say(p.run.steps[stepIndex].note);
        layoutAnswers();
    } else if (p.type == Phase::PICK_EDGE) {
        if (p.answers.contains(e)) {
            correct("Street " + name + " is on a loop.");
            nextPhase();
        } else {
            wrong("Removing " + name + " would cut districts off, so it is not on a loop.");
        }
    } else if (p.type == Phase::SELECT) {
        pickE[e] = !pickE[e];
    }
}

void Gameplay::answerValue(int value) {
    Phase& p = phases[phase];
    if (p.type == Phase::CHOICE) {
        if (value == p.answer) {
            correct("Correct: " + p.options[value] + ".");
            nextPhase();
        } else {
            wrong("Not " + p.options[value] + ".");
        }
        return;
    }
    int ask = currentAsk();
    if (ask != Ask::ACCEPT_SKIP && ask != Ask::GROUP) {
        return;
    }
    const AlgoStep& step = p.run.steps[stepIndex];
    if (step.answers.contains(value)) {
        correct("Correct.");
        stepIndex++;
        say(p.run.steps[stepIndex].note);
        layoutAnswers();
    } else if (ask == Ask::ACCEPT_SKIP && value == 1) {
        wrong("Building it would close a loop: both ends are already in the same set.");
    } else if (ask == Ask::ACCEPT_SKIP) {
        wrong("That street joins two different sets, so the tree needs it.");
    } else {
        wrong("Rivals must ride in different vans.");
    }
}

void Gameplay::submit() {
    Phase& p = phases[phase];
    if (p.type != Phase::NEIGHBOURS && p.type != Phase::SELECT) {
        return;
    }
    int missing = 0;
    int extra = 0;
    for (int v = 0; v < pickV.size(); v++) {
        bool wanted = p.answers.contains(v);
        if (wanted && !pickV[v]) missing++;
        if (!wanted && pickV[v]) extra++;
    }
    for (int e = 0; e < pickE.size(); e++) {
        bool wanted = p.answerEdges.contains(e);
        if (wanted && !pickE[e]) missing++;
        if (!wanted && pickE[e]) extra++;
    }
    if (missing == 0 && extra == 0) {
        correct("All correct.");
        nextPhase();
    } else {
        wrong(to_string(missing) + " missing and " + to_string(extra) + " wrong picks.");
    }
}

void Gameplay::finish(bool caught) {
    if (done) {
        return;
    }
    done = true;
    busted = caught;
    autoOn = false;
    endTimer = 1.1f;
    answers.clear();
    if (caught) {
        say("BUSTED. Heat went over capacity. Units are moving in.");
        game.audio().play(AudioManager::RADIO);
        game.audio().play(AudioManager::SIREN);
        effects.shake(12, 0.5f);
        effects.flash(Theme::siren(), 0.6f);
    } else {
        say("MISSION COMPLETE.");
        game.audio().play(AudioManager::WIN);
        effects.sparks({ 436, 346 }, Theme::yellow(), 24);
        effects.floatText("MISSION COMPLETE", { 436, 346 }, Theme::yellow(), 48);
    }
}

void Gameplay::makeMistakeForTest() {
    lastMouse = { 436, 346 };
    wrong("Self test mistake.");
}

bool Gameplay::autoAction() {
    if (done) {
        return false;
    }
    Phase& p = phases[phase];
    // Pretend the mouse is in the middle of the map, so feedback words appear there.
    lastMouse = { 436, 346 };
    if (p.type == Phase::ALGO) {
        int ask = currentAsk();
        const AlgoStep& step = p.run.steps[stepIndex];
        if (ask == Ask::NONE) {
            stepForward();
        } else if (ask == Ask::PICK_VERTEX) {
            clickVertex(step.answers[0]);
        } else if (ask == Ask::PICK_EDGE) {
            clickEdge(step.answers[0]);
        } else {
            answerValue(step.answers[0]);
        }
    } else if (p.type == Phase::CHOICE) {
        answerValue(p.answer);
    } else if (p.type == Phase::NEIGHBOURS || p.type == Phase::SELECT) {
        for (int i = 0; i < p.answers.size(); i++) {
            pickV[p.answers[i]] = true;
        }
        for (int i = 0; i < p.answerEdges.size(); i++) {
            pickE[p.answerEdges[i]] = true;
        }
        submit();
    } else if (p.type == Phase::MOST) {
        clickVertex(p.answers[0]);
    } else if (p.type == Phase::PICK_EDGE) {
        clickEdge(p.answers[0]);
    } else if (p.type == Phase::ROUTE) {
        AlgoResult best = GraphAlgorithms::dijkstra(level.graph, route.back(), false);
        DynArray<int> path = GraphAlgorithms::pathTo(best, level.target);
        clickVertex(path[1]);
    }
    return !done;
}

// ---------------------------------------------------------------- result

string Gameplay::vertexList(const DynArray<int>& ids) const {
    string text;
    for (int i = 0; i < ids.size(); i++) {
        if (i > 0) {
            text += ", ";
        }
        text += level.graph.vertex(ids[i]).label;
    }
    return text;
}

string Gameplay::edgeList(const DynArray<int>& ids) const {
    string text;
    for (int i = 0; i < ids.size(); i++) {
        if (i > 0) {
            text += ", ";
        }
        text += StatePanel::edgeName(level.graph, ids[i]);
    }
    return text;
}

Outcome Gameplay::outcome() const {
    const Graph& graph = level.graph;
    Outcome o;
    o.level = levelIndex;
    o.busted = busted;
    o.heat = score.heat();
    o.capacity = score.capacity();
    o.mistakes = score.mistakes();
    o.assisted = score.assisted();
    bool valid = true;
    int cost = 0;
    string reason;
    // The algorithm phase of this mission, if any (the last one, for 1.2 that is DFS).
    const Phase* algo = nullptr;
    for (int i = 0; i < phases.size(); i++) {
        if (phases[i].type == Phase::ALGO) {
            algo = &phases[i];
        }
    }
    int kind = level.kind;
    string mistakesText = " with " + to_string(score.mistakes()) + " mistakes.";
    if (kind == LevelKind::MAP) {
        for (int i = 0; i < phases.size(); i++) {
            const Phase& p = phases[i];
            if (i > 0) {
                o.reference += "  ";
            }
            if (p.type == Phase::NEIGHBOURS) {
                o.reference += "Next to " + graph.vertex(p.answer).label + ": " + vertexList(p.answers) + ".";
            } else if (p.type == Phase::MOST) {
                o.reference += "Most streets: " + vertexList(p.answers) + " (" + to_string(graph.degree(p.answers[0])) + ").";
            } else {
                o.reference += "Q" + to_string(i + 1) + ": " + p.options[p.answer] + ".";
            }
        }
        o.yours = "Answered all " + to_string(phases.size()) + " questions" + mistakesText;
        o.explain = "An adjacency list keeps only real neighbours (O(V + E) memory). A matrix answers 'is there a street?' "
                    "in O(1) but needs V x V cells. An edge list of (from, to, cost) is what Kruskal sorts.";
        o.check = "Answers were checked against the graph itself: its degrees, adjacency list and matrix.";
    } else if (kind == LevelKind::SCOUT) {
        AlgoResult bfs = phases[phases.size() - 4].run;
        AlgoResult dfs = phases[phases.size() - 3].run;
        int areas = GraphAlgorithms::countComponents(graph, -1, -1);
        AlgoResult cycle = GraphAlgorithms::undirectedCycle(graph, false);
        o.reference = "BFS order: " + vertexList(bfs.order) + ". DFS order: " + vertexList(dfs.order) + ". Areas: " +
                      to_string(areas) + ". Loop: " + edgeList(cycle.edges) + ".";
        o.yours = "Followed BFS and DFS step by step, counted " + to_string(areas) + " areas and found a loop street" +
                  mistakesText;
        o.explain = "BFS takes the oldest district from a FIFO queue, so it spreads in rings of distance. DFS takes the newest "
                    "from a LIFO stack, so it dives deep first. A street is on a loop if removing it splits nothing.";
        string reason2;
        bool a = Validator::traversal(graph, level.source, bfs, reason);
        bool b = Validator::traversal(graph, level.source, dfs, reason2);
        valid = a && b;
        if (valid) {
            o.check = "PASS: both orders visit every reachable district exactly once along real streets.";
        } else {
            o.check = "FAIL: " + reason + " " + reason2;
        }
    } else if (kind == LevelKind::DIJKSTRA) {
        DynArray<int> best = GraphAlgorithms::pathTo(algo->run, level.target);
        o.reference = "Cheapest route: " + vertexList(best) + ", cost " + to_string(optimalCost) + ". Heat capacity = ceil(1.5 x " +
                      to_string(optimalCost) + ") + 2 = " + to_string(score.capacity()) + ".";
        o.yours = "Your route: " + vertexList(route) + ", cost " + to_string(routeCost) + mistakesText;
        o.explain = "Dijkstra always settles the unsettled district with the smallest cost (top of the min-heap). With no "
                    "negative streets a settled cost can never drop again, so it is final.";
        string reason2;
        bool a = !route.empty() && route.back() == level.target && Validator::route(graph, route, cost, reason);
        bool b = Validator::shortestPaths(graph, level.source, algo->run, reason2);
        valid = a && b;
        if (valid) {
            o.check = "PASS: your route uses real streets and costs " + to_string(cost) +
                      "; every Dijkstra distance adds up and no street can lower one.";
        } else {
            o.check = "FAIL: " + reason + " " + reason2;
        }
    } else if (kind == LevelKind::BELLMAN_FORD) {
        int total = 0;
        DynArray<int> loop = algo->run.vertices;
        valid = Validator::negativeCycle(graph, loop, total, reason);
        DynArray<int> shown = loop;
        if (!loop.empty()) {
            shown.push(loop[0]);
        }
        o.reference = "Negative loop: " + vertexList(shown) + " with total cost " + to_string(total) +
                      ". Going round it again always lowers the cost, so no cheapest route exists.";
        o.yours = "Chose Bellman-Ford and found the street that could still lower a cost" + mistakesText;
        o.explain = "Bellman-Ford relaxes every street V - 1 times. If one more pass can still lower a cost, a negative cycle "
                    "is reachable. Dijkstra would settle districts too early and report wrong costs.";
        if (valid) {
            o.check = "PASS: each step of the loop is a real one-way street and the loop costs " + to_string(total) + ".";
        } else {
            o.check = "FAIL: " + reason;
        }
    } else if (kind == LevelKind::KRUSKAL || kind == LevelKind::PRIM) {
        o.reference = "Tree streets: " + edgeList(algo->run.edges) + ". Total cost " + to_string(algo->run.total) + ".";
        o.yours = "Built " + to_string(algo->run.edges.size()) + " streets for a total of " + to_string(algo->run.total) +
                  mistakesText;
        if (kind == LevelKind::KRUSKAL) {
            o.explain = "Kruskal sorts the streets by cost and builds each one that joins two different sets (Union-Find). "
                        "A street inside one set would close a loop, so it is skipped.";
        } else {
            o.explain = "Prim grows one tree from " + graph.vertex(level.source).name + ", always adding the cheapest street "
                        "that leaves the tree (top of the min-heap).";
        }
        valid = Validator::spanningTree(graph, algo->run.edges, algo->run.total, reason);
        if (valid) {
            o.check = "PASS: V - 1 streets, connected, no loop, total " + to_string(algo->run.total) + ".";
        } else {
            o.check = "FAIL: " + reason;
        }
    } else if (kind == LevelKind::TOPO) {
        AlgoResult plain = GraphAlgorithms::kahn(graph, DynArray<int>(), false);
        o.yours = "Your order: " + vertexList(algo->run.order) + mistakesText;
        o.reference = "Any order where every arrow points forward is right. Kahn's default order: " + vertexList(plain.order) +
                      ". " + phases[phases.size() - 1].explain;
        o.explain = "Kahn's algorithm keeps taking a job with no blockers left (in-degree 0) and lowers the count of the jobs "
                    "it unblocks. If jobs remain but none is free, there is a loop and no order exists.";
        valid = Validator::topologicalOrder(graph, algo->run.order, reason);
        if (valid) {
            o.check = "PASS: every job appears once and every arrow goes forward in your order.";
        } else {
            o.check = "FAIL: " + reason;
        }
    } else if (kind == LevelKind::BIPARTITE) {
        int bad = algo->run.badEdge;
        string badName = "none";
        if (bad != -1) {
            badName = StatePanel::edgeName(graph, bad);
        }
        o.reference = "No two-van split exists. Conflict street: " + badName + ", which closes an odd loop of rivals.";
        o.yours = "Assigned the vans step by step and found the conflict street" + mistakesText;
        o.explain = "BFS gives each newly reached person the other van from the one who reached them. A street whose ends share "
                    "a van closes an odd loop, and an odd loop can never be split into two groups.";
        valid = Validator::bipartiteConflict(graph, algo->run.group, bad, reason);
        if (valid) {
            o.check = "PASS: both ends of " + badName + " are in the same van, so no two-colouring exists.";
        } else {
            o.check = "FAIL: " + reason;
        }
    } else if (kind == LevelKind::WEAK_POINTS) {
        o.reference = "Weak districts: " + vertexList(algo->run.vertices) + ". Bridges: " + edgeList(algo->run.edges) + ".";
        o.yours = "Marked every weak district and bridge" + mistakesText;
        o.explain = "DFS gives each district a discovery time and a low-link. Street u-v is a bridge when low[v] > disc[u]. "
                    "District u is weak when a child has low >= disc[u], or it is a root with two or more children.";
        valid = Validator::weakPoints(graph, algo->run.edges, algo->run.vertices, reason);
        if (valid) {
            o.check = "PASS: removing each one raises the number of areas, and removing anything else does not.";
        } else {
            o.check = "FAIL: " + reason;
        }
    } else {
        o.reference = "Max flow " + to_string(algo->run.total) + " = min cut " + to_string(algo->run.cutCapacity) +
                      " (cut streets: " + edgeList(algo->run.edges) + ").";
        o.yours = "Found every bottleneck and moved " + to_string(algo->run.total) + " units" + mistakesText;
        o.explain = "Edmonds-Karp pushes flow along the shortest route that still has space (BFS) until none is left. "
                    "The districts still reachable form a cut whose capacity equals the flow, so the flow is maximal.";
        valid = Validator::maxFlow(graph, level.source, level.target, algo->run.flow, algo->run.total, algo->run.vertices, reason);
        if (valid) {
            o.check = "PASS: capacities hold, flow in = flow out at every district, and flow = cut capacity.";
        } else {
            o.check = "FAIL: " + reason;
        }
    }

    o.success = !busted && valid;
    o.stars = score.stars(o.success, cost);
    if (busted) {
        o.headline = "BUSTED!";
        o.yours = "Heat reached " + to_string(score.heat()) + " / " + to_string(score.capacity()) + ". The crew was caught.";
        o.check = "Not checked: the mission ended before your answer was finished.";
    } else if (!valid) {
        o.headline = "JOB FAILED";
    } else if (o.stars == 3) {
        o.headline = "PERFECT HEIST";
    } else {
        o.headline = "CLEAN ESCAPE";
    }
    return o;
}

// ---------------------------------------------------------------- frame

void Gameplay::handle(const sf::Event& event, sf::Vector2f mouse) {
    lastMouse = mouse;
    const sf::Event::KeyPressed* key = event.getIf<sf::Event::KeyPressed>();
    if (key != nullptr) {
        if (key->code == sf::Keyboard::Key::Escape && !done) {
            paused = !paused;
        }
        if (paused || done) {
            return;
        }
        if (key->code == sf::Keyboard::Key::Space) {
            stepForward();
        } else if (key->code == sf::Keyboard::Key::A) {
            autoOn = !autoOn;
        } else if (key->code == sf::Keyboard::Key::R) {
            restart();
        } else if (key->code == sf::Keyboard::Key::Enter) {
            submit();
        }
        return;
    }
    const sf::Event::MouseButtonPressed* press = event.getIf<sf::Event::MouseButtonPressed>();
    if (press == nullptr || press->button != sf::Mouse::Button::Left) {
        return;
    }
    int id = -1;
    if (paused) {
        for (int i = 0; i < pauseButtons.size(); i++) {
            if (pauseButtons[i].contains(mouse)) {
                pauseButtons[i].press = 1;
                id = pauseButtons[i].id;
            }
        }
    } else if (!done) {
        for (int i = 0; i < controls.size(); i++) {
            if (controls[i].enabled && controls[i].contains(mouse)) {
                controls[i].press = 1;
                id = controls[i].id;
            }
        }
        for (int i = 0; i < answers.size(); i++) {
            if (answers[i].contains(mouse)) {
                answers[i].press = 1;
                id = answers[i].id;
            }
        }
    }
    if (id != -1) {
        game.audio().play(AudioManager::CLICK);
    }
    if (id == B_STEP) {
        stepForward();
    } else if (id == B_AUTO) {
        autoOn = !autoOn;
        autoTimer = 0;
    } else if (id == B_RUN) {
        solvePhase();
    } else if (id == B_RESTART) {
        restart();
    } else if (id == B_PAUSE) {
        paused = true;
    } else if (id == B_RESUME) {
        paused = false;
    } else if (id == B_FILES) {
        game.showCampaign();
    } else if (id == B_SOUND) {
        game.audio().setMuted(!game.audio().muted());
        game.saveSettings();
    } else if (id == B_EFFECTS) {
        game.setEffects(!game.effects());
        effects.setEnabled(game.effects());
    } else if (id == B_SUBMIT) {
        submit();
    } else if (id >= B_ANSWER && id < B_SUBMIT) {
        answerValue(id - B_ANSWER);
    }
    if (id != -1 || paused || done) {
        return;
    }
    if (level.kind == LevelKind::MAP) {
        int clickedTab = panel.tabAt(mouse);
        if (clickedTab != -1) {
            tab = clickedTab;
            return;
        }
    }
    if (renderer.area().contains(mouse)) {
        int v = renderer.vertexAt(level.graph, mouse);
        if (v != -1) {
            clickVertex(v);
            return;
        }
        int e = renderer.edgeAt(level.graph, mouse);
        if (e != -1) {
            clickEdge(e);
        }
    }
}

void Gameplay::buildScene() {
    const Graph& graph = level.graph;
    scene.reset(graph);
    const Phase& p = phases[phase];
    int kind = level.kind;
    scene.showCost = kind != LevelKind::SCOUT && kind != LevelKind::TOPO && kind != LevelKind::BIPARTITE &&
                     kind != LevelKind::WEAK_POINTS && kind != LevelKind::MAX_FLOW;
    if (kind == LevelKind::SCOUT || kind == LevelKind::DIJKSTRA || kind == LevelKind::BELLMAN_FORD || kind == LevelKind::PRIM ||
        kind == LevelKind::MAX_FLOW) {
        scene.source = level.source;
    }
    scene.target = level.target;

    // The step to show: the current one, or the last step of the latest algorithm phase.
    const AlgoStep* step = nullptr;
    int mode = p.valueMode;
    if (p.type == Phase::ALGO) {
        step = &p.run.steps[stepIndex];
    } else {
        for (int i = phase - 1; i >= 0; i--) {
            if (phases[i].type == Phase::ALGO) {
                step = &phases[i].run.steps.back();
                break;
            }
        }
    }
    if (step != nullptr && p.type != Phase::PICK_EDGE) {
        for (int v = 0; v < graph.vertexCount(); v++) {
            scene.vertexMark[v] = step->vertexMark[v];
            int value2 = 0;
            if (v < step->value2.size()) {
                value2 = step->value2[v];
            }
            scene.badge[v] = StatePanel::valueText(mode, step->value[v], value2);
        }
        for (int e = 0; e < graph.edgeCount(); e++) {
            scene.edgeMark[e] = step->edgeMark[e];
        }
        if (p.type == Phase::ALGO) {
            scene.focusVertex = step->focusVertex;
            scene.focusEdge = step->focusEdge;
        }
        if (kind == LevelKind::MAX_FLOW) {
            for (int e = 0; e < graph.edgeCount(); e++) {
                scene.edgeText[e] = to_string(step->edgeValue[e]) + "/" + to_string(graph.edge(e).capacity);
            }
        }
    }
    if (p.type == Phase::SELECT || p.type == Phase::ROUTE) {
        // Hide the answer marks: only the values stay as clues.
        for (int v = 0; v < graph.vertexCount(); v++) {
            scene.vertexMark[v] = Mark::UNSEEN;
        }
        for (int e = 0; e < graph.edgeCount(); e++) {
            scene.edgeMark[e] = Mark::UNSEEN;
        }
    }
    if (p.type == Phase::ROUTE) {
        for (int i = 0; i < route.size(); i++) {
            scene.vertexMark[route[i]] = Mark::DONE;
            if (i > 0) {
                scene.edgeMark[graph.findEdge(route[i - 1], route[i])] = Mark::ACCEPTED;
            }
        }
        scene.vertexMark[route.back()] = Mark::CURRENT;
        scene.car = route.back();
    }
    if (p.type == Phase::NEIGHBOURS) {
        scene.focusVertex = p.answer;
        scene.vertexMark[p.answer] = Mark::CURRENT;
    }
    for (int v = 0; v < graph.vertexCount(); v++) {
        scene.picked[v] = pickV[v];
    }
    for (int e = 0; e < graph.edgeCount(); e++) {
        scene.edgePicked[e] = pickE[e];
    }

    // Hover only what can be clicked right now.
    if (done || paused || !renderer.area().contains(lastMouse)) {
        return;
    }
    int ask = currentAsk();
    bool vertices = ask == Ask::PICK_VERTEX || p.type == Phase::MOST || p.type == Phase::NEIGHBOURS ||
                    p.type == Phase::SELECT || p.type == Phase::ROUTE;
    bool edges = ask == Ask::PICK_EDGE || p.type == Phase::PICK_EDGE || p.type == Phase::SELECT;
    int v = renderer.vertexAt(graph, lastMouse);
    if (vertices && v != -1) {
        scene.hoverVertex = v;
    } else if (edges) {
        scene.hoverEdge = renderer.edgeAt(graph, lastMouse);
    }
}

void Gameplay::update(float dt, sf::Vector2f mouse) {
    age += dt;
    lastMouse = mouse;
    effects.update(dt);
    heatFlash -= dt * 2;
    if (heatFlash < 0) {
        heatFlash = 0;
    }
    if (done) {
        endTimer -= dt;
        if (endTimer <= 0 && !reported) {
            reported = true;
            game.showResult(outcome());
        }
    }
    if (autoOn && !done && !paused && phases[phase].type == Phase::ALGO && currentAsk() == Ask::NONE) {
        autoTimer += dt;
        if (autoTimer >= 0.9f) {
            autoTimer = 0;
            stepForward();
        }
    } else {
        autoTimer = 0;
    }

    const Phase& p = phases[phase];
    controls[0].enabled = p.type == Phase::ALGO && currentAsk() == Ask::NONE;
    if (atLastStep()) {
        controls[0].label = "CONTINUE >";
    } else {
        controls[0].label = "STEP >";
    }
    controls[1].enabled = p.type == Phase::ALGO;
    if (autoOn) {
        controls[1].label = "AUTO: ON";
    } else {
        controls[1].label = "AUTO: OFF";
    }
    if (game.audio().muted()) {
        pauseButtons[3].label = "SOUND: OFF";
    } else {
        pauseButtons[3].label = "SOUND: ON";
    }
    if (game.effects()) {
        pauseButtons[2].label = "EFFECTS: ON";
    } else {
        pauseButtons[2].label = "EFFECTS: OFF";
    }
    for (int i = 0; i < controls.size(); i++) {
        controls[i].update(mouse, dt);
    }
    for (int i = 0; i < answers.size(); i++) {
        answers[i].update(mouse, dt);
    }
    for (int i = 0; i < pauseButtons.size(); i++) {
        pauseButtons[i].update(mouse, dt);
    }
    buildScene();
    anim.update(dt, scene, game.effects());
    updateThief(dt);
    remarkWait -= dt;
    if (remarkLeft > 0) {
        remarkLeft -= dt;
    }
}

void Gameplay::drawHud(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    Ui::rect(target, sf::FloatRect({ 0, 0 }, { (float)Theme::WIDTH, 64 }), Theme::ink(), Theme::ink(), 0);
    Ui::rect(target, sf::FloatRect({ 0, 62 }, { (float)Theme::WIDTH, 3 }), Theme::yellow(), Theme::yellow(), 0);
    Ui::comicText(target, res.display(), level.id, 34, 18, 8, Theme::yellow(), Ui::LEFT, 3, 3);
    Ui::text(target, res.display(), level.title, 24, 82, 6, Theme::white(), Ui::LEFT);
    Ui::text(target, res.body(), level.act, 15, 84, 36, Theme::muted(), Ui::LEFT);

    // Progress dots: one per part of the mission.
    float x = 430;
    for (int i = 0; i < phases.size(); i++) {
        sf::Color fill = Theme::unseen();
        if (i < phase || (done && !busted)) {
            fill = Theme::accepted();
        } else if (i == phase) {
            fill = Theme::current();
        }
        Ui::circle(target, { x + i * 30.0f, 32 }, 10, fill, Theme::white(), 2);
        Ui::text(target, res.display(), to_string(i + 1), 13, x + i * 30.0f, 22, Theme::ink(), Ui::CENTER);
    }

    string mistakes = "MISTAKES " + to_string(score.mistakes());
    if (!score.isRoute()) {
        mistakes += " / " + to_string(level.mistakesAllowed);
    }
    Ui::text(target, res.display(), mistakes, 20, 830, 18, Theme::text(), Ui::RIGHT);
    Ui::text(target, res.display(), "HEAT", 20, 852, 18, Theme::siren(), Ui::LEFT);
    Ui::heatBar(target, res, sf::FloatRect({ 904, 16 }, { 230, 30 }), score.heat(), score.capacity(), heatFlash);
}

void Gameplay::drawOrders(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    const Phase& p = phases[phase];
    sf::FloatRect box({ 868, 76 }, { 396, 260 });
    Ui::panel(target, res, box, Theme::paper(), Theme::ink(), 4, 25);
    Ui::caption(target, res, p.title, 20, 880, 68, -2);
    string text = p.text;
    if (p.type == Phase::ALGO) {
        const AlgoStep& step = p.run.steps[stepIndex];
        if (step.ask != Ask::NONE) {
            text = step.question;
            if (step.ask == Ask::PICK_VERTEX) {
                text += "  (click a district)";
            } else if (step.ask == Ask::PICK_EDGE) {
                text += "  (click a street)";
            }
        } else if (atLastStep()) {
            text = step.note + "  Press CONTINUE.";
        } else {
            text = step.note + "  Press STEP or AUTO.";
        }
    } else if (p.type == Phase::ROUTE) {
        text += "  Route cost so far: " + to_string(routeCost) + ".";
    }
    if (done && busted) {
        text = "Busted! The heat is too high.";
    } else if (done) {
        text = "Mission complete. Counting the loot...";
    }
    unsigned int size = 19;
    string wrapped = Ui::wrap(res.body(), text, size, box.size.x - 32);
    Ui::text(target, res.body(), wrapped, size, box.position.x + 16, box.position.y + 30, Theme::ink(), Ui::LEFT);
    for (int i = 0; i < answers.size(); i++) {
        answers[i].draw(target, res);
    }
}

void Gameplay::drawScanner(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    sf::FloatRect box({ 868, 540 }, { 396, 76 });
    Ui::panel(target, res, box, sf::Color(14, 20, 18), Theme::ink(), 4, 0);
    bool blink = fmod(age, 1.0f) < 0.5f;
    sf::Color dot = Theme::withAlpha(Theme::siren(), 70);
    if (blink) {
        dot = Theme::siren();
    }
    Ui::circle(target, { box.position.x + 14, box.position.y + 13 }, 5, dot, Theme::ink(), 1);
    Ui::text(target, res.display(), "POLICE SCANNER", 13, box.position.x + 26, box.position.y + 4, Theme::muted(), Ui::LEFT);
    // Newest message last; show as many of the latest lines as fit.
    DynArray<string> lines;
    for (int i = log.size() - 1; i >= 0 && lines.size() < 3; i--) {
        string wrapped = Ui::wrap(res.mono(), log[i], 13, box.size.x - 24);
        DynArray<string> parts;
        string part;
        for (int c = 0; c < (int)wrapped.size(); c++) {
            if (wrapped[c] == '\n') {
                parts.push(part);
                part = "";
            } else {
                part += wrapped[c];
            }
        }
        parts.push(part);
        for (int k = parts.size() - 1; k >= 0 && lines.size() < 3; k--) {
            lines.insertAt(0, parts[k]);
        }
    }
    for (int i = 0; i < lines.size(); i++) {
        sf::Color colour = sf::Color(120, 220, 150);
        if (i == lines.size() - 1) {
            colour = sf::Color(190, 255, 205);
        }
        Ui::text(target, res.mono(), lines[i], 13, box.position.x + 12, box.position.y + 22 + i * 16.0f, colour, Ui::LEFT);
    }
}

void Gameplay::drawPause(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    Ui::rect(target, sf::FloatRect({ 0, 0 }, { (float)Theme::WIDTH, (float)Theme::HEIGHT }), Theme::withAlpha(Theme::ink(), 190),
             sf::Color::Transparent, 0);
    Ui::panel(target, res, sf::FloatRect({ 460, 200 }, { 360, 430 }), Theme::panel(), Theme::ink(), 5, 0);
    Ui::comicText(target, res.display(), "PAUSED", 52, 640, 222, Theme::yellow(), Ui::CENTER, 4, 4);
    for (int i = 0; i < pauseButtons.size(); i++) {
        pauseButtons[i].draw(target, res);
    }
}

void Gameplay::draw(sf::RenderTarget& target) {
    const ResourceManager& res = game.res();
    sf::View original = target.getView();
    sf::View shaken = original;
    shaken.move(effects.offset());
    target.setView(shaken);

    Ui::rect(target, sf::FloatRect({ 0, 0 }, { (float)Theme::WIDTH, (float)Theme::HEIGHT }), Theme::night(), Theme::night(), 0);
    // The thief walks on the streets, under the districts, so he never hides a name or a tag.
    renderer.drawStreets(target, res, level.graph, scene, anim, age);
    drawThief(target);
    renderer.drawDistricts(target, res, level.graph, scene, anim, age);

    const Phase& p = phases[phase];
    if (level.kind == LevelKind::MAP) {
        panel.drawRepresentation(target, res, level.graph, tab);
    } else if (p.type == Phase::ALGO && p.algo == ALGO_FLOW) {
        // Max flow has no queue to show between searches, so list the flow itself.
        const AlgoStep& step = p.run.steps[stepIndex];
        int out = 0;
        for (int e = 0; e < level.graph.edgeCount(); e++) {
            if (level.graph.edge(e).from == level.source) {
                out += step.edgeValue[e];
            }
        }
        DynArray<string> lines;
        lines.push("Flow out of " + level.graph.vertex(level.source).label + ": " + to_string(out));
        lines.push("Street label = flow / capacity.");
        lines.push("Gold = shortest route with space left (BFS on the residual map).");
        panel.drawLines(target, res, "FLOW SO FAR", lines);
    } else if (p.type == Phase::ALGO) {
        panel.drawStep(target, res, level.graph, p.run.steps[stepIndex], p.valueMode);
    } else if (p.type == Phase::ROUTE) {
        DynArray<string> lines;
        lines.push("Route: " + vertexList(route));
        lines.push("Cost so far: " + to_string(routeCost));
        lines.push("Heat " + to_string(score.heat()) + " of " + to_string(score.capacity()));
        lines.push("Badges = cheapest cost from the Vault.");
        panel.drawLines(target, res, "GETAWAY", lines);
    } else {
        DynArray<string> lines;
        int count = 0;
        for (int v = 0; v < pickV.size(); v++) {
            if (pickV[v]) count++;
        }
        for (int e = 0; e < pickE.size(); e++) {
            if (pickE[e]) count++;
        }
        lines.push("Part " + to_string(phase + 1) + " of " + to_string(phases.size()) + ".");
        if (p.type == Phase::NEIGHBOURS || p.type == Phase::SELECT) {
            lines.push("Picked so far: " + to_string(count) + ". Click again to un-pick.");
        }
        lines.push("A wrong answer adds " + to_string(level.penalty) + " heat.");
        panel.drawLines(target, res, "NOTES", lines);
    }
    drawOrders(target);
    drawScanner(target);
    effects.drawWorld(target, res);
    drawRemark(target);
    target.setView(original);

    drawHud(target);
    Ui::rect(target, sf::FloatRect({ 0, 626 }, { (float)Theme::WIDTH, 94 }), Theme::ink(), Theme::ink(), 0);
    Ui::rect(target, sf::FloatRect({ 0, 626 }, { (float)Theme::WIDTH, 3 }), Theme::yellow(), Theme::yellow(), 0);
    for (int i = 0; i < controls.size(); i++) {
        controls[i].draw(target, res);
    }
    if (p.type == Phase::ALGO) {
        Ui::text(target, res.display(), "STEP " + to_string(stepIndex + 1) + " / " + to_string(p.run.steps.size()), 20, 684, 646,
                 Theme::text(), Ui::LEFT);
    }
    Ui::text(target, res.body(), "Space = step   A = auto   R = restart   Esc = pause", 14, 684, 676, Theme::muted(), Ui::LEFT);
    if (score.assisted()) {
        Ui::text(target, res.display(), "RUN USED", 18, 1110, 668, Theme::yellow(), Ui::RIGHT);
    }
    effects.drawFlash(target);
    if (paused) {
        drawPause(target);
    }
}

// ---------------------------------------------------------------- the thief

sf::Vector2f Gameplay::restPoint(int vertex) const {
    // Low on the right of the district, clear of its name, its value badge and the getaway car.
    return renderer.point(level.graph, vertex) + sf::Vector2f(renderer.radius() + 20, renderer.radius() + 14);
}

void Gameplay::resetThief() {
    thiefVertex = level.source;
    if (thiefVertex < 0) {
        thiefVertex = 0;
    }
    thiefEdge = -1;
    thiefPath.clear();
    thiefPos = restPoint(thiefVertex);
    thiefRight = true;
    thiefMoving = false;
}

// Plans a walk along street 'edge' that ends at 'toward'. The thief first slips to the
// street's far end if it is not already there, then walks the street itself.
void Gameplay::walkEdge(int edge, int toward) {
    const Graph& graph = level.graph;
    int from = graph.otherEnd(edge, toward);
    sf::Vector2f a = renderer.point(graph, from);
    sf::Vector2f b = renderer.point(graph, toward);
    sf::Vector2f d = b - a;
    float length = sqrt(d.x * d.x + d.y * d.y);
    if (length < 1) {
        return;
    }
    // Stop well outside each district, so the thief stands on the street, not on its tags.
    sf::Vector2f unit = d / length;
    float gap = renderer.radius() + 24;
    if (gap * 2 > length) {
        gap = length / 2;
    }
    thiefPath.clear();
    thiefPath.push(a + unit * gap);
    thiefPath.push(b - unit * gap);
    thiefVertex = toward;
    thiefEdge = edge;
}

void Gameplay::updateThief(float dt) {
    const Graph& graph = level.graph;
    const Phase& p = phases[phase];
    int edge = -1;
    int toward = -1;
    if (p.type == Phase::ROUTE) {
        if (route.size() >= 2) {
            toward = route.back();
            edge = graph.findEdge(route[route.size() - 2], toward);
        } else if (thiefVertex != route[0]) {
            // A new drive starts at the source.
            thiefPath.clear();
            thiefPath.push(restPoint(route[0]));
            thiefVertex = route[0];
            thiefEdge = -1;
        }
    } else if (p.type == Phase::ALGO) {
        edge = scene.focusEdge;
        toward = scene.focusVertex;
    }
    if (edge != -1 && edge != thiefEdge) {
        const Edge& street = graph.edge(edge);
        if (toward != street.from && toward != street.to) {
            // No district in focus: walk away from where the thief is.
            toward = street.to;
            if (thiefVertex == street.to) {
                toward = street.from;
            }
        }
        walkEdge(edge, toward);
    } else if (edge == -1 && p.type == Phase::ALGO && toward != -1 && toward != thiefVertex) {
        // The step looks at a district without a street: walk there if a street joins them.
        int link = graph.findEdge(thiefVertex, toward);
        if (link == -1) {
            link = graph.findEdge(toward, thiefVertex);
        }
        if (link != -1) {
            walkEdge(link, toward);
        } else {
            thiefPath.clear();
            thiefPath.push(restPoint(toward));
            thiefVertex = toward;
            thiefEdge = -1;
        }
    }

    thiefMoving = thiefPath.size() > 0;
    if (!thiefMoving) {
        return;
    }
    if (!game.effects()) {
        // Reduced motion: jump straight to the end of the walk.
        thiefPos = thiefPath.back();
        thiefPath.clear();
        return;
    }
    float budget = 330 * dt;
    while (budget > 0 && thiefPath.size() > 0) {
        sf::Vector2f d = thiefPath[0] - thiefPos;
        float length = sqrt(d.x * d.x + d.y * d.y);
        if (fabs(d.x) > 0.5f) {
            thiefRight = d.x > 0;
        }
        if (length <= budget) {
            thiefPos = thiefPath[0];
            thiefPath.removeAt(0);
            budget -= length;
        } else {
            thiefPos += d * (budget / length);
            budget = 0;
        }
    }
}

void Gameplay::drawThief(sf::RenderTarget& target) {
    if (level.kind == LevelKind::MAP) {
        return;
    }
    float height = 66 * renderer.radius() / 26;
    float bob = 0;
    if (thiefMoving) {
        bob = -fabs(sin(age * 14)) * 4;
    }
    sf::Vector2f feet = thiefPos + sf::Vector2f(0, bob);
    // A pool of light on the street and a faint glow behind him, so the ink figure stands
    // out on the dark map.
    float poolRadius = height * 0.42f;
    sf::CircleShape pool(poolRadius);
    pool.setOrigin({ poolRadius, poolRadius });
    pool.setScale({ 1, 0.32f });
    pool.setPosition(thiefPos + sf::Vector2f(0, 1));
    pool.setFillColor(Theme::withAlpha(Theme::yellow(), 110));
    target.draw(pool);
    Ui::circle(target, feet + sf::Vector2f(0, -height * 0.5f), height * 0.45f, Theme::withAlpha(Theme::yellow(), 34),
               sf::Color::Transparent, 0);
    // A paper-white edge around the silhouette, like the outline of a comic panel.
    Art::outline(target, Art::THIEF, feet, height, thiefRight, Theme::paper(), 2.5f);
    Art::figure(target, Art::THIEF, feet, height, Theme::yellow(), thiefRight, age);
}

// ---------------------------------------------------------------- crew remarks

void Gameplay::streak(bool good) {
    if (good) {
        streakGood++;
        streakBad = 0;
    } else {
        streakBad++;
        streakGood = 0;
    }
    // Not every time: only after a run, only now and then, and never back to back.
    if (done || remarkWait > 0) {
        return;
    }
    int chance = 0;
    if (good && streakGood >= 3) {
        chance = 55;
    } else if (!good && streakBad >= 2) {
        chance = 75;
    }
    if (chance == 0 || remarkRng.range(1, 100) > chance) {
        return;
    }
    const char* praise[][2] = {
        { "THE PLANNER", "Smooth. That safe never knew we were there." },
        { "THE DRIVER", "The cops are still reading the map you just solved." },
        { "THE PLANNER", "Clean work. No prints, no noise, no witnesses." },
        { "THE DRIVER", "You read this city like a getaway plan." },
        { "THE PLANNER", "Keep that up and we stay three blocks ahead of the sirens." },
        { "THE PLANNER", "Textbook. The police academy will study this job." },
        { "THE DRIVER", "Engine's warm, and so is your streak." },
        { "THE PLANNER", "Nerves of steel. Like a vault door." },
    };
    const char* scold[][2] = {
        { "THE PLANNER", "Easy. Every wrong turn gets the scanners talking." },
        { "POLICE RADIO", "All units, we have a pattern. Moving in." },
        { "THE DRIVER", "Sloppy. I can hear sirens from here." },
        { "THE PLANNER", "Slow down. A rushed job is a busted job." },
        { "POLICE RADIO", "Dispatch: they're slipping. Close the net." },
        { "THE PLANNER", "Wrong again. Check the plan before the alarms check you." },
    };
    int count = 8;
    if (!good) {
        count = 6;
    }
    int pick = remarkRng.range(0, count - 1);
    if (pick == lastRemark) {
        pick = (pick + 1) % count;
    }
    lastRemark = pick;
    if (good) {
        remarkSpeaker = praise[pick][0];
        remarkLine = praise[pick][1];
    } else {
        remarkSpeaker = scold[pick][0];
        remarkLine = scold[pick][1];
    }
    remarkGood = good;
    remarkLeft = 3.4f;
    remarkWait = 14;
    if (!good) {
        remarkWait = 8;
    }
    say(remarkSpeaker + ": " + remarkLine);
    game.audio().play(AudioManager::RADIO);
}

void Gameplay::drawRemark(sf::RenderTarget& target) {
    if (remarkLeft <= 0 || level.kind == LevelKind::MAP) {
        return;
    }
    const ResourceManager& res = game.res();
    string body = Ui::wrap(res.body(), remarkLine, 16, 270);
    int lines = 1;
    for (int i = 0; i < (int)body.size(); i++) {
        if (body[i] == '\n') {
            lines++;
        }
    }
    float width = 296;
    float height = 34 + lines * 20.0f;
    float figure = 48 * renderer.radius() / 26;
    sf::FloatRect map = renderer.area();
    // Try spots around the thief (above, below or beside it, leaning left or right) and keep the
    // one that covers the fewest districts, so the remark never hides the map it talks about.
    float bestX = 0;
    float bestY = 0;
    sf::Vector2f head;
    int bestCover = 1000;
    for (int spot = 0; spot < 8; spot++) {
        int column = spot % 4;
        float x = thiefPos.x - 50;
        if (column == 1) {
            x = thiefPos.x - width + 50;
        } else if (column == 2) {
            x = thiefPos.x + 40;
        } else if (column == 3) {
            x = thiefPos.x - width - 40;
        }
        float y = thiefPos.y - figure - 20 - height;
        sf::Vector2f tail = thiefPos + sf::Vector2f(0, -figure - 4);
        if (spot >= 4 && column < 2) {
            y = thiefPos.y + 18;
            tail = thiefPos + sf::Vector2f(0, 6);
        } else if (spot >= 4) {
            // Level with the thief, off to one side.
            y = thiefPos.y - figure * 0.6f - height / 2;
            tail = thiefPos + sf::Vector2f(0, -figure * 0.6f);
        }
        if (x < map.position.x + 8) {
            x = map.position.x + 8;
        }
        if (x + width > map.position.x + map.size.x - 8) {
            x = map.position.x + map.size.x - 8 - width;
        }
        if (y < map.position.y + 8 || y + height > map.position.y + map.size.y - 8) {
            continue;
        }
        // Never cover the thief who is talking.
        if (sf::FloatRect({ x - 6, y - 6 }, { width + 12, height + 12 }).contains(thiefPos + sf::Vector2f(0, -figure * 0.5f))) {
            continue;
        }
        sf::FloatRect box({ x - renderer.radius(), y - renderer.radius() }, { width + 2 * renderer.radius(), height + 2 * renderer.radius() });
        int cover = 0;
        for (int v = 0; v < level.graph.vertexCount(); v++) {
            if (box.contains(renderer.point(level.graph, v))) {
                // Hiding the district in play is far worse than hiding any other.
                if (v == thiefVertex || v == scene.focusVertex) {
                    cover += 10;
                } else {
                    cover++;
                }
            }
        }
        if (cover < bestCover) {
            bestCover = cover;
            bestX = x;
            bestY = y;
            head = tail;
        }
    }
    if (bestCover == 1000) {
        return;
    }
    float x = bestX;
    float y = bestY;
    Ui::bubble(target, sf::FloatRect({ x, y }, { width, height }), head);
    // Ink on paper reads better than the bright green; bad news stays red.
    sf::Color tag = Theme::ink();
    if (!remarkGood) {
        tag = Theme::rejected();
    }
    Ui::text(target, res.display(), remarkSpeaker, 15, x + 12, y + 7, tag, Ui::LEFT);
    Ui::text(target, res.body(), body, 16, x + 12, y + 27, Theme::ink(), Ui::LEFT);
}
