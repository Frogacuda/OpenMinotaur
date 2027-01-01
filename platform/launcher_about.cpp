#include "launcher.h"
#include "about_screen.h"
#include "game_guides.h"
#include "ui_assets.h"
#include <algorithm>
#include <cmath>
#include <glad/gl.h>
#include <sstream>

namespace mino {
bool Launcher::readingAbout() const {
    return page() == Page::AboutInfo || page() == Page::Guide;
}

float &Launcher::aboutScroll() {
    return page() == Page::Guide ? aboutScreen_.guideScroll : aboutScreen_.scroll;
}

void Launcher::prepareAbout() {
    const bool guidePage = page() == Page::Guide;
    const int guideIndex = guidePage ? aboutScreen_.guide : -1;
    const AboutLayout about(layout_, guidePage);
    if (aboutScreen_.textWidth != about.body.w || aboutScreen_.laidOutGuide != guideIndex) {
        aboutScreen_.textWidth = about.body.w;
        aboutScreen_.laidOutGuide = guideIndex;
        aboutScreen_.lines.clear();
        float y = 0;
        const auto append = [&](const AboutSection &section) {
            std::istringstream words(section.text);
            std::string word, line;
            const auto emit = [&]() {
                aboutScreen_.lines.push_back({line, y, section.size, section.bold});
                y += section.size * 1.35f;
                line.clear();
            };
            while (words >> word) {
                const auto next = line.empty() ? word : line + " " + word;
                if (!line.empty() && textWidth(next, section.size, section.bold) > about.body.w)
                    emit();
                if (!line.empty())
                    line += ' ';
                line += word;
            }
            if (!line.empty())
                emit();
            y += section.bold ? 8 : 18;
        };
        if (guidePage) {
            const auto &guide = kGameGuides[size_t(guideIndex)];
            append({kGameCatalog[size_t(guideIndex)].title, true, 23});
            append({guide.play, false, 17});
            for (const auto &section : {
                     AboutSection{"Touch", true, 17}, AboutSection{guide.touch, false, 17},
                     AboutSection{"Tilt", true, 17}, AboutSection{guide.tilt, false, 17},
                     AboutSection{"Controller", true, 17}, AboutSection{guide.controller, false, 17},
                     AboutSection{"Game tips", true, 17}, AboutSection{guide.strategy, false, 17}}) {
                append(section);
            }
        } else {
            for (const auto &section : kAboutSections)
                append(section);
        }
        aboutScreen_.height = y;
    }
    aboutScroll() =
        std::clamp(aboutScroll(), 0.f, std::max(0.f, aboutScreen_.height - about.body.h));
}

void Launcher::drawAboutChrome() {
    const bool guide = page() == Page::Guide;
    const AboutLayout about(layout_, guide);
    const auto &panel = about.panel;
    rect(panel, {.78f, .81f, .84f}, {.78f, .81f, .84f});
    for (float x = 0; x < panel.w; x += 5)
        rect({x, panel.y, 2, panel.h}, {.83f, .85f, .87f}, {.83f, .85f, .87f});
    rect({12, about.body.y - 8, panel.w - 24, about.body.h + 16}, {.59f, .62f, .65f},
         {.59f, .62f, .65f}, true, false, 8);
    rect({13, about.body.y - 7, panel.w - 26, about.body.h + 14}, {1, 1, 1}, {1, 1, 1}, true, false,
         7);
    rect(about.header, {.65f, .72f, .81f}, {.36f, .46f, .59f});
    rect({0, panel.y, panel.w, 20}, {1, 1, 1, .17f}, {1, 1, 1, .025f});
    rect({0, panel.y + 42, panel.w, 1}, {.22f, .30f, .41f}, {.22f, .30f, .41f});
    const char *title = guide ? "Manual" : "About OpenMinotaur";
    text(title, about.header.cx() + .3f, panel.y + 8.3f, 22, {.12f, .19f, .28f, .55f}, true,
         true);
    text(title, about.header.cx() - .3f, panel.y + 9.8f, 22, {1, 1, 1, .35f}, true, true);
    text(title, about.header.cx(), panel.y + 9, 22, {.96f, .97f, .99f}, true, true);
    const int backItem = guide ? aboutButtonCount() - 1 : iox::about::back;
    recessedButton(about.back, "Shelf", focused(backItem) || (touching_ && pressedItem_ == backItem),
                   true);
}

unsigned Launcher::aboutWood() {
    if (aboutWood_)
        return aboutWood_;
    constexpr int width = 384, height = 192;
    std::vector<unsigned char> pixels(size_t(width) * height * 4);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const float along = x * .019f, across = y * .23f;
            const float grain = across + .56f * std::sin(along + across * .27f) +
                                .29f * std::sin(along * 2.3f - across * .34f);
            const float fine = std::sin(grain * 12.7f + std::sin(grain * 3.2f));
            const float dark = std::max(0.f, std::sin(grain * 4.7f + .6f * std::sin(grain)));
            const float shade = 7 * std::sin(grain) + 5 * fine - 18 * dark * dark * dark +
                                4 * std::sin(along * 1.4f + across * .14f);
            const size_t offset = (size_t(y) * width + x) * 4;
            pixels[offset] = static_cast<unsigned char>(190 + shade);
            pixels[offset + 1] = static_cast<unsigned char>(123 + shade);
            pixels[offset + 2] = static_cast<unsigned char>(67 + shade * .72f);
            pixels[offset + 3] = 255;
        }
    }
    aboutWood_ = makeTexture(width, height, pixels.data());
    return aboutWood_;
}

void Launcher::drawMagazine(const MenuRect &cover, int issue) {
    struct CoverDesign {
        const char *first;
        const char *second;
        Colour top, bottom, paper;
    };
    static constexpr CoverDesign designs[] = {
        {"Minotaur", "Rescue", {.16f, .25f, .42f}, {.05f, .09f, .21f}, {.89f, .93f, 1}},
        {"Minotron", "2112", {.31f, .19f, .48f}, {.12f, .03f, .21f}, {1, .88f, .37f}},
        {"Deflex", "", {.25f, .47f, .42f}, {.09f, .22f, .20f}, {.94f, .99f, .75f}},
        {"Goat Up", "", {.17f, .37f, .20f}, {.06f, .18f, .10f}, {.96f, .95f, .70f}},
        {"Caverns", "of Minos", {.62f, .28f, .12f}, {.28f, .11f, .05f}, {1, .91f, .64f}},
        {"Gridrunner", "", {.20f, .27f, .38f}, {.08f, .10f, .21f}, {.83f, 1, .73f}},
        {"Five a Day", "", {.66f, .23f, .30f}, {.40f, .10f, .17f}, {1, .95f, .69f}},
        {"Super Ox", "Wars", {.20f, .30f, .59f}, {.07f, .10f, .33f}, {.84f, .96f, 1}},
        {"Goat Up 2", "", {.45f, .20f, .62f}, {.24f, .09f, .37f}, {1, .91f, .72f}},
        {"About", "OpenMinotaur", {.43f, .16f, .12f}, {.19f, .05f, .05f}, {1, .88f, .62f}},
    };
    static_assert(std::size(designs) == AboutRackLayout::back, "Each issue has a cover");
    const auto &design = designs[issue];
    const bool about = issue == AboutRackLayout::about;
    const bool selected = !readingIssue() && focused(issue);
    const float bottom = cover.y + cover.h;
    if (selected)
        selectionGlow(cover);
    rect({cover.x + 2, cover.y + 1, cover.w, cover.h - 1}, {.95f, .87f, .75f},
         {.68f, .56f, .44f});
    const int guide = issue - AboutRackLayout::firstGame;
    if (shelfCoversTexture_) {
        // The baker packs five 200 x 280 covers per row, in shelf order.
        constexpr int columns = 5, rows = 2;
        static_assert(AboutRackLayout::back == columns * rows);
        constexpr float insetU = .5f / (columns * 200), insetV = .5f / (rows * 280);
        const int x = issue % columns, y = issue / columns;
        quad(cover, float(x) / columns + insetU, float(y) / rows + insetV,
             float(x + 1) / columns - insetU, float(y + 1) / rows - insetV,
             {1,1,1}, {1,1,1});
        draw(shelfCoversTexture_);
        return;
    }
    rect(cover, design.top, design.bottom);

    const float masthead = cover.y + 6;
    const auto coverTitle = [&](const char *label, float y, float size, Colour colour) {
        const float width = textWidth(label, size, true);
        text(label, cover.cx(), y, size * std::min(1.f, (cover.w - 12) / width), colour, true, true);
    };
    const bool lightMasthead = guide == 2 || guide == 4 || guide == 6;
    if (lightMasthead)
        rect({cover.x, cover.y, cover.w, design.second[0] ? 36.f : 25.f}, design.paper, design.paper);
    const Colour titleInk = lightMasthead ? design.bottom : design.paper;
    coverTitle(design.first, masthead, 14.5f, titleInk);
    if (design.second[0])
        coverTitle(design.second, masthead + 14, 11.5f, titleInk);
    const float artSize = cover.h - (design.second[0] ? 55 : 46);
    const float artWidth = lightMasthead ? cover.w - 12 : std::min(cover.w - 15, artSize);
    const MenuRect art{cover.cx() - artWidth / 2, bottom - artSize - 19, artWidth, artSize};
    rect({art.x - 1, art.y - 1, art.w + 2, art.h + 2}, {.99f, .93f, .80f, .44f},
         {.99f, .93f, .80f, .27f});
    const unsigned artwork = about ? systemIcons_[iox::home::about - iox::home::games]
                                    : icons_[size_t(issue - AboutRackLayout::firstGame)].texture;
    rect(art, design.bottom, design.top);
    if (artwork) {
        const float u = std::min(1.f, art.w / art.h) * .5f;
        const float v = std::min(1.f, art.h / art.w) * .5f;
        quad(art, .5f - u, .5f - v, .5f + u, .5f + v, {1, 1, 1}, {1, 1, 1});
        draw(artwork);
    } else
        text(about ? "iOX" : kGameCatalog[size_t(issue - AboutRackLayout::firstGame)].monogram,
             art.cx(), art.cy() - 10, 17, design.paper, true, true);
    coverTitle(about ? "COLLECTION" : "GAME MANUAL", bottom - 16, 8.5f, design.paper);
    rect({cover.x, cover.y, 3, cover.h}, {0, 0, 0, .33f}, {0, 0, 0, .44f});
    rect({cover.x + 3, cover.y, 1, cover.h}, {1, 1, 1, .24f}, {1, 1, 1, .07f});
    rect({cover.x + 4, cover.y + 1, cover.w - 4, 1}, {1, 1, 1, .2f}, {1, 1, 1, .2f});
}

void Launcher::drawAboutRack() {
    const AboutRackLayout rack(layout_);
    const unsigned wood = aboutWood();
    const auto board = [&](const MenuRect &r, Colour top, Colour bottom, float grainTop = 0,
                           float grainBottom = 1) {
        if (wood) {
            quad(r, 0, grainTop, 1, grainBottom, top, bottom);
            draw(wood);
        } else {
            rect(r, {.46f * top.r, .28f * top.g, .14f * top.b},
                 {.46f * bottom.r, .28f * bottom.g, .14f * bottom.b});
        }
    };
    rect(rack.panel, {.18f, .08f, .04f}, {.13f, .05f, .025f});
    for (int row = 0; row < rack.rows; ++row) {
        const auto shelf = rack.shelf(row);
        const float floor = shelf.y + shelf.h - 13;
        const float grain = .12f * row;
        board(shelf, {.47f, .37f, .31f}, {.96f, .85f, .73f}, grain, grain + .61f);
        rect({shelf.x, shelf.y, shelf.w, 25}, {0, 0, 0, .58f}, {0, 0, 0, 0});
        rect({shelf.x, shelf.y, 7, shelf.h}, {.13f, .05f, .025f, .53f},
             {.13f, .05f, .025f, .34f});
        rect({shelf.x + shelf.w - 7, shelf.y, 7, shelf.h}, {.13f, .05f, .025f, .51f},
             {.13f, .05f, .025f, .34f});
        board({shelf.x, floor - 7, shelf.w, 8}, {.58f, .46f, .30f}, {.93f, .84f, .68f}, .51f, .63f);
        for (int col = 0; col < rack.columns; ++col) {
            const int issue = row * rack.columns + col;
            if (issue < AboutRackLayout::back)
                drawMagazine(rack.cover(issue), issue);
        }
        board({shelf.x - 5, floor, shelf.w + 10, 12}, {1, .94f, .75f}, {.55f, .41f, .29f}, .45f, .64f);
        rect({shelf.x - 5, floor, shelf.w + 10, 1}, {1, .85f, .57f, .46f},
             {1, .85f, .57f, .46f});
    }
    board({0, rack.shelves.y, 9, rack.shelves.h}, {.82f, .65f, .48f}, {.59f, .43f, .28f});
    board({rack.panel.w - 9, rack.shelves.y, 9, rack.shelves.h}, {.69f, .53f, .37f},
          {.49f, .36f, .24f});
    if (readingIssue()) {
        drawIssue();
    }
    drawRackHeader();
}
void Launcher::drawRackHeader() {
    const AboutRackLayout rack(layout_);
    quad(rack.header, 0, 0, 1, .32f, {.96f,.85f,.70f}, {.60f,.43f,.32f});
    draw(aboutWood());
    rect({0, rack.header.y, rack.header.w, 1}, {1, .88f, .64f, .45f}, {1, .88f, .64f, .45f});
    rect({0, rack.header.y + rack.header.h - 2, rack.header.w, 2}, {.18f, .07f, .04f},
         {.18f, .07f, .04f});
    text("Infostand", rack.header.cx(), rack.header.y + 12, 23, {1, .85f, .61f, .47f}, true, true);
    text("Infostand", rack.header.cx(), rack.header.y + 11, 23, {.20f, .07f, .035f}, true, true);
    const bool reader = readingIssue();
    const bool selected = reader ? focused(0) || magazine_.tapped == 0
                                 : focused(AboutRackLayout::back) || (touching_ && pressedItem_ == AboutRackLayout::back);
    recessedButton(rack.backButton, reader ? "Shelf" : "Back", selected, true, true);
}

void Launcher::drawAbout() {
    if (readingIssue()) { drawAboutRack(); return; }
    prepareAbout();
    drawAboutChrome();
    const AboutLayout about(layout_, page() == Page::Guide);
    const auto &panel = about.panel;
    const float scroll = aboutScroll();
    if (focused(iox::about::body))
        selectionGlow({panel.x + 2, about.body.y, 5, about.body.h});
    const iox::CanvasTransform canvas(layout_, surface_.width, surface_.height);
    const float sx = canvas.scaleX, sy = canvas.scaleY;
    glEnable(GL_SCISSOR_TEST);
    glScissor(int(about.body.x * sx), int((layout_.height - about.body.y - about.body.h) * sy),
              int(about.body.w * sx), int(about.body.h * sy));
    for (const auto &line : aboutScreen_.lines) {
        const float y = about.body.y + line.y - scroll;
        if (y + line.size * 1.35f < about.body.y || y >= about.body.y + about.body.h)
            continue;
        text(line.text, about.body.x, y, line.size, {.12f, .13f, .15f}, false, line.bold);
    }
    glDisable(GL_SCISSOR_TEST);
    if (aboutScreen_.height > about.body.h) {
        const float thumb = std::max(24.f, about.body.h * about.body.h / aboutScreen_.height);
        const float y = about.body.y + (about.body.h - thumb) * scroll /
                                           (aboutScreen_.height - about.body.h);
        rect({panel.x + panel.w - 12, about.body.y, 4, about.body.h}, {.9f, .91f, .92f},
             {.9f, .91f, .92f});
        rect({panel.x + panel.w - 12, y, 4, thumb}, {.43f, .48f, .54f}, {.43f, .48f, .54f});
    }
    if (page() == Page::AboutInfo) {
        rect({panel.x + 1, about.donate.y - 12, panel.w - 2, 1}, {.76f, .78f, .81f},
             {.76f, .78f, .81f});
        recessedButton(about.donate, "Donate to Llamasoft", focused(iox::about::donate));
    }
}

void Launcher::scrollAbout(float amount) {
    prepareAbout();
    const AboutLayout about(layout_, page() == Page::Guide);
    const float end = std::max(0.f, aboutScreen_.height - about.body.h);
    aboutScroll() = std::clamp(aboutScroll() + amount, 0.f, end);
}

void Launcher::moveAbout(int dx, int dy) {
    using namespace iox::about;
    if (page() == Page::About) {
        focus() = AboutRackLayout(layout_).move(focus(), dx, dy);
        return;
    }
    if (readingIssue()) {
        if (dy) focus() = dy < 0 ? 0 : -1;
        if (dx) {
            focus() = -1;
            turnIssue(dx);
        }
        return;
    }
    const bool guide = page() == Page::Guide;
    const int backItem = guide ? aboutButtonCount() - 1 : iox::about::back;
    if (dx) {
        if (guide)
            focus() = dx < 0 ? backItem : body;
        else
            focus() = dx < 0 ? backItem : donate;
    } else if (focus() == body && dy) {
        const float previous = aboutScroll();
        scrollAbout(dy * 44.f);
        if (previous == aboutScroll() && dy < 0)
            focus() = backItem;
        else if (!guide && previous == aboutScroll() && dy > 0)
            focus() = donate;
    } else if ((focus() == backItem && dy > 0) || (!guide && focus() == donate && dy < 0)) {
        focus() = body;
    }
}
void Launcher::activateAbout() {
    using namespace iox::about;
    if (page() == Page::About) {
        if (focus() == AboutRackLayout::about) {
            aboutScreen_.scroll = 0;
            open(Page::AboutInfo);
        } else if (focus() < AboutRackLayout::back) {
            aboutScreen_.guide = focus() - AboutRackLayout::firstGame;
            aboutScreen_.guideScroll = 0;
            magazine_ = {};
            magazine_.opening = 0;
            open(Page::Guide, issuePageCount() > 0 ? -1 : 0);
        } else
            close();
    } else if (readingIssue()) {
        if (focus() == 0) {
            close();
            return;
        }
        const auto area = AboutRackLayout(layout_).shelves;
        toggleIssueZoom(area.cx(), area.cy());
    } else if (focus() == body) {
        if (page() == Page::AboutInfo)
            focus() = donate;
    } else if (page() == Page::AboutInfo && focus() == donate) {
        request_ = {Action::Donate, {}};
    } else {
        close();
    }
}
} // namespace mino
