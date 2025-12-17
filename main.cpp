#include "functions.h"

int main() {
    std::cout << "=== Balagur Fate 3: Battle Royale ===" << std::endl;
    std::cout << "Map: " << MAP_WIDTH << "x" << MAP_HEIGHT << std::endl;
    std::cout << "NPCs: " << INITIAL_NPC_COUNT << std::endl;
    std::cout << "Duration: " << GAME_DURATION << " seconds" << std::endl;
    
    Game game;
    game.run();
    
    return 0;
}