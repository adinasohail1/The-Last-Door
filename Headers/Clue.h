#ifndef CLUE_H
#define CLUE_H

#include <string>

using namespace std;

class Clue {
private:
    string description;

public:
    Clue(string desc);
    string getDescription() const;
};

#endif