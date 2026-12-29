#include "Clue.h"

Clue::Clue(string desc) {
    description = desc;
}

string Clue::getDescription() const {
    return description;
}