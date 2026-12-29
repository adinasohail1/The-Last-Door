#ifndef PLAYER_H
#define PLAYER_H

#include "Inventory.h"
#include <chrono>

class Player {
private:
    int score = 0;
    int solvedPuzzles = 0;
    Inventory inventory;

    chrono::steady_clock::time_point startTime;
    bool timerStarted = false;

public:
int getScore() const;
int getSolvedPuzzles() const;
int getElapsedSeconds() const;
bool hasItem(string name);
    void startTimer();
    void collectItem(string name, string type);
    void solvePuzzle();
    void useHint();
    void displayInfo();
    bool unlockExit(string requiredKey, int requiredPuzzles);
};

#endif