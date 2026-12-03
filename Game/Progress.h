#pragma once
#include <string>
#include "../Model/DynArray.h"

// Progress: best stars per mission, saved as plain text ("2.1 3" per line).
class Progress {
public:
    void reset(int levelCount);
    void load(const std::string& path, const DynArray<std::string>& ids);
    bool save(const std::string& path, const DynArray<std::string>& ids) const;

    int stars(int level) const;
    void record(int level, int starsEarned);   // keeps the best result
    bool unlocked(int level) const;            // first mission, or the one before it is cleared
    int totalStars() const;

private:
    DynArray<int> best;
};
