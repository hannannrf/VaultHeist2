#pragma once
// Rng: simple seeded random number generator (xorshift).
// Each level has its own seed, so the same level always gives the same tree.

class Rng {
public:
    Rng() {
        state = 12345;
    }

    Rng(unsigned int seed) {
        setSeed(seed);
    }

    void setSeed(unsigned int seed) {
        if (seed == 0) {
            seed = 12345;
        }
        state = seed;
    }

    unsigned int next() {
        state = state ^ (state << 13);
        state = state ^ (state >> 17);
        state = state ^ (state << 5);
        return state;
    }

    // Random number from low to high (both included).
    int range(int low, int high) {
        if (high <= low) {
            return low;
        }
        unsigned int span = high - low + 1;
        return low + (int)(next() % span);
    }

private:
    unsigned int state;
};
