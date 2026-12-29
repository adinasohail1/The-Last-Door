
#include "Puzzle.h"

Puzzle::Puzzle(string q, string a, string h) {
    question = q;
    answer = a;
    hint = h;
    solved = false;
}

void Puzzle::displayPuzzle() const {
    cout << "\n" << question << endl;
}

bool Puzzle::checkAnswer(string userAnswer) {
    if (userAnswer == answer) {
        solved = true;
        cout << "Correct answer! Puzzle solved.\n";
        return true;
    }

    cout << "Incorrect answer, try again!\n";
    return false;
}

string Puzzle::getHint() const {
    return hint;
}

bool Puzzle::isSolved() const {
    return solved;
}

Puzzle::~Puzzle() {
}
