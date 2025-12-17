#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <memory>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <thread>
#include <mutex>
#include <shared_mutex>
#include <queue>
#include <atomic>
#include <condition_variable>
#include <random>

const int MAP_WIDTH = 100;
const int MAP_HEIGHT = 100;
const int GAME_DURATION = 30;
const int INITIAL_NPC_COUNT = 50;

class NPC;

struct NPCStats {
    int moveDistance;
    int killRange;
};

NPCStats getStats(const std::string& type);

class Observer {
public:
    virtual void onKill(const std::string& killer, const std::string& victim) = 0;
    virtual ~Observer() = default;
};

class ConsoleObserver : public Observer {
    std::mutex& coutMutex;
public:
    ConsoleObserver(std::mutex& m);
    void onKill(const std::string& killer, const std::string& victim) override;
};

class FileObserver : public Observer {
    std::ofstream file;
    std::mutex fileMutex;
public:
    FileObserver();
    void onKill(const std::string& killer, const std::string& victim) override;
    ~FileObserver();
};

class ObserverManager {
    std::vector<std::shared_ptr<Observer>> observers;
public:
    void addObserver(std::shared_ptr<Observer> obs);
    void notifyKill(const std::string& killer, const std::string& victim);
};

class NPC {
protected:
    std::string name;
    int x, y;
    std::string type;
    bool alive;
public:
    NPC(const std::string& name, int x, int y, const std::string& type);
    virtual ~NPC() = default;
    
    std::string getName() const;
    std::string getType() const;
    int getX() const;
    int getY() const;
    bool isAlive() const;
    void kill();
    
    double distanceTo(const NPC& other) const;
    void move(int dx, int dy);
    
    virtual bool canKill(const std::string& victimType) const = 0;
    virtual char getSymbol() const = 0;
};

class Princess : public NPC {
public:
    Princess(const std::string& name, int x, int y);
    bool canKill(const std::string& victimType) const override;
    char getSymbol() const override;
};

class Dragon : public NPC {
public:
    Dragon(const std::string& name, int x, int y);
    bool canKill(const std::string& victimType) const override;
    char getSymbol() const override;
};

class Knight : public NPC {
public:
    Knight(const std::string& name, int x, int y);
    bool canKill(const std::string& victimType) const override;
    char getSymbol() const override;
};

class NPCFactory {
public:
    static std::shared_ptr<NPC> create(const std::string& type, const std::string& name, int x, int y);
    static std::shared_ptr<NPC> createRandom(int id);
};

struct BattleTask {
    std::shared_ptr<NPC> attacker;
    std::shared_ptr<NPC> defender;
};

class Game {
    std::vector<std::shared_ptr<NPC>> npcs;
    mutable std::shared_mutex npcMutex;
    std::mutex coutMutex;
    
    std::queue<BattleTask> battleQueue;
    std::mutex battleMutex;
    std::condition_variable battleCV;
    
    ObserverManager observers;
    std::atomic<bool> gameRunning;
    
    std::mt19937 rng;
    
public:
    Game();
    
    void addNPC(std::shared_ptr<NPC> npc);
    void initRandom();
    
    void movementThread();
    void battleThread();
    void printMap();
    void printMapNoLock();
    
    void run();
    void printSurvivors();
    
    int rollDice();
};

#endif