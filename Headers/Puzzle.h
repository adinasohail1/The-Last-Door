
#ifndef PUZZLE_H
#define PUZZLE_H

#include <iostream>
#include <string>
using namespace std;

class Puzzle {
protected:
    string question;
    string answer;
    string hint;
    bool solved;

public:
    Puzzle(string q, string a, string h);

    virtual void displayPuzzle() const;
    virtual bool checkAnswer(string userAnswer);

    string getHint() const;
    bool isSolved() const;

    virtual ~Puzzle();
};

#endif
