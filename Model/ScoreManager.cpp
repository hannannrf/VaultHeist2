#include "ScoreManager.h"

ScoreManager::ScoreManager() {
    route = false;
    helped = false;
    optimal = 0;
    penalty = 1;
    heatNow = 0;
    heatMax = 0;
    mistakeCount = 0;
}

int ScoreManager::routeCapacity(int optimalCost) {
    // ceil(1.5 * c) for a whole number c >= 0 is (3c + 1) / 2 in integer maths.
    return (3 * optimalCost + 1) / 2 + 2;
}

void ScoreManager::startRoute(int optimalCost, int mistakePenalty) {
    route = true;
    helped = false;
    optimal = optimalCost;
    penalty = mistakePenalty;
    heatNow = 0;
    heatMax = routeCapacity(optimalCost);
    mistakeCount = 0;
}

void ScoreManager::startSelection(int mistakesAllowed, int mistakePenalty) {
    route = false;
    helped = false;
    optimal = 0;
    penalty = mistakePenalty;
    heatNow = 0;
    heatMax = mistakesAllowed * mistakePenalty;
    mistakeCount = 0;
}

void ScoreManager::addTravel(int cost) {
    if (cost > 0) {
        heatNow += cost;
    }
}

void ScoreManager::addMistake() {
    mistakeCount++;
    heatNow += penalty;
}

void ScoreManager::markAssisted() {
    helped = true;
}

int ScoreManager::heat() const {
    return heatNow;
}

int ScoreManager::capacity() const {
    return heatMax;
}

int ScoreManager::mistakes() const {
    return mistakeCount;
}

bool ScoreManager::isRoute() const {
    return route;
}

bool ScoreManager::assisted() const {
    return helped;
}

bool ScoreManager::exhausted() const {
    return heatNow > heatMax;
}

int ScoreManager::stars(bool valid, int resultCost) const {
    if (!valid || exhausted()) {
        return 0;
    }
    // Pressing Run finishes the level for the player, so it earns at most one star.
    if (helped) {
        return 1;
    }
    if (route) {
        if (resultCost == optimal && mistakeCount == 0) {
            return 3;
        }
        // 1.25 x optimal compared in whole numbers: 4 * cost <= 5 * optimal.
        if (4 * resultCost <= 5 * optimal && mistakeCount <= 1) {
            return 2;
        }
        return 1;
    }
    if (mistakeCount == 0) {
        return 3;
    }
    if (mistakeCount <= 1) {
        return 2;
    }
    return 1;
}
