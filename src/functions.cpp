#include "functions.h"

NPCStats getStats(const std::string& type) {
    if (type == "Princess") return {1, 1};
    if (type == "Dragon") return {50, 30};
    if (type == "Knight") return {30, 10};
    return {0, 0};
}

ConsoleObserver::ConsoleObserver(std::mutex& m) : coutMutex(m) {}

void ConsoleObserver::onKill(const std::string& killer, const std::string& victim) {
    std::lock_guard<std::mutex> lock(coutMutex);
    std::cout << "[KILL] " << killer << " killed " << victim << std::endl;
}

FileObserver::FileObserver() : file("log.txt", std::ios::app) {}

void FileObserver::onKill(const std::string& killer, const std::string& victim) {
    std::lock_guard<std::mutex> lock(fileMutex);
    if (file.is_open()) {
        file << "[KILL] " << killer << " killed " << victim << std::endl;
    }
}

FileObserver::~FileObserver() {
    if (file.is_open()) file.close();
}

void ObserverManager::addObserver(std::shared_ptr<Observer> obs) {
    observers.push_back(obs);
}

void ObserverManager::notifyKill(const std::string& killer, const std::string& victim) {
    for (auto& obs : observers) {
        obs->onKill(killer, victim);
    }
}

NPC::NPC(const std::string& name, int x, int y, const std::string& type)
    : name(name), x(x), y(y), type(type), alive(true) {}

std::string NPC::getName() const { return name; }
std::string NPC::getType() const { return type; }
int NPC::getX() const { return x; }
int NPC::getY() const { return y; }
bool NPC::isAlive() const { return alive; }
void NPC::kill() { alive = false; }

double NPC::distanceTo(const NPC& other) const {
    double dx = x - other.x;
    double dy = y - other.y;
    return std::sqrt(dx*dx + dy*dy);
}

void NPC::move(int dx, int dy) {
    x = std::max(0, std::min(MAP_WIDTH - 1, x + dx));
    y = std::max(0, std::min(MAP_HEIGHT - 1, y + dy));
}

Princess::Princess(const std::string& name, int x, int y) : NPC(name, x, y, "Princess") {}

bool Princess::canKill(const std::string& victimType) const {
    return false;
}

char Princess::getSymbol() const { return 'P'; }

Dragon::Dragon(const std::string& name, int x, int y) : NPC(name, x, y, "Dragon") {}

bool Dragon::canKill(const std::string& victimType) const {
    return victimType == "Princess";
}

char Dragon::getSymbol() const { return 'D'; }

Knight::Knight(const std::string& name, int x, int y) : NPC(name, x, y, "Knight") {}

bool Knight::canKill(const std::string& victimType) const {
    return victimType == "Dragon";
}

char Knight::getSymbol() const { return 'K'; }

std::shared_ptr<NPC> NPCFactory::create(const std::string& type, const std::string& name, int x, int y) {
    if (type == "Princess") {
        return std::make_shared<Princess>(name, x, y);
    } else if (type == "Dragon") {
        return std::make_shared<Dragon>(name, x, y);
    } else if (type == "Knight") {
        return std::make_shared<Knight>(name, x, y);
    }
    return nullptr;
}

std::shared_ptr<NPC> NPCFactory::createRandom(int id) {
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> typeDist(0, 2);
    std::uniform_int_distribution<int> xDist(0, MAP_WIDTH - 1);
    std::uniform_int_distribution<int> yDist(0, MAP_HEIGHT - 1);
    
    std::string types[] = {"Princess", "Dragon", "Knight"};
    std::string type = types[typeDist(rng)];
    std::string name = type.substr(0, 1) + std::to_string(id);
    
    return create(type, name, xDist(rng), yDist(rng));
}

Game::Game() : gameRunning(false), rng(std::random_device{}()) {
    observers.addObserver(std::make_shared<ConsoleObserver>(coutMutex));
    observers.addObserver(std::make_shared<FileObserver>());
}

void Game::addNPC(std::shared_ptr<NPC> npc) {
    std::lock_guard<std::shared_mutex> lock(npcMutex);
    npcs.push_back(npc);
}

void Game::initRandom() {
    for (int i = 0; i < INITIAL_NPC_COUNT; ++i) {
        addNPC(NPCFactory::createRandom(i));
    }
}

int Game::rollDice() {
    std::uniform_int_distribution<int> dist(1, 6);
    return dist(rng);
}

void Game::movementThread() {
    std::mt19937 localRng(std::random_device{}());
    
    while (gameRunning) {
        {
            std::lock_guard<std::shared_mutex> lock(npcMutex);
            
            for (auto& npc : npcs) {
                if (!npc->isAlive()) continue;
                
                NPCStats stats = getStats(npc->getType());
                std::uniform_int_distribution<int> moveDist(-stats.moveDistance, stats.moveDistance);
                
                int dx = moveDist(localRng);
                int dy = moveDist(localRng);
                npc->move(dx, dy);
            }
            
            for (size_t i = 0; i < npcs.size(); ++i) {
                if (!npcs[i]->isAlive()) continue;
                
                for (size_t j = i + 1; j < npcs.size(); ++j) {
                    if (!npcs[j]->isAlive()) continue;
                    
                    double dist = npcs[i]->distanceTo(*npcs[j]);
                    NPCStats stats1 = getStats(npcs[i]->getType());
                    NPCStats stats2 = getStats(npcs[j]->getType());
                    
                    if (npcs[i]->canKill(npcs[j]->getType()) && dist <= stats1.killRange) {
                        std::lock_guard<std::mutex> battleLock(battleMutex);
                        battleQueue.push({npcs[i], npcs[j]});
                        battleCV.notify_one();
                    }
                    
                    if (npcs[j]->canKill(npcs[i]->getType()) && dist <= stats2.killRange) {
                        std::lock_guard<std::mutex> battleLock(battleMutex);
                        battleQueue.push({npcs[j], npcs[i]});
                        battleCV.notify_one();
                    }
                }
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

void Game::battleThread() {
    while (gameRunning) {
        BattleTask task;
        
        {
            std::unique_lock<std::mutex> lock(battleMutex);
            battleCV.wait_for(lock, std::chrono::milliseconds(100), [this] {
                return !battleQueue.empty() || !gameRunning;
            });
            
            if (!gameRunning && battleQueue.empty()) break;
            if (battleQueue.empty()) continue;
            
            task = battleQueue.front();
            battleQueue.pop();
        }
        
        if (!task.attacker->isAlive() || !task.defender->isAlive()) continue;
        
        int attack = rollDice();
        int defense = rollDice();
        
        if (attack > defense) {
            std::lock_guard<std::shared_mutex> lock(npcMutex);
            if (task.defender->isAlive()) {
                task.defender->kill();
                observers.notifyKill(
                    task.attacker->getName() + "(" + task.attacker->getType() + ")",
                    task.defender->getName() + "(" + task.defender->getType() + ")"
                );
            }
        }
    }
}

void Game::printMap() {
    std::lock_guard<std::mutex> lock(coutMutex);
    printMapNoLock();
}

void Game::printMapNoLock() {
    std::vector<std::vector<char>> map(MAP_HEIGHT, std::vector<char>(MAP_WIDTH, '.'));
    
    {
        std::shared_lock<std::shared_mutex> lock(npcMutex);
        for (const auto& npc : npcs) {
            if (npc->isAlive()) {
                int x = npc->getX();
                int y = npc->getY();
                map[y][x] = npc->getSymbol();
            }
        }
    }
    
    std::cout << "+" << std::string(MAP_WIDTH, '-') << "+" << std::endl;
    for (int y = 0; y < MAP_HEIGHT; ++y) {
        std::cout << "|";
        for (int x = 0; x < MAP_WIDTH; ++x) {
            std::cout << map[y][x];
        }
        std::cout << "|" << std::endl;
    }
    std::cout << "+" << std::string(MAP_WIDTH, '-') << "+" << std::endl;
    
    int alive = 0;
    {
        std::shared_lock<std::shared_mutex> npcLock(npcMutex);
        alive = std::count_if(npcs.begin(), npcs.end(), 
            [](const auto& n) { return n->isAlive(); });
    }
    std::cout << "Alive: " << alive << " | P=Princess D=Dragon K=Knight" << std::endl;
}

void Game::printSurvivors() {
    std::cout << "\nSurvivors:" << std::endl;
    
    std::shared_lock<std::shared_mutex> npcLock(npcMutex);
    int count = 0;
    for (const auto& npc : npcs) {
        if (npc->isAlive()) {
            std::cout << "  " << npc->getType() << " \"" << npc->getName() 
                      << "\" at [" << npc->getX() << ", " << npc->getY() << "]" << std::endl;
            count++;
        }
    }
    std::cout << "Total survivors: " << count << std::endl;
}

void Game::run() {
    initRandom();
    
    std::cout << "\n=== MAP BEFORE BATTLE ===" << std::endl;
    printMap();
    
    std::cout << "\n=== BATTLE START (" << GAME_DURATION << " seconds) ===" << std::endl;
    
    gameRunning = true;
    
    std::thread mover([this]() { movementThread(); });
    std::thread battler([this]() { battleThread(); });
    
    for (int i = GAME_DURATION; i > 0; --i) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    
    gameRunning = false;
    battleCV.notify_all();
    
    mover.join();
    battler.join();
    
    std::cout << "\n=== BATTLE END ===" << std::endl;
    
    std::cout << "\n=== MAP AFTER BATTLE ===" << std::endl;
    printMap();
    
    printSurvivors();
}