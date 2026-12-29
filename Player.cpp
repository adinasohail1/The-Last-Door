
#include <iostream>
#include "Player.h"
using namespace std;

void Player::startTimer() {
    startTime = chrono::steady_clock::now();
    timerStarted = true;
}

void Player::collectItem(string name, string type) {
    inventory.addItem(name, type);
}

void Player::solvePuzzle() {
    solvedPuzzles++;
    score += 10;

    cout << "Puzzle solved!" << endl;
    cout << "10 points earned." << endl;
}

void Player::useHint() {
    score -= 5;

    if (score < 0) {
        score = 0;
    }

    cout << "Hint used. 5 points deducted." << endl;
}

void Player::displayInfo() {
    cout << "\n===== PLAYER INFORMATION =====" << endl;
    cout << "Score: " << score << endl;
    cout << "Solved Puzzles: " << solvedPuzzles << endl;

    if (timerStarted) {
        int elapsedTime =
            chrono::duration_cast<chrono::seconds>(
                chrono::steady_clock::now() - startTime
            ).count();

        cout << "Elapsed Time: "
             << elapsedTime << " seconds" << endl;
    } else {
        cout << "Timer has not started." << endl;
    }

    inventory.displayInventory();
}

bool Player::unlockExit(string requiredKey, int requiredPuzzles) {
    if (inventory.hasItem(requiredKey) &&
        solvedPuzzles >= requiredPuzzles) {

        cout << "\nExit Unlocked!" << endl;
        cout << "Congratulations! You Win!" << endl;
        return true;
    }

    cout << "\nExit Locked!" << endl;
    cout << "Required key or puzzles are missing." << endl;
    return false;
}  // unlockExit yahan close ho gaya

int Player::getScore() const {
    return score;
}

int Player::getSolvedPuzzles() const {
    return solvedPuzzles;
}

int Player::getElapsedSeconds() const {
    if (!timerStarted) {
        return 0;
    }

    return chrono::duration_cast<chrono::seconds>(
        chrono::steady_clock::now() - startTime
    ).count();
}

bool Player::hasItem(string name) {
    return inventory.hasItem(name);
}
