#include "Inventory.h"

void Inventory::addItem(string name, string type) {
    items.push_back(name);
    types.push_back(type);

    cout << name << " collected!" << endl;
    cout << "Inventory updated!" << endl;
}

bool Inventory::hasItem(string name) {
    for (std::size_t i = 0; i < items.size(); i++) {
        if (items[i] == name) {
            return true;
        }
    }

    return false;
}

void Inventory::useItem(string name) {
    for (std::size_t i = 0; i < items.size(); i++) {
        if (items[i] == name) {
            items.erase(items.begin() + i);
            types.erase(types.begin() + i);

            cout << name << " used!" << endl;
            return;
        }
    }

    cout << "Item not found!" << endl;
}

void Inventory::displayInventory() {
    cout << "\nPlayer Inventory:" << endl;

    if (items.empty()) {
        cout << "Inventory is empty." << endl;
    }

    for (std::size_t i = 0; i < items.size(); i++) {
        cout << items[i] << " - "
             << types[i] << endl;
    }
}