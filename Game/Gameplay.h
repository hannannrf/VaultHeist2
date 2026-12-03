#pragma once
#include <string>
#include "Screen.h"
#include "Ui.h"
#include "Renderer.h"
#include "StatePanel.h"
#include "Effects.h"
#include "Game.h"
#include "../Model/GraphAlgorithms.h"
#include "../Model/ScoreManager.h"
#include "../Model/Rng.h"

// One part of a mission: a quiz question, an algorithm run, a drive, or a selection.
struct Phase {
    static const int CHOICE = 0;       // press one of 'options'
    static const int NEIGHBOURS = 1;   // click every vertex in 'answers', then Submit
    static const int MOST = 2;         // click any vertex in 'answers'
    static const int ALGO = 3;         // step through 'run', answering its asks
    static const int ROUTE = 4;        // drive from the source to the target
    static const int PICK_EDGE = 5;    // click any edge in 'answers'
    static const int SELECT = 6;       // pick exactly 'answers' (vertices) and 'answerEdges', then Submit

    int type;
    std::string title;
    std::string text;
    DynArray<std::string> options;
    int answer;
    DynArray<int> answers;
    DynArray<int> answerEdges;
    int algo;            // Gameplay::ALGO_* for ALGO phases
    int valueMode;       // StatePanel::VALUES_*
    std::string explain; // said on the scanner once the phase is solved
    AlgoResult run;
};

// The level screen: HUD (mission, heat, mistakes), the city map, the orders card with the
// current question and answer buttons, the state panel, the police scanner and the controls.
class Gameplay : public Screen {
public:
    static const int ALGO_BFS = 0;
    static const int ALGO_DFS = 1;
    static const int ALGO_DIJKSTRA = 2;
    static const int ALGO_BELLMAN_FORD = 3;
    static const int ALGO_KRUSKAL = 4;
    static const int ALGO_PRIM = 5;
    static const int ALGO_KAHN = 6;
    static const int ALGO_BIPARTITE = 7;
    static const int ALGO_BRIDGES = 8;
    static const int ALGO_FLOW = 9;

    Gameplay(Game& owner, int levelIndex);

    void handle(const sf::Event& event, sf::Vector2f mouse) override;
    void update(float dt, sf::Vector2f mouse) override;
    void draw(sf::RenderTarget& target) override;

    // Self test: performs one correct action. Returns false once the mission is complete.
    bool autoAction();
    bool complete() const { return done; }
    Outcome outcome() const;
    void makeMistakeForTest();

private:
    // Button ids.
    static const int B_STEP = 0;
    static const int B_AUTO = 1;
    static const int B_RUN = 2;
    static const int B_RESTART = 3;
    static const int B_PAUSE = 4;
    static const int B_ANSWER = 10;   // answer buttons: B_ANSWER + value
    static const int B_SUBMIT = 20;
    static const int B_RESUME = 30;
    static const int B_FILES = 31;
    static const int B_EFFECTS = 32;
    static const int B_SOUND = 33;

    int levelIndex;
    const Level& level;
    DynArray<Phase> phases;
    int phase;
    int stepIndex;
    DynArray<int> kahnPicks;
    ScoreManager score;
    int optimalCost;

    // Route drive.
    DynArray<int> route;
    int routeCost;

    Renderer renderer;
    AnimationController anim;
    Scene scene;
    StatePanel panel;
    Effects effects;
    int tab;

    DynArray<Button> controls;
    DynArray<Button> answers;
    DynArray<Button> pauseButtons;
    DynArray<std::string> log;
    bool autoOn;
    float autoTimer;
    bool paused;
    bool done;
    bool busted;
    bool reported;
    DynArray<bool> pickV;   // player's multi-select picks
    DynArray<bool> pickE;
    float endTimer;
    float heatFlash;
    float age;
    sf::Vector2f lastMouse;

    // The thief walks along each street the algorithm looks at, and along each street driven.
    sf::Vector2f thiefPos;
    DynArray<sf::Vector2f> thiefPath;   // points still to walk to, in order
    int thiefVertex;                    // district the thief stands at or is walking to
    int thiefEdge;                      // last street walked, -1 for none
    bool thiefRight;
    bool thiefMoving;

    // Now and then a run of right (or wrong) answers gets a remark from the crew or the police radio.
    int streakGood;
    int streakBad;
    float remarkWait;     // no new remark until this reaches 0
    float remarkLeft;     // seconds the current remark stays on screen
    bool remarkGood;
    int lastRemark;
    std::string remarkSpeaker;
    std::string remarkLine;
    Rng remarkRng;

    void buildPhases();
    Phase makeAlgo(int algo, const std::string& title, const std::string& text, int valueMode, const std::string& explain);
    AlgoResult runAlgo(int algo) const;
    void startPhase();
    void nextPhase();
    void say(const std::string& line);
    void layoutAnswers();
    const AlgoStep* currentStep() const;
    int currentAsk() const;
    bool atLastStep() const;

    void stepForward();
    void solvePhase();
    void restart();
    void clickVertex(int v);
    void clickEdge(int e);
    void answerValue(int value);
    void submit();
    void correct(const std::string& line);
    void wrong(const std::string& line);
    void finish(bool caught);
    void buildScene();
    void resetThief();
    void updateThief(float dt);
    void walkEdge(int edge, int toward);
    sf::Vector2f restPoint(int vertex) const;
    void streak(bool good);

    void drawHud(sf::RenderTarget& target);
    void drawOrders(sf::RenderTarget& target);
    void drawScanner(sf::RenderTarget& target);
    void drawPause(sf::RenderTarget& target);
    void drawThief(sf::RenderTarget& target);
    void drawRemark(sf::RenderTarget& target);
    std::string vertexList(const DynArray<int>& ids) const;
    std::string edgeList(const DynArray<int>& ids) const;
};
