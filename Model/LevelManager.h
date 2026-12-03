#pragma once
#include <string>
#include "DynArray.h"
#include "Level.h"

class JsonValue;

// LevelManager loads the ten campaign missions from levels/act1.json ... act5.json
// and checks that each one makes sense for its algorithm.
class LevelManager {
public:
    static const int ACTS = 5;
    static const int MAP_WIDTH = 800;    // level coordinates live on an 800 x 560 map
    static const int MAP_HEIGHT = 560;

    // Loads every act file in the folder. Returns false and fills 'error' on the first problem.
    bool loadFolder(const std::string& folder, std::string& error);
    // Adds the levels of one act file's text.
    bool loadText(const std::string& text, std::string& error);

    int count() const;
    const Level& level(int index) const;
    int find(const std::string& id) const;   // -1 if not found

    static bool readFile(const std::string& path, std::string& text);

private:
    DynArray<Level> levels;

    bool readLevel(const JsonValue& item, const std::string& act, Level& level, std::string& error);
    bool checkLevel(const Level& level, std::string& error);
};
