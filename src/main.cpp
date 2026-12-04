#include "../include/engine/Game.h"
#include <exception>
#include <iostream>

int main(){
    try {
        Game game_;
        game_.run();
    } catch (const std::exception& e) {
        // last line of defence: anything unexpected ends the game with a readable message
        std::cerr << "RealmForge stopped because of an unexpected error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}
