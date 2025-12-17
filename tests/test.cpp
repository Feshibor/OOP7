#include "functions.h"
#include <cassert>

void testNPCFactory() {
    auto princess = NPCFactory::create("Princess", "Aurora", 50, 50);
    assert(princess != nullptr);
    assert(princess->getType() == "Princess");
    assert(princess->getSymbol() == 'P');
    
    auto dragon = NPCFactory::create("Dragon", "Smaug", 50, 50);
    assert(dragon != nullptr);
    assert(dragon->getType() == "Dragon");
    assert(dragon->getSymbol() == 'D');
    
    auto knight = NPCFactory::create("Knight", "Lancelot", 50, 50);
    assert(knight != nullptr);
    assert(knight->getType() == "Knight");
    assert(knight->getSymbol() == 'K');
    
    std::cout << "testNPCFactory: PASSED" << std::endl;
}

void testNPCStats() {
    NPCStats princessStats = getStats("Princess");
    assert(princessStats.moveDistance == 1);
    assert(princessStats.killRange == 1);
    
    NPCStats dragonStats = getStats("Dragon");
    assert(dragonStats.moveDistance == 50);
    assert(dragonStats.killRange == 30);
    
    NPCStats knightStats = getStats("Knight");
    assert(knightStats.moveDistance == 30);
    assert(knightStats.killRange == 10);
    
    std::cout << "testNPCStats: PASSED" << std::endl;
}

void testCanKill() {
    auto princess = NPCFactory::create("Princess", "Aurora", 50, 50);
    auto dragon = NPCFactory::create("Dragon", "Smaug", 50, 50);
    auto knight = NPCFactory::create("Knight", "Lancelot", 50, 50);
    
    assert(princess->canKill("Dragon") == false);
    assert(princess->canKill("Knight") == false);
    assert(princess->canKill("Princess") == false);
    
    assert(dragon->canKill("Princess") == true);
    assert(dragon->canKill("Knight") == false);
    assert(dragon->canKill("Dragon") == false);
    
    assert(knight->canKill("Dragon") == true);
    assert(knight->canKill("Princess") == false);
    assert(knight->canKill("Knight") == false);
    
    std::cout << "testCanKill: PASSED" << std::endl;
}

void testDistance() {
    auto npc1 = NPCFactory::create("Princess", "A", 0, 0);
    auto npc2 = NPCFactory::create("Dragon", "B", 3, 4);
    
    double dist = npc1->distanceTo(*npc2);
    assert(std::abs(dist - 5.0) < 0.001);
    
    std::cout << "testDistance: PASSED" << std::endl;
}

void testMove() {
    auto npc = NPCFactory::create("Princess", "Aurora", 50, 50);
    
    npc->move(10, 10);
    assert(npc->getX() == 60);
    assert(npc->getY() == 60);
    
    npc->move(-100, -100);
    assert(npc->getX() == 0);
    assert(npc->getY() == 0);
    
    npc->move(200, 200);
    assert(npc->getX() == MAP_WIDTH - 1);
    assert(npc->getY() == MAP_HEIGHT - 1);
    
    std::cout << "testMove: PASSED" << std::endl;
}

void testAlive() {
    auto npc = NPCFactory::create("Princess", "Aurora", 50, 50);
    
    assert(npc->isAlive() == true);
    npc->kill();
    assert(npc->isAlive() == false);
    
    std::cout << "testAlive: PASSED" << std::endl;
}

void testRandomFactory() {
    for (int i = 0; i < 10; ++i) {
        auto npc = NPCFactory::createRandom(i);
        assert(npc != nullptr);
        assert(npc->getX() >= 0 && npc->getX() < MAP_WIDTH);
        assert(npc->getY() >= 0 && npc->getY() < MAP_HEIGHT);
        assert(npc->isAlive() == true);
    }
    
    std::cout << "testRandomFactory: PASSED" << std::endl;
}

int main() {
    std::cout << "\n=== Running Tests ===" << std::endl;
    
    testNPCFactory();
    testNPCStats();
    testCanKill();
    testDistance();
    testMove();
    testAlive();
    testRandomFactory();
    
    std::cout << "\n=== All Tests PASSED ===" << std::endl;
    
    return 0;
}