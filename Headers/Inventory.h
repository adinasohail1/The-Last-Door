#ifndef INVENTORY_H
#define INVENTORY_H

#include <iostream>
#include <string>
#include <vector>
using namespace std;

class Inventory {
private:
    vector<string> items;
    vector<string> types;

public:
    void addItem(string name, string type);
    bool hasItem(string name);
    void useItem(string name);
    void displayInventory();
};

#endif