#pragma once

// ScoreManager tracks heat, mistakes and stars for one level (rules from the PDF, section 2).
// Heat is a game mechanic only; it never changes algorithm weights.
class ScoreManager {
public:
    ScoreManager();

    // Route level with non-negative costs: capacity = ceil(1.5 x optimal cost) + 2.
    void startRoute(int optimalCost, int mistakePenalty);
    // Any other level: the budget is a number of allowed mistakes.
    void startSelection(int mistakesAllowed, int mistakePenalty);

    void addTravel(int cost);    // route levels: walking a street adds its cost (never negative)
    void addMistake();           // wrong choice: +1 mistake and +penalty heat
    void markAssisted();         // the player pressed Run, so the result was not their own

    int heat() const;
    int capacity() const;
    int mistakes() const;
    bool isRoute() const;
    bool assisted() const;
    bool exhausted() const;      // heat went over capacity

    // Stars for a finished level. resultCost is only used on route levels.
    int stars(bool valid, int resultCost) const;

    static int routeCapacity(int optimalCost);

private:
    bool route;
    bool helped;
    int optimal;
    int penalty;
    int heatNow;
    int heatMax;
    int mistakeCount;
};
