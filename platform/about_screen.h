#pragma once
#include "build_info.h"
#include "game_catalog.h"
#include "launcher_layout.h"
#include <algorithm>
namespace mino {
inline constexpr const char *kDonationUrl = "http://www.minotaurproject.co.uk/Minotaur/donate.php";
struct AboutSection {
    const char *text;
    bool bold;
    float size;
};
inline constexpr AboutSection kAboutSections[] = {
    {"Minotaur Project: Llamasoft iOS Archive", true, 21},
    {"Version " MINO_RELEASE_VERSION, false, 17},
    {"About The Minotaur Project:", true, 17},
    {"Between 2011 and 2013, Llamasoft released nine classic titles for iOS (iPhone/iPad/iPod "
     "Touch), with each title serving as an homage to a different platform or era of classic "
     "gaming. Though beloved by fans, they were de-listed in 2016 as they were no longer "
     "considered commercially viable to maintain.",
     false, 17},
    {"About OpenMinotaur:", true, 17},
    {"OpenMinotaur is a decompilation and documentation project that rebuilds the nine original "
     "Minotaur Project titles as portable, native C++, and updates them to support a wider range "
     "of modern inputs and displays, alongside minor bugfixes, and UX adjustments to accommodate "
     "end-to-end play on a wider range of configurations. It aims to preserve and future-proof "
     "these titles so they can be enjoyed as hardware and operating systems evolve.",
     false, 17},
    {"About iOX:", true, 17},
    {"iOX unifies the Minotaur Collection as a single, polished compilation, with dynamic menus, "
     "advanced display options, screen filters, control options, and achievement tracking, with "
     "a cheeky retro-mobile interface packed with nostalgic skeuomorphisms.",
     false, 17},
    {"About Llamasoft:", true, 17},
    {"Llamasoft has been developing games since 1982, first as a solo dev and later as a two-man "
     "unit. All titles are copyright Jeff Minter and Ivan Zorzin. The author of iOX, Travis Fahs, "
     "releases his contribution free to any who wish to use or modify it.",
     false, 17},
    {"The titles included are no longer supported or sold by Llamasoft, but if you enjoyed them, "
     "they would appreciate a donation using the button below:",
     false, 17},
};
struct AboutLayout {
    MenuRect panel, header, back, body, donate;
    explicit AboutLayout(const LauncherLayout &l, bool guide = false) {
        panel = {0, LauncherLayout::statusBarHeight, l.width,
                 l.height - LauncherLayout::statusBarHeight - 28};
        header = {panel.x, panel.y, panel.w, 43};
        back = {18, panel.y + 8, 84, 27};
        body = {panel.x + 16, panel.y + 60, panel.w - 38, panel.h - (guide ? 78.f : 132.f)};
        donate = {panel.cx() - 100, panel.y + panel.h - 49, 200, 32};
    }
};

struct AboutRackLayout {
    static constexpr int firstGame = 0, about = int(kGameCatalog.size()), back = about + 1,
                         count = back + 1;
    MenuRect panel, header, backButton, shelves;
    int columns, rows;

    explicit AboutRackLayout(const LauncherLayout &l)
        : columns(l.portrait ? 3 : 4), rows(l.portrait ? 4 : 3) {
        constexpr float top = LauncherLayout::statusBarHeight;
        panel = {0, top, l.width, l.height - top - 28};
        header = {0, top, l.width, 47};
        backButton = {15, top + 9, 86, 28};
        shelves = {14, top + header.h + 1, l.width - 28, panel.h - header.h - 1};
    }
    MenuRect shelf(int row) const {
        const float height = shelves.h / rows;
        return {shelves.x, shelves.y + height * row, shelves.w, height};
    }
    MenuRect cover(int issue) const {
        const auto row = shelf(issue / columns);
        const float width = row.w / columns;
        constexpr float topMargins[] = {12, 15, 10, 17, 11, 14, 10, 17, 14, 11};
        const float top = issue < back ? topMargins[issue] : 12;
        const float height = row.h - top - 12;
        const float x = row.x + width * (issue % columns + .5f);
        const float coverWidth = height * ((issue == firstGame || issue == firstGame + 1) ? 2.f / 3.f : .73f);
        return {x - coverWidth / 2, row.y + top, coverWidth, height};
    }
    int move(int item, int dx, int dy) const {
        if (item == back)
            return dy > 0 ? firstGame : back;
        const int column = item % columns;
        if (dy < 0 && item < columns)
            return back;
        if (dy) {
            const int nextRow = item / columns + dy;
            return nextRow * columns < back ? std::min(item + dy * columns, back - 1) : item;
        }
        const int nextColumn = column + dx;
        return nextColumn >= 0 && nextColumn < columns && item + dx < back ? item + dx : item;
    }
};
} // namespace mino
