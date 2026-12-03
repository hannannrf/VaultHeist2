// Vault Heist: The Escape Network. Graph algorithms as a noir heist game (C++ and SFML 3).
//   EscapeNetwork                 play the game
//   EscapeNetwork --selftest DIR  play every mission automatically and save screenshots to DIR
//   EscapeNetwork --demo DIR      record a demo run (video frames and audio.wav) into DIR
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
    } else if (argc >= 3 && string(argv[1]) == "--demo") {
        code = game->demo(argv[2]);
    } else {
        code = game->run();
    }
    delete game;
    return code;
}
