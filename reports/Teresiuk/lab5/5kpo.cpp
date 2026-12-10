#include <iostream>
#include <string>
#include <limits>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <stack>
#include <ctime>
#include <stdexcept>
#include <algorithm>
#include <vector>
#include <memory>
#include <cstdio>

using namespace std;

const int MENU_START_GAME = 1;
const int MENU_LOAD_GAME = 2;
const int MENU_SETTINGS = 3;
const int MENU_ABOUT = 4;
const int MENU_EXIT = 5;

const int SET_DIFFICULTY = 1;
const int SET_DUNGEON_SIZE = 2;
const int SET_LIVES = 3;
const int SET_ROLLBACK_SIZE = 4;
const int SET_BACK = 5;

const string PROGRAM_VERSION = "5.0";
const string STUDENT_NAME = "Тересюк Д. Ю.";
const string SETTINGS_FILE = "settings.txt";
const string LOG_FILE = "app.log";
const string SAVE_FILE = "savegame.sav";
const string AUTOSAVE_FILE = "autosave.sav";

const char SAVE_SEPARATOR = '|';

const int SMALL_POTION_HEAL = 20;
const int LARGE_POTION_HEAL = 50;

void logMessage(const string& message) {
    try {
        ofstream f(LOG_FILE, ios::app);
        if (!f.is_open()) return;
        time_t t = time(nullptr);
        struct tm timeinfo;
#ifdef _WIN32
        localtime_s(&timeinfo, &t);
#else
        localtime_r(&t, &timeinfo);
#endif
        char buf[32];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &timeinfo);
        f << "[" << buf << "] " << message << "\n";
    }
    catch (...) {}
}

struct GameSettings {
    int    dungeonSize = 10;
    int    lives = 3;
    string difficulty = "Легко";
};

GameSettings settings;
stack<int>  sizeHistory;

bool isValidDungeonSize(int s) { return s >= 5 && s <= 100; }
bool isValidLives(int l) { return l >= 1 && l <= 10; }
bool isValidDifficulty(const string& d) {
    return d == "Легко" || d == "Средне" || d == "Сложно";
}

bool fileExists(const string& path) {
    ifstream f(path);
    return f.good();
}

bool saveSettings() {
    try {
        ofstream f(SETTINGS_FILE);
        if (!f.is_open()) throw runtime_error("Не открыт settings.txt");
        f << "dungeonSize=" << settings.dungeonSize << "\n";
        f << "lives=" << settings.lives << "\n";
        f << "difficulty=" << settings.difficulty << "\n";
        logMessage("Настройки сохранены");
        return true;
    }
    catch (const exception& e) {
        logMessage(string("Ошибка сохранения: ") + e.what());
        return false;
    }
}

bool loadSettings() {
    try {
        ifstream f(SETTINGS_FILE);
        if (!f.is_open()) throw runtime_error("Файл настроек не открывается");
        string line;
        while (getline(f, line)) {
            istringstream iss(line);
            string key;
            if (!getline(iss, key, '=')) continue;
            if (key == "dungeonSize") iss >> settings.dungeonSize;
            else if (key == "lives")       iss >> settings.lives;
            else if (key == "difficulty") {
                getline(iss, settings.difficulty);
                if (!settings.difficulty.empty() && settings.difficulty[0] == ' ')
                    settings.difficulty.erase(0, 1);
            }
        }
        logMessage("Настройки загружены");
        return true;
    }
    catch (const exception& e) {
        logMessage(string("Ошибка загрузки: ") + e.what());
        return false;
    }
}

void createDefaultSettingsFile() {
    GameSettings def;
    try {
        ofstream f(SETTINGS_FILE);
        if (!f.is_open()) throw runtime_error("Не создать settings.txt");
        f << "dungeonSize=" << def.dungeonSize << "\n";
        f << "lives=" << def.lives << "\n";
        f << "difficulty=" << def.difficulty << "\n";
        logMessage("Создан файл настроек по умолчанию");
    }
    catch (const exception& e) {
        logMessage(string("Ошибка создания файла: ") + e.what());
    }
}

class Weapon {
public:
    Weapon() : name_("Кулаки"), damage_(1), bonus_(0), equipped_(true) {}
    Weapon(const string& name, int damage, int bonus = 0)
        : name_(name), damage_(damage), bonus_(bonus), equipped_(false) {
    }

    string getName()      const { return name_; }
    int    getDamage()    const { return damage_; }
    int    getBonus()     const { return bonus_; }
    int    getTotal()     const { return damage_ + bonus_; }
    bool   isEquipped()   const { return equipped_; }
    void   setEquipped(bool e) { equipped_ = e; }

private:
    string name_;
    int damage_;
    int bonus_;
    bool equipped_;
};

class Character {
public:
    Character(const string& name = "Герой", int hp = 100, int baseDamage = 5,
        int smallPotions = 2, int largePotions = 1)
        : name_(name), hp_(hp), maxHp_(hp), baseDamage_(baseDamage),
        weapon_(), smallPotions_(smallPotions), largePotions_(largePotions),
        defensePct_(0), healBonus_(0), dodgePct_(0), regen_(0) {
    }

    string getName()      const { return name_; }
    int    getHp()        const { return hp_; }
    int    getMaxHp()     const { return maxHp_; }
    int    getBaseDamage() const { return baseDamage_; }
    bool   isAlive()      const { return hp_ > 0; }

    int getSmallPotions() const { return smallPotions_; }
    int getLargePotions() const { return largePotions_; }

    int getDefensePct() const { return defensePct_; }
    int getHealBonus()  const { return healBonus_; }
    int getDodgePct()   const { return dodgePct_; }
    int getRegen()      const { return regen_; }

    void setDefensePct(int v) { defensePct_ = v; }
    void setHealBonus(int v) { healBonus_ = v; }
    void setDodgePct(int v) { dodgePct_ = v; }
    void setRegen(int v) { regen_ = v; }

    void addDefense(int v) { defensePct_ = min(75, defensePct_ + v); }
    void addHealBonus(int v) { healBonus_ += v; }
    void addDodge(int v) { dodgePct_ = min(60, dodgePct_ + v); }
    void addRegen(int v) { regen_ += v; }

    int getTotalDamage() const {
        return baseDamage_ + weapon_.getTotal();
    }
    const Weapon& getWeapon() const { return weapon_; }

    void setHp(int h) { hp_ = max(0, min(maxHp_, h)); }
    void takeDamage(int dmg) { hp_ = max(0, hp_ - dmg); }
    void heal(int amount) { hp_ = min(maxHp_, hp_ + amount); }

    bool tryDodge() const { return (rand() % 100) < dodgePct_; }

    bool equipWeapon(const Weapon& w) {
        if (w.getDamage() <= 0) return false;
        weapon_ = w;
        weapon_.setEquipped(true);
        return true;
    }
    void unequipWeapon() { weapon_ = Weapon(); }

    bool useSmallPotion() {
        if (smallPotions_ <= 0) return false;
        --smallPotions_;
        heal(SMALL_POTION_HEAL + healBonus_);
        return true;
    }
    bool useLargePotion() {
        if (largePotions_ <= 0) return false;
        --largePotions_;
        heal(LARGE_POTION_HEAL + healBonus_);
        return true;
    }

    void addSmallPotion(int n = 1) { smallPotions_ = max(0, smallPotions_ + n); }
    void addLargePotion(int n = 1) { largePotions_ = max(0, largePotions_ + n); }

private:
    string name_;
    int hp_;
    int maxHp_;
    int baseDamage_;
    Weapon weapon_;
    int smallPotions_;
    int largePotions_;
    int defensePct_;
    int healBonus_;
    int dodgePct_;
    int regen_;
};

enum class ItemType { Weapon, Armor, Ring, Amulet, Boots };

class Item {
public:
    virtual ~Item() = default;
    virtual string  getName()        const = 0;
    virtual string  getDescription() const = 0;
    virtual ItemType getType()       const = 0;
    virtual string  applyTo(Character& c) const = 0;

    virtual int     getPower()       const { return 0; }
};

class WeaponItem : public Item {
public:
    WeaponItem(const string& n, int dmg, int bonus = 0)
        : name_(n), damage_(dmg), bonus_(bonus) {
    }

    string getName() const override { return name_; }
    string getDescription() const override {
        string s = "урон " + to_string(damage_);
        if (bonus_ > 0) s += ", бонус +" + to_string(bonus_);
        return s;
    }
    ItemType getType() const override { return ItemType::Weapon; }
    int getPower() const override { return damage_ + bonus_; }

    string applyTo(Character& c) const override {
        c.equipWeapon(Weapon(name_, damage_, bonus_));
        return "Экипировано: " + name_;
    }

private:
    string name_;
    int damage_, bonus_;
};

class ArmorItem : public Item {
public:
    ArmorItem(const string& n, int def) : name_(n), defense_(def) {}
    string getName() const override { return name_; }
    string getDescription() const override { return "защита +" + to_string(defense_) + "%"; }
    ItemType getType() const override { return ItemType::Armor; }
    string applyTo(Character& c) const override {
        c.addDefense(defense_);
        return "Защита +" + to_string(defense_) + "% (всего " + to_string(c.getDefensePct()) + "%)";
    }
private:
    string name_;
    int defense_;
};

class RingItem : public Item {
public:
    RingItem(const string& n, int healBonus) : name_(n), healBonus_(healBonus) {}
    string getName() const override { return name_; }
    string getDescription() const override { return "бонус лечения +" + to_string(healBonus_); }
    ItemType getType() const override { return ItemType::Ring; }
    string applyTo(Character& c) const override {
        c.addHealBonus(healBonus_);
        return "Бонус лечения +" + to_string(healBonus_) + " (всего +" + to_string(c.getHealBonus()) + ")";
    }
private:
    string name_;
    int healBonus_;
};

class AmuletItem : public Item {
public:
    AmuletItem(const string& n, int regen) : name_(n), regen_(regen) {}
    string getName() const override { return name_; }
    string getDescription() const override { return "регенерация " + to_string(regen_) + " HP/ход"; }
    ItemType getType() const override { return ItemType::Amulet; }
    string applyTo(Character& c) const override {
        c.addRegen(regen_);
        return "Регенерация +" + to_string(regen_) + " HP/ход";
    }
private:
    string name_;
    int regen_;
};

class BootsItem : public Item {
public:
    BootsItem(const string& n, int dodge) : name_(n), dodge_(dodge) {}
    string getName() const override { return name_; }
    string getDescription() const override { return "уклонение " + to_string(dodge_) + "%"; }
    ItemType getType() const override { return ItemType::Boots; }
    string applyTo(Character& c) const override {
        c.addDodge(dodge_);
        return "Уклонение +" + to_string(dodge_) + "% (всего " + to_string(c.getDodgePct()) + "%)";
    }
private:
    string name_;
    int dodge_;
};

class Monster {
public:
    Monster(const string& name, int hp, int damage)
        : name_(name), hp_(hp), maxHp_(hp), damage_(damage) {
    }
    virtual ~Monster() = default;

    string getName()   const { return name_; }
    int    getHp()     const { return hp_; }
    int    getMaxHp()  const { return maxHp_; }
    int    getDamage() const { return damage_; }
    bool   isAlive()   const { return hp_ > 0; }

    void takeDamage(int dmg) { hp_ = max(0, hp_ - dmg); }

    virtual vector<string> getArt() const {
        return {
            "  /\\                  /\\",
            " /  \\________________/  \\",
            " \\   \\              /   /",
            "  \\   \\    o    o  /   /",
            "   \\   \\     ^    /   /",
            "    \\___\\  / \\  /___/",
            "        \\_/   \\_/",
            "         |     |",
            "        /|     |\\",
            "       / |     | \\",
            "      |  |     |  |",
            "      |  |_____|  |",
            "       \\_________/",
            "            / \\",
            "           /   \\",
            "          *     *"
        };
    }

    virtual vector<string> performTurn(Character& player) {
        int d = dealDamage(player, damage_);
        if (d < 0) return { name_ + " атакует — вы уклонились!" };
        string log = name_ + " наносит " + to_string(d) + " урона.";
        if (player.getDefensePct() > 0 && d != damage_)
            log += " (защита -" + to_string(damage_ - d) + ")";
        return { log };
    }

    virtual bool tryRevive() { return false; }

    virtual unique_ptr<Item> rollDrop() const = 0;
    virtual double getSmallPotionChance() const { return 0.0; }
    virtual double getLargePotionChance() const { return 0.0; }

protected:
    int dealDamage(Character& player, int rawDamage) {
        if (player.tryDodge()) return -1;
        int reduced = rawDamage * (100 - player.getDefensePct()) / 100;
        player.takeDamage(reduced);
        return reduced;
    }

    string name_;
    int hp_;
    int maxHp_;
    int damage_;
};

class Goblin : public Monster {
public:
    Goblin() : Monster("Гоблин", 20, 5) {}

    vector<string> getArt() const override {
        return {
            "     /\\           /\\",
            "    /  \\_________/  \\",
            "   |    o         o   |",
            "   |        / \\       |",
            "    \\      /   \\     /",
            "     \\____/     \\___/",
            "          |     |",
            "         /|     |\\",
            "        / |     | \\",
            "       /  |     |  \\"
        };
    }

    vector<string> performTurn(Character& player) override {
        if (rand() % 100 < 30 && (player.getSmallPotions() + player.getLargePotions() > 0)) {
            if (player.getSmallPotions() > 0 &&
                (player.getLargePotions() == 0 || rand() % 2 == 0)) {
                player.addSmallPotion(-1);
                return { "Гоблин украл малое зелье!" };
            }
            else {
                player.addLargePotion(-1);
                return { "Гоблин украл большое зелье!" };
            }
        }
        return Monster::performTurn(player);
    }

    unique_ptr<Item> rollDrop() const override {
        if (rand() % 100 < 50)
            return make_unique<WeaponItem>("Кинжал гоблина", 5, 0);
        return nullptr;
    }
    double getSmallPotionChance() const override { return 0.30; }
    double getLargePotionChance() const override { return 0.05; }
};

class Skeleton : public Monster {
public:
    Skeleton() : Monster("Скелет", 30, 8), revived_(false) {}

    vector<string> getArt() const override {
        return {
            "        .-----. ",
            "       / o   o \\",
            "       |   ^   |",
            "       \\   -   /",
            "        \\_____/",
            "        /|   |\\",
            "       / |   | \\",
            "      |  |   |  |",
            "      |  |---|  |",
            "      |  |   |  |",
            "       \\ |   | /",
            "        \\|   |/",
            "         |   |",
            "        /     \\"
        };
    }

    bool tryRevive() override {
        if (!revived_ && rand() % 100 < 50) {
            revived_ = true;
            hp_ = maxHp_ / 2;
            return true;
        }
        return false;
    }

    unique_ptr<Item> rollDrop() const override {
        if (rand() % 100 < 40)
            return make_unique<ArmorItem>("Костяная броня", 5);
        return nullptr;
    }
    double getSmallPotionChance() const override { return 0.25; }
    double getLargePotionChance() const override { return 0.10; }

private:
    bool revived_;
};

class Orc : public Monster {
public:
    Orc() : Monster("Орк", 50, 12) {}

    vector<string> getArt() const override {
        return {
            "   _______________",
            "  /               \\",
            " |   o         o   |",
            " |        ^        |",
            " |      /   \\      |",
            "  \\    / \\ / \\    /",
            "   \\__/   V   \\__/",
            "      |         |",
            "     /|         |\\",
            "    / |         | \\",
            "   |  |         |  |",
            "   |  |         |  |",
            "   |  |         |  |",
            "    \\ |         | /",
            "     \\|         |/"
        };
    }

    vector<string> performTurn(Character& player) override {
        if (rand() % 100 < 30) {
            int d = dealDamage(player, damage_ * 2);
            if (d < 0) return { "Орк замахивается — вы уклонились!" };
            return { "Орк наносит Сокрушительный удар: " + to_string(d) + " урона!" };
        }
        return Monster::performTurn(player);
    }

    unique_ptr<Item> rollDrop() const override {
        if (rand() % 100 < 40) {
            if (rand() % 2) return make_unique<WeaponItem>("Топор орка", 12, 2);
            return make_unique<ArmorItem>("Латы орка", 10);
        }
        return nullptr;
    }
    double getSmallPotionChance() const override { return 0.20; }
    double getLargePotionChance() const override { return 0.15; }
};

class DarkMage : public Monster {
public:
    DarkMage() : Monster("Тёмный маг", 40, 15) {}

    vector<string> getArt() const override {
        return {
            "          /\\",
            "         /  \\",
            "        / /\\ \\",
            "       / /  \\ \\",
            "      /_/    \\_\\",
            "     |  o    o  |",
            "     |    __    |",
            "     |   /  \\   |",
            "     |   \\__/   |",
            "    /|\\        /|\\",
            "   / | \\      / | \\",
            "  |  |  |    |  |  |",
            "  |  |  |    |  |  |",
            "  |  |  |    |  |  /",
            "   \\  \\  \\  /  /  /",
            "    \\  \\  \\/  /  /",
            "        |    |",
            "       /      \\"
        };
    }

    vector<string> performTurn(Character& player) override {
        if (rand() % 100 < 40) {
            int d = dealDamage(player, damage_);
            if (d < 0) return { "Тёмный маг кастует — вы уклонились!" };
            int steal = d / 2;
            hp_ = min(maxHp_, hp_ + steal);
            return { "Тёмный маг высасывает жизнь: " + to_string(d) +
                     " урона, восстанавливает " + to_string(steal) + " HP" };
        }
        return Monster::performTurn(player);
    }

    unique_ptr<Item> rollDrop() const override {
        if (rand() % 100 < 50) {
            if (rand() % 2) return make_unique<AmuletItem>("Амулет тьмы", 2);
            return make_unique<RingItem>("Проклятое кольцо", 10);
        }
        return nullptr;
    }
    double getSmallPotionChance() const override { return 0.15; }
    double getLargePotionChance() const override { return 0.25; }
};

class Dragon : public Monster {
public:
    Dragon() : Monster("Дракончик", 80, 20) {}

    vector<string> getArt() const override {
        return {
            "  /\\                  /\\",
            " /  \\________________/  \\",
            " \\   \\              /   /",
            "  \\   \\    o    o  /   /",
            "   \\   \\     ^    /   /",
            "    \\___\\  / \\  /___/",
            "        \\_/   \\_/",
            "         |     |",
            "        /|     |\\",
            "       / |     | \\",
            "      |  |     |  |",
            "      |  |_____|  |",
            "       \\_________/",
            "            / \\",
            "           /   \\",
            "          *     *"
        };
    }

    vector<string> performTurn(Character& player) override {
        if (rand() % 100 < 40) {
            int d = dealDamage(player, damage_ * 3 / 2);
            if (d < 0) return { "Дракон дышит огнём — вы уклонились!" };
            return { "Дракон дышит огнём: " + to_string(d) + " урона!" };
        }
        return Monster::performTurn(player);
    }

    unique_ptr<Item> rollDrop() const override {
        if (rand() % 100 < 60) {
            if (rand() % 2) return make_unique<WeaponItem>("Клык дракона", 18, 3);
            return make_unique<BootsItem>("Сапоги дракона", 15);
        }
        return nullptr;
    }
    double getSmallPotionChance() const override { return 0.20; }
    double getLargePotionChance() const override { return 0.20; }
};

unique_ptr<Monster> spawnRandomMonster() {
    switch (rand() % 5) {
    case 0: return make_unique<Goblin>();
    case 1: return make_unique<Skeleton>();
    case 2: return make_unique<Orc>();
    case 3: return make_unique<DarkMage>();
    default: return make_unique<Dragon>();
    }
}

bool saveGameToFile(const string& path, const Character& player,
    int currentRoom, int totalRooms) {
    try {
        ofstream f(path);
        if (!f.is_open()) throw runtime_error("Не открыть файл сохранения");

        f << "version" << SAVE_SEPARATOR << PROGRAM_VERSION << "\n";
        f << "player" << SAVE_SEPARATOR << player.getName()
            << SAVE_SEPARATOR << player.getHp()
            << SAVE_SEPARATOR << player.getMaxHp()
            << SAVE_SEPARATOR << player.getBaseDamage()
            << SAVE_SEPARATOR << player.getDefensePct()
            << SAVE_SEPARATOR << player.getHealBonus()
            << SAVE_SEPARATOR << player.getDodgePct()
            << SAVE_SEPARATOR << player.getRegen() << "\n";

        const Weapon& w = player.getWeapon();
        f << "weapon" << SAVE_SEPARATOR << w.getName()
            << SAVE_SEPARATOR << w.getDamage()
            << SAVE_SEPARATOR << w.getBonus() << "\n";

        f << "potions" << SAVE_SEPARATOR << player.getSmallPotions()
            << SAVE_SEPARATOR << player.getLargePotions() << "\n";

        f << "progress" << SAVE_SEPARATOR << currentRoom
            << SAVE_SEPARATOR << totalRooms << "\n";

        logMessage("Игра сохранена: " + path);
        return true;
    }
    catch (const exception& e) {
        logMessage(string("Ошибка сохранения: ") + e.what());
        return false;
    }
}

bool loadGameFromFile(const string& path, Character& player,
    int& currentRoom, int& totalRooms) {
    try {
        ifstream f(path);
        if (!f.is_open()) throw runtime_error("Файл сохранения не открывается");

        string name = "Герой";
        int hp = 100, maxHp = 100, baseDamage = 5;
        int defensePct = 0, healBonus = 0, dodgePct = 0, regen = 0;
        Weapon weapon;
        int smallPots = 0, largePots = 0;
        int curRoom = 1, totRooms = 10;

        string line;
        while (getline(f, line)) {
            if (line.empty()) continue;
            istringstream iss(line);
            string key, s;
            if (!getline(iss, key, SAVE_SEPARATOR)) continue;

            if (key == "player") {
                getline(iss, name, SAVE_SEPARATOR);
                getline(iss, s, SAVE_SEPARATOR); hp = stoi(s);
                getline(iss, s, SAVE_SEPARATOR); maxHp = stoi(s);
                getline(iss, s, SAVE_SEPARATOR); baseDamage = stoi(s);
                getline(iss, s, SAVE_SEPARATOR); defensePct = stoi(s);
                getline(iss, s, SAVE_SEPARATOR); healBonus = stoi(s);
                getline(iss, s, SAVE_SEPARATOR); dodgePct = stoi(s);
                getline(iss, s);                 regen = stoi(s);
            }
            else if (key == "weapon") {
                string wname; int wdmg = 1, wbon = 0;
                getline(iss, wname, SAVE_SEPARATOR);
                getline(iss, s, SAVE_SEPARATOR); wdmg = stoi(s);
                getline(iss, s);                 wbon = stoi(s);
                weapon = Weapon(wname, wdmg, wbon);
            }
            else if (key == "potions") {
                getline(iss, s, SAVE_SEPARATOR); smallPots = stoi(s);
                getline(iss, s);                 largePots = stoi(s);
            }
            else if (key == "progress") {
                getline(iss, s, SAVE_SEPARATOR); curRoom = stoi(s);
                getline(iss, s);                 totRooms = stoi(s);
            }
        }

        player = Character(name, maxHp, baseDamage, smallPots, largePots);
        player.setHp(hp);
        player.setDefensePct(defensePct);
        player.setHealBonus(healBonus);
        player.setDodgePct(dodgePct);
        player.setRegen(regen);
        player.equipWeapon(weapon);

        currentRoom = curRoom;
        totalRooms = totRooms;

        logMessage("Игра загружена: " + path);
        return true;
    }
    catch (const exception& e) {
        logMessage(string("Ошибка загрузки: ") + e.what());
        return false;
    }
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

int readInt(const string& prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) return value;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Ошибка: необходимо ввести число!\n";
    }
}

void waitForEnter() {
    cout << "\nНажмите Enter для возврата в меню...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void showMainMenu() {
    cout << "\n ПРИКЛЮЧЕНИЕ В ПОДЗЕМЕЛЬЕ (v" << PROGRAM_VERSION << ")\n";
    cout << MENU_START_GAME << ". Начать игру\n";
    cout << MENU_LOAD_GAME << ". Загрузить игру\n";
    cout << MENU_SETTINGS << ". Настройки\n";
    cout << MENU_ABOUT << ". О программе\n";
    cout << MENU_EXIT << ". Выход\n";
}

void showSettingsMenu() {
    cout << "\n НАСТРОЙКИ \n";
    cout << SET_DIFFICULTY << ". Уровень сложности (текущий: "
        << settings.difficulty << ")\n";
    cout << SET_DUNGEON_SIZE << ". Величина подземелья (текущая: "
        << settings.dungeonSize << ")\n";
    cout << SET_LIVES << ". Количество жизней (текущее: "
        << settings.lives << ")\n";
    cout << SET_ROLLBACK_SIZE << ". Вернуть предыдущий размер (в истории: "
        << sizeHistory.size() << ")\n";
    cout << SET_BACK << ". Назад в главное меню\n";
}

void showPlayerStats(const Character& p) {
    cout << "    HP: " << p.getHp() << "/" << p.getMaxHp() << "\n";
    cout << "    Урон: " << p.getTotalDamage()
        << " (база " << p.getBaseDamage()
        << " + оружие " << p.getWeapon().getTotal() << ")\n";
    cout << "    Оружие: " << p.getWeapon().getName() << "\n";
    cout << "    Защита: " << p.getDefensePct() << "%"
        << "   Уклонение: " << p.getDodgePct() << "%"
        << "   Лечение+: " << p.getHealBonus()
        << "   Реген: " << p.getRegen() << "\n";
    cout << "    Малых зелий: " << p.getSmallPotions()
        << "   Больших зелий: " << p.getLargePotions() << "\n";
}

bool fight(Character& player, Monster& monster) {
    cout << "\n=== Бой: " << player.getName()
        << " vs " << monster.getName() << " ===\n";
    logMessage("Бой: " + player.getName() + " vs " + monster.getName());

    cout << "\n";
    for (const auto& line : monster.getArt())
        cout << "    " << line << "\n";
    cout << "\n";

    while (player.isAlive() && monster.isAlive()) {
        if (player.getRegen() > 0) {
            int before = player.getHp();
            player.heal(player.getRegen());
            int healed = player.getHp() - before;
            if (healed > 0)
                cout << "[Регенерация: +" << healed << " HP]\n";
        }

        cout << "\n" << player.getName()
            << " HP: " << player.getHp() << "/" << player.getMaxHp()
            << "   |   " << monster.getName()
            << " HP: " << monster.getHp() << "/" << monster.getMaxHp() << "\n";

        int smallNominal = SMALL_POTION_HEAL + player.getHealBonus();
        int largeNominal = LARGE_POTION_HEAL + player.getHealBonus();

        cout << "1. Атаковать\n";
        cout << "2. Малое зелье  (+" << smallNominal << " HP) ["
            << player.getSmallPotions() << " шт]\n";
        cout << "3. Большое зелье (+" << largeNominal << " HP) ["
            << player.getLargePotions() << " шт]\n";
        cout << "4. Бежать\n";

        int choice = readInt("Действие: ");
        if (choice == 1) {
            int dmg = player.getTotalDamage();
            monster.takeDamage(dmg);
            cout << "Вы нанесли " << dmg << " урона.\n";
            logMessage("Игрок нанёс " + to_string(dmg));

            if (!monster.isAlive() && monster.tryRevive()) {
                cout << ">>> " << monster.getName()
                    << " восстаёт из мёртвых! HP: " << monster.getHp() << "\n";
                logMessage(monster.getName() + " воскрес");
            }
        }
        else if (choice == 2) {
            if (!player.useSmallPotion()) {
                cout << "У вас нет малых зелий!\n";
                continue;
            }
            cout << "Вы выпили малое зелье (+" << smallNominal
                << " HP). Осталось: " << player.getSmallPotions() << "\n";
            logMessage("Игрок выпил малое зелье");
        }
        else if (choice == 3) {
            if (!player.useLargePotion()) {
                cout << "У вас нет больших зелий!\n";
                continue;
            }
            cout << "Вы выпили большое зелье (+" << largeNominal
                << " HP). Осталось: " << player.getLargePotions() << "\n";
            logMessage("Игрок выпил большое зелье");
        }
        else if (choice == 4) {
            cout << "Вы сбежали!\n";
            logMessage("Игрок сбежал");
            return false;
        }
        else {
            cout << "Нет такого действия!\n";
            continue;
        }

        if (!monster.isAlive()) break;

        auto msgs = monster.performTurn(player);
        for (const auto& m : msgs) {
            cout << ">>> " << m << "\n";
            logMessage(m);
        }
    }

    if (player.isAlive()) {
        cout << "\n>>> ПОБЕДА! " << monster.getName() << " повержен.\n";
        logMessage("Победа над " + monster.getName());

        auto drop = monster.rollDrop();
        if (drop) {
            cout << "Выпало: " << drop->getName()
                << " (" << drop->getDescription() << ")\n";

            if (drop->getType() == ItemType::Weapon) {
                cout << "Текущее оружие: " << player.getWeapon().getName()
                    << " (урон " << player.getWeapon().getTotal() << ")\n";
                int eq = readInt("Экипировать? (1 - да, 2 - нет): ");
                if (eq == 1) {
                    cout << ">>> " << drop->applyTo(player) << "\n";
                    logMessage("Экипировано: " + drop->getName());
                }
            }
            else {
                cout << ">>> " << drop->applyTo(player) << "\n";
                logMessage("Подобран предмет: " + drop->getName());
            }
        }
        else {
            cout << "Предмет не выпал.\n";
        }

        if ((rand() % 100) < (int)(monster.getSmallPotionChance() * 100)) {
            player.addSmallPotion(1);
            cout << "Выпало МАЛОЕ зелье! Теперь: "
                << player.getSmallPotions() << "\n";
            logMessage("Выпало малое зелье");
        }
        if ((rand() % 100) < (int)(monster.getLargePotionChance() * 100)) {
            player.addLargePotion(1);
            cout << "Выпало БОЛЬШОЕ зелье! Теперь: "
                << player.getLargePotions() << "\n";
            logMessage("Выпало большое зелье");
        }
        return true;
    }

    cout << "\n>>> ВЫ ПОГИБЛИ...\n";
    logMessage("Игрок погиб");
    return false;
}

enum class BetweenRoomResult { Continue, Quit };

BetweenRoomResult showBetweenRoomMenu(Character& player,
    int nextRoom, int totalRooms) {
    while (true) {
        cout << "\n--- Между комнатами ---\n";
        showPlayerStats(player);
        cout << "Следующая комната: " << nextRoom << "/" << totalRooms << "\n";
        cout << "1. Продолжить\n";
        cout << "2. Сохранить игру вручную (" << SAVE_FILE << ")\n";
        cout << "3. Выйти в главное меню\n";

        int c = readInt("Действие: ");
        if (c == 1) return BetweenRoomResult::Continue;
        if (c == 2) {
            if (saveGameToFile(SAVE_FILE, player, nextRoom, totalRooms))
                cout << "Игра сохранена в " << SAVE_FILE << "\n";
            else
                cout << "Ошибка сохранения!\n";
        }
        else if (c == 3) return BetweenRoomResult::Quit;
        else cout << "Нет такого действия!\n";
    }
}

void runDungeon(Character& player, int totalRooms, int startRoom = 1) {
    for (int room = startRoom; room <= totalRooms && player.isAlive(); ++room) {
        cout << "\n=========== Комната " << room << "/" << totalRooms
            << " ===========\n";

        auto monster = spawnRandomMonster();
        cout << "На вас нападает: " << monster->getName() << "\n";

        bool victory = fight(player, *monster);

        if (!player.isAlive()) {
            cout << "Игра окончена на комнате " << room << "\n";
            remove(AUTOSAVE_FILE.c_str());
            return;
        }

        if (victory) {
            if (room < totalRooms) {
                if (saveGameToFile(AUTOSAVE_FILE, player, room + 1, totalRooms))
                    cout << "[Автосохранение: комната " << (room + 1)
                    << "/" << totalRooms << "]\n";
            }
            else {
                cout << "\n ВЫ ПРОШЛИ ПОДЗЕМЕЛЬЕ!\n";
                remove(AUTOSAVE_FILE.c_str());
                return;
            }
        }

        if (room < totalRooms) {
            auto r = showBetweenRoomMenu(player, room + 1, totalRooms);
            if (r == BetweenRoomResult::Quit) return;
        }
    }
}

void startGame() {
    cout << "\n>>> Игра началась!\n";
    cout << "    Сложность: " << settings.difficulty << "\n";
    cout << "    Размер подземелья: " << settings.dungeonSize << "\n";
    cout << "    Жизней: " << settings.lives << "\n";

    int baseDamage = 10;
    int startSmall = 3, startLarge = 2;
    if (settings.difficulty == "Средне") { baseDamage = 7; startSmall = 2; startLarge = 1; }
    if (settings.difficulty == "Сложно") { baseDamage = 5; startSmall = 1; startLarge = 1; }

    cout << "    Стартовые зелья: малых " << startSmall
        << ", больших " << startLarge << "\n";

    Character player("Герой", settings.lives * 50, baseDamage,
        startSmall, startLarge);

    if (saveGameToFile(AUTOSAVE_FILE, player, 1, settings.dungeonSize))
        cout << "[Автосохранение при входе в подземелье]\n";

    runDungeon(player, settings.dungeonSize);
}

void loadGame() {
    bool hasSave = fileExists(SAVE_FILE);
    bool hasAuto = fileExists(AUTOSAVE_FILE);

    if (!hasSave && !hasAuto) {
        cout << "Нет доступных сохранений.\n";
        return;
    }

    string path;
    if (hasSave && hasAuto) {
        cout << "Найдены оба сохранения:\n";
        cout << "1. " << SAVE_FILE << " (обычное)\n";
        cout << "2. " << AUTOSAVE_FILE << " (автосохранение)\n";
        int c = readInt("Какое загрузить? ");
        path = (c == 2) ? AUTOSAVE_FILE : SAVE_FILE;
    }
    else if (hasSave) {
        cout << "Найдено обычное сохранение. Загружаем...\n";
        path = SAVE_FILE;
    }
    else {
        cout << "Найдено автосохранение. Загружаем...\n";
        path = AUTOSAVE_FILE;
    }

    Character player;
    int curRoom = 1, totRooms = 10;
    if (!loadGameFromFile(path, player, curRoom, totRooms)) {
        cout << "Ошибка загрузки!\n";
        return;
    }

    cout << "\n>>> Игра загружена!\n";
    showPlayerStats(player);
    cout << "    Комната: " << curRoom << "/" << totRooms << "\n";

    runDungeon(player, totRooms, curRoom);
}

void showAbout() {
    cout << "\n О ПРОГРАММЕ \n";
    cout << "Название: Приключение в подземелье\n";
    cout << "Версия:   " << PROGRAM_VERSION << "\n";
    cout << "Студент:  " << STUDENT_NAME << "\n";
    cout << "\nОсобенности версии:\n";
    cout << " - 5 классов монстров с уникальными действиями\n";
    cout << " - 5 типов предметов (Weapon/Armor/Ring/Amulet/Boots)\n";
    cout << " - ASCII-визуализация каждого монстра\n";
    cout << " - Сохранение/загрузка + автосохранение\n";
}

void openSettings() {
    int choice = 0;
    while (true) {
        clearScreen();
        showSettingsMenu();
        choice = readInt("Выберите параметр: ");

        switch (choice) {
        case SET_DIFFICULTY: {
            int d = readInt("1 - Легко, 2 - Средне, 3 - Сложно. Ваш выбор: ");
            string diff = (d == 1) ? "Легко" : (d == 2) ? "Средне" : (d == 3) ? "Сложно" : "";
            if (isValidDifficulty(diff)) {
                settings.difficulty = diff; saveSettings();
                cout << "Сложность сохранена.\n";
            }
            else cout << "Ошибка ввода!\n";
            waitForEnter(); break;
        }
        case SET_DUNGEON_SIZE: {
            int s = readInt("Введите величину подземелья (5..100): ");
            if (isValidDungeonSize(s)) {
                sizeHistory.push(settings.dungeonSize);
                settings.dungeonSize = s; saveSettings();
                cout << "Размер сохранён.\n";
            }
            else cout << "Ошибка ввода! Допустимо 5..100.\n";
            waitForEnter(); break;
        }
        case SET_LIVES: {
            int l = readInt("Введите количество жизней (1..10): ");
            if (isValidLives(l)) {
                settings.lives = l; saveSettings();
                cout << "Жизни сохранены.\n";
            }
            else cout << "Ошибка ввода! Допустимо 1..10.\n";
            waitForEnter(); break;
        }
        case SET_ROLLBACK_SIZE: {
            if (!sizeHistory.empty()) {
                settings.dungeonSize = sizeHistory.top();
                sizeHistory.pop(); saveSettings();
                cout << "Размер возвращён к " << settings.dungeonSize << "\n";
            }
            else cout << "История пуста!\n";
            waitForEnter(); break;
        }
        case SET_BACK: return;
        default:
            cout << "Ошибка: такого пункта нет!\n";
            waitForEnter();
        }
    }
}

int main() {
    setlocale(LC_ALL, "Russian");
    srand(static_cast<unsigned>(time(nullptr)));
    logMessage("Программа запущена (v" + PROGRAM_VERSION + ")");

    if (!fileExists(SETTINGS_FILE)) {
        cout << "Файл настроек не найден. Создаётся по умолчанию...\n";
        createDefaultSettingsFile();
    }
    loadSettings();

    if (fileExists(AUTOSAVE_FILE)) {
        clearScreen();
        cout << "Найдено автосохранение предыдущей игры.\n";
        cout << "1. Продолжить\n2. В главное меню\n";
        if (readInt("Выбор: ") == 1) {
            Character p;
            int c = 1, t = 10;
            if (loadGameFromFile(AUTOSAVE_FILE, p, c, t)) {
                cout << "Продолжаем с комнаты " << c << "/" << t << "\n";
                runDungeon(p, t, c);
                waitForEnter();
            }
        }
    }

    int choice = 0;
    while (true) {
        clearScreen();
        showMainMenu();
        choice = readInt("Введите номер пункта меню: ");

        switch (choice) {
        case MENU_START_GAME: clearScreen(); startGame();    waitForEnter(); break;
        case MENU_LOAD_GAME:  clearScreen(); loadGame();     waitForEnter(); break;
        case MENU_SETTINGS:   clearScreen(); openSettings(); break;
        case MENU_ABOUT:      clearScreen(); showAbout();    waitForEnter(); break;
        case MENU_EXIT:
            clearScreen();
            logMessage("Программа завершена");
            cout << "\nВыход из программы. До свидания!\n";
            return 0;
        default:
            cout << "\nОшибка: такого пункта нет!\n";
            waitForEnter();
        }
    }
}