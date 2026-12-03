// Vault Heist: The Escape Network. Graph algorithms as a noir heist game (C++ and SFML 3).
//   EscapeNetwork                 play the game
//   EscapeNetwork --selftest DIR  play every mission automatically and save screenshots to DIR
#include <string>
#include "Game.h"

using namespace std;

int main(int argc, char** argv) {
    // Game is big (fonts, textures, levels), so it lives on the heap, not the stack.
    Game* game = new Game();
    int code = 0;
    if (argc >= 2 && string(argv[1]) == "--selftest") {
        string folder = "selftest";
        if (argc >= 3) {
            folder = argv[2];
        }
        code = game->selfTest(folder);
    } else {
        code = game->run();
    }
    delete game;
    return code;
}
