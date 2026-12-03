#pragma once
#include <SFML/Graphics/Color.hpp>
#include "../Model/GraphAlgorithms.h"

// Theme: every colour of the noir comic look in one place (static functions, no global variables).
class Theme {
public:
    // Virtual screen size. The window scales this with letterboxing.
    static const int WIDTH = 1280;
    static const int HEIGHT = 720;

    static sf::Color ink() { return sf::Color(10, 10, 14); }
    static sf::Color night() { return sf::Color(11, 12, 18); }
    static sf::Color sky() { return sf::Color(24, 27, 46); }
    static sf::Color skyline() { return sf::Color(22, 25, 37); }
    static sf::Color skylineFar() { return sf::Color(33, 37, 56); }
    static sf::Color panel() { return sf::Color(20, 22, 32); }
    static sf::Color panelLight() { return sf::Color(31, 34, 48); }
    static sf::Color road() { return sf::Color(44, 48, 66); }
    static sf::Color block() { return sf::Color(29, 32, 45); }
    static sf::Color paper() { return sf::Color(242, 234, 216); }
    static sf::Color paperDark() { return sf::Color(214, 204, 182); }
    static sf::Color white() { return sf::Color(250, 248, 240); }
    static sf::Color text() { return sf::Color(236, 230, 214); }
    static sf::Color muted() { return sf::Color(150, 156, 176); }
    static sf::Color yellow() { return sf::Color(255, 210, 63); }
    static sf::Color siren() { return sf::Color(224, 38, 43); }
    static sf::Color police() { return sf::Color(43, 92, 255); }
    static sf::Color window() { return sf::Color(255, 205, 110); }

    // State colours from the PDF's visual conventions.
    static sf::Color unseen() { return sf::Color(154, 159, 176); }
    static sf::Color frontier() { return sf::Color(77, 141, 255); }
    static sf::Color current() { return sf::Color(255, 210, 63); }
    static sf::Color done() { return sf::Color(47, 181, 154); }
    static sf::Color accepted() { return sf::Color(92, 204, 96); }
    static sf::Color rejected() { return sf::Color(232, 58, 68); }

    static sf::Color mark(int markValue) {
        if (markValue == Mark::FRONTIER) return frontier();
        if (markValue == Mark::CURRENT) return current();
        if (markValue == Mark::DONE) return done();
        if (markValue == Mark::ACCEPTED) return accepted();
        if (markValue == Mark::REJECTED) return rejected();
        return unseen();
    }

    // Second cue next to the colour, so colour is never the only signal.
    static const char* markWord(int markValue) {
        if (markValue == Mark::FRONTIER) return "WAITING";
        if (markValue == Mark::CURRENT) return "NOW";
        if (markValue == Mark::DONE) return "DONE";
        if (markValue == Mark::ACCEPTED) return "OK";
        if (markValue == Mark::REJECTED) return "X";
        return "";
    }

    static sf::Color withAlpha(sf::Color colour, int alpha) {
        if (alpha < 0) alpha = 0;
        if (alpha > 255) alpha = 255;
        colour.a = (unsigned char)alpha;
        return colour;
    }

    static sf::Color mix(sf::Color a, sf::Color b, float t) {
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        return sf::Color((unsigned char)(a.r + (b.r - a.r) * t), (unsigned char)(a.g + (b.g - a.g) * t),
                         (unsigned char)(a.b + (b.b - a.b) * t), (unsigned char)(a.a + (b.a - a.a) * t));
    }
};
