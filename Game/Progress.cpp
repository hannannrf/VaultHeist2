#include "Progress.h"
#include <fstream>

using namespace std;

void Progress::reset(int levelCount) {
    best.clear();
    best.resize(levelCount, 0);
}

void Progress::load(const string& path, const DynArray<string>& ids) {
    ifstream file(path);
    string id;
    int value;
    while (file >> id >> value) {
        int index = ids.indexOf(id);
        if (index != -1 && value >= 0 && value <= 3) {
            best[index] = value;
        }
    }
}

bool Progress::save(const string& path, const DynArray<string>& ids) const {
    ofstream file(path);
    if (!file) {
        return false;
    }
    for (int i = 0; i < best.size(); i++) {
        file << ids[i] << " " << best[i] << "\n";
    }
    return true;
}

int Progress::stars(int level) const {
    return best[level];
}

void Progress::record(int level, int starsEarned) {
    if (starsEarned > best[level]) {
        best[level] = starsEarned;
    }
}

bool Progress::unlocked(int level) const {
    return level == 0 || best[level - 1] > 0;
}

int Progress::totalStars() const {
    int total = 0;
    for (int i = 0; i < best.size(); i++) {
        total += best[i];
    }
    return total;
}
