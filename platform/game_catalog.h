// The collection's display order is independent of playable core order.
#pragma once
#include <array>

namespace mino {

struct GuideFormat {
    int pages; // Includes the cover.
    float coverAspect = 2.f / 3.f;
    float insideAspect = 2.f / 3.f;
};

struct CatalogGame {
    const char *id;
    const char *title;
    const char *atlas;
    const char *label1;
    const char *label2;
    const char *monogram; // Fallback when the game icon is unavailable.
    GuideFormat guide;
};

inline constexpr std::array<CatalogGame, 9> kGameCatalog = {{
    {"minorescue", "Minotaur Rescue", "spacewars.png", "Minotaur", "Rescue", "MR", {11}},
    {"minotron", "Minotron: 2112", "minotron.png", "Minotron:", "2112", "MT", {12}},
    {"deflex", "Deflex", "deflex.png", "Deflex", "", "DF", {13}},
    {"goatup", "Goat Up", "goat.png", "Goat Up", "", "GU", {6}},
    {"minos", "Caverns of Minos", "minos.png", "Caverns of", "Minos", "CM", {5}},
    {"gridrunner", "Gridrunner", "gridrunner.png", "Gridrunner", "", "GR", {10, .75f, 5.f / 7.f}},
    {"fiveaday", "Five A Day", "tp.png", "Five A Day", "", "5D", {8}},
    {"superoxwars", "Super Ox Wars", "sf.png", "Super Ox", "Wars", "OX", {9, 1122.f / 1402.f, .75f}},
    {"goatup2", "Goat Up 2", "grunt.png", "Goat Up 2", "", "G2", {11, .75f, 300.f / 424.f}},
}};

constexpr int longestGuidePages() {
    int pages = 0;
    for (const auto &game : kGameCatalog)
        if (game.guide.pages > pages)
            pages = game.guide.pages;
    return pages;
}

} // namespace mino
