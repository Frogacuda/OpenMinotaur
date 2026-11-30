#include "launcher.h"
#include "about_screen.h"
#include "bundled_assets.h"
#include "fiveaday_issue_type.h"
#include "gridrunner_issue_type.h"
#include <sstream>
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <glad/gl.h>

namespace mino {
bool Launcher::readingIssue() const {
    return page() == Page::Guide && issuePageCount() > 0;
}

int Launcher::issuePageCount() const {
    const int guide = aboutScreen_.guide;
    return guide >= 0 && guide < int(kGameCatalog.size()) ? kGameCatalog[guide].guide.pages : 0;
}

unsigned Launcher::issueTexture(int guide, int number) {
    if (guide < 0 || guide >= int(kGameCatalog.size()) || number < 0 ||
        number >= kGameCatalog[guide].guide.pages)
        return 0;
    auto &texture = issueTextures_[guide][number];
    if (!texture) {
        char name[24];
        std::snprintf(name, sizeof(name), "manual-%02d.jpg", number + 1);
        std::vector<uint8_t> bytes;
        if (readBundledAsset(kGameCatalog[guide].id, name, bytes))
            texture = loadTexture(bytes.data(), bytes.size());
    }
    return texture;
}

MenuRect Launcher::issueButton(int item) const {
    const AboutRackLayout rack(layout_);
    if (!item)
        return rack.backButton;
    return {item == 1 ? 0.f : layout_.width - 44, rack.shelves.cy() - 34, 44, 68};
}

MenuRect Launcher::issuePageRect() {
    const auto area = AboutRackLayout(layout_).shelves;
    const iox::CanvasTransform pixels(layout_, surface_.width, surface_.height);
    const auto &issue = kGameCatalog[aboutScreen_.guide].guide;
    const float aspect = (magazine_.current ? issue.insideAspect : issue.coverAspect) * pixels.scaleY / pixels.scaleX;
    const float height = std::min(area.h, layout_.width / aspect) * magazine_.zoom;
    const float width = height * aspect;
    const float limitX = std::max(0.f, (width - layout_.width) / 2);
    const float limitY = std::max(0.f, (height - area.h) / 2);
    magazine_.panX = std::clamp(magazine_.panX, -limitX, limitX);
    magazine_.panY = std::clamp(magazine_.panY, -limitY, limitY);
    return {area.cx() - width / 2 + magazine_.panX, area.cy() - height / 2 + magazine_.panY, width,
            height};
}

void Launcher::toggleIssueZoom(float x, float y) {
    magazine_.anchorX = x;
    magazine_.anchorY = y;
    magazine_.targetZoom = magazine_.targetZoom > 1 ? 1.f : 2.f;
}

void Launcher::animateIssue(float dt) {
    auto &m = magazine_;
    if (m.zoom != m.targetZoom) {
        const auto sheet = issuePageRect();
        const float old = m.zoom;
        m.zoom += (m.targetZoom - old) * (1.f - std::exp(-16.f * dt));
        if (std::abs(m.zoom - m.targetZoom) < .002f)
            m.zoom = m.targetZoom;
        m.panX += (m.anchorX - sheet.cx()) * (1.f - m.zoom / old);
        m.panY += (m.anchorY - sheet.cy()) * (1.f - m.zoom / old);
    }
    if (m.zoom > 1 && !inputBlocked() && !m.fingers[0].down && !m.fingers[1].down) {
        const float speed = std::min(layout_.width, layout_.height) * 1.1f;
        m.panX -= m.stickX * speed * dt;
        m.panY -= m.stickY * speed * dt;
    }
    issuePageRect();
}

void Launcher::turnIssue(int direction) {
    auto &m = magazine_;
    const int next = std::clamp(m.current + direction, 0, issuePageCount() - 1);
    if (next == m.current || m.turn < 1 || !issueTexture(aboutScreen_.guide, next))
        return;
    m.previous = m.current;
    m.current = next;
    m.lastTap = 0;
    m.opening = 1;
    m.turn = 0;
    m.targetZoom = m.zoom = 1;
    m.panX = m.panY = 0;
    // Keep the shelf cover and both sheets used by the current turn.
    for (int i = 1; i < issuePageCount(); ++i) {
        if (i != next && i != m.previous && issueTextures_[aboutScreen_.guide][i]) {
            glDeleteTextures(1, &issueTextures_[aboutScreen_.guide][i]);
            issueTextures_[aboutScreen_.guide][i] = 0;
        }
    }
}

// Coordinates follow the editable 512 x 768 magazine master.
void Launcher::drawIssueControls(const MenuRect &sheet) {
    const float sx = sheet.w / 512, sy = sheet.h / 768;
    const Colour navy{.067f, .09f, .14f}, paper{.961f, .941f, .859f}, ink{.09f, .125f, .173f};
    const Colour gold{1, .85f, .56f}, white{1, 1, 1};
    auto patch = [&](float x, float y, float w, float h, Colour c) {
        rect({sheet.x + x * sx, sheet.y + y * sy, w * sx, h * sy}, c, c);
    };
    auto label = [&](const std::string &s, float x, float y, float width, float size, Colour colour,
                     bool centered = true) {
        const float scale = std::min(1.f, width / std::max(1.f, textWidth(s, size, true)));
        text(s, sheet.x + x * sx, sheet.y + y * sy, size * sx * scale, colour, centered, true);
    };
    const float faceX[] = {326, 341.5f, 310.3f, 326}, faceY[] = {237.4f, 221.8f, 221.8f, 206.2f};
    for (int i = 0; i < 4; ++i) {
        // The pad drawing has room for the printed symbol; the legend spells it out.
        const auto &face = prompts_.face[i];
        const char *symbol = face == "Cross"      ? "1000101010001000101010001"
                             : face == "Circle"   ? "0111010001100011000101110"
                             : face == "Square"   ? "1111110001100011000111111"
                             : face == "Triangle" ? "0010001010010101000111111"
                                                  : nullptr;
        if (symbol) {
            for (int cell = 0; cell < 25; ++cell) {
                if (symbol[cell] == '1')
                    quad({sheet.x + (faceX[i] + (cell % 5 - 2.5f) * 1.5f) * sx,
                          sheet.y + (faceY[i] + (cell / 5 - 2.5f) * 1.5f) * sy, 1.5f * sx,
                          1.5f * sy},
                         0, 0, 1, 1, gold, gold);
            }
            draw(white_);
        } else {
            label(face, faceX[i], faceY[i] - 4, 12, 8, gold);
        }
        const float x = i % 2 ? 325.f : 187.f, y = i < 2 ? 170.f : 181.f;
        label(prompts_.top[i], x, y - 4.5f, 32, 8, gold);
    }
    const int order[] = {3, 1, 0, 2};
    const char *directions[] = {"Up", "Right", "Down", "Left"};
    for (int i = 0; i < 4; ++i)
        label(std::string(directions[i]) + ": " + prompts_.aim[order[i]], 409, 248 + i * 12.f, 88,
              10, gold, false);
    label(prompts_.system, 203, 361, 105, 14, white);
    label(prompts_.start, 309, 361, 105, 14, white);
    if (prompts_.pause != prompts_.start) {
        patch(257, 378, 119, 18, navy);
    }
    const char *axisDirections[] = {"Up", "Down", "Left", "Right"};
    auto directionsGrid = [&](const std::array<std::string, 4> &names, float y) {
        for (int i = 0; i < 4; ++i)
            label(std::string(axisDirections[i]) + ": " + names[i], 24 + (i % 2) * 234.f,
                  y + (i / 2) * 18.f, 228, 15, ink, false);
    };
    if (!prompts_.move[0].empty()) {
        patch(18, 440, 477, 44, paper);
        directionsGrid(prompts_.move, 441);
        patch(23, 226, 77, 32, navy);
        label("See Move below", 29, 228, 68, 10, white, false);
    }
    if (!prompts_.fire.empty()) {
        patch(18, 518, 477, 101, paper);
        patch(168, 119, 176, 33, navy);
        label("Fire controls below", 256, 128, 157, 13, gold);
        patch(407, 211, 90, 34, navy);
        label("Aim controls", 410, 223, 85, 11, white, false);
        if (prompts_.stickAim[0].empty())
            label("Aim with the right stick or the buttons shown above.", 24, 525, 462, 18, ink,
                  false);
        else
            directionsGrid(prompts_.stickAim, 523);
        label("Fire: " + prompts_.fire, 24, 572, 462, 18, ink, false);
    }
    label(prompts_.pause + " pauses Minotron.", 24, 665, 462, 22, ink, false);
    label(prompts_.system + " opens the iOX menu.", 24, 693, 462, 22, ink, false);
}

// Georgia in the editable 720 x 1080 manuals, including live SDL button labels.
void Launcher::drawMagazineParagraph(const MenuRect &sheet, const std::string &copy, float left,
                                     float firstBaseline, float widthLimit, float lastBaseline,
                                     float size, float leading) {
    const bool gridrunner = aboutScreen_.guide == 5;
    auto &atlas = gridrunner ? gridrunnerType_ : fiveadayType_;
    const int *advances = gridrunner ? gridrunner_issue::advances : fiveaday_issue::advances;
    if (!atlas) {
        std::vector<uint8_t> bytes;
        if (readBundledAsset(gridrunner ? "gridrunner" : "fiveaday", "manual-type.png", bytes))
            atlas = loadTexture(bytes.data(), bytes.size());
    }
    if (!atlas)
        return;
    const auto glyph = [](unsigned char c) { return (c >= 32 && c <= 126 ? int(c) : int('?')) - 32; };
    const float sx = sheet.w / (gridrunner ? 700.f : 720.f), sy = sheet.h / (gridrunner ? 980.f : 1080.f);
    std::vector<std::string> rows;
    for (;;) {
        std::istringstream words(copy);
        rows = {""};
        float used = 0;
        for (std::string word; words >> word;) {
            float width = 0;
            for (char c : word)
                width += advances[glyph(c)];
            width *= size / (48 * 64);
            const float space = advances[0] * size / (48 * 64);
            if (used && used + space + width > widthLimit) {
                rows.emplace_back();
                used = 0;
            }
            if (used) {
                rows.back() += ' ';
                used += space;
            }
            rows.back() += word;
            used += width;
        }
        if (firstBaseline + (rows.size() - 1) * size * leading < lastBaseline)
            break;
        size -= 1;
    }
    const Colour white{1,1,1};
    float y = firstBaseline;
    const float scale = size / 48;
    for (const auto &row : rows) {
        float x = left;
        for (char c : row) {
            const int i = glyph(c);
            const float u = (i % 16) / 16.f, v = (i / 16) / 6.f;
            quad({sheet.x + (x - 4 * scale) * sx, sheet.y + (y - 50 * scale) * sy,
                  64 * scale * sx, 72 * scale * sy}, u, v, u + 1.f/16, v + 1.f/6, white, white);
            x += advances[i] * scale / 64;
        }
        y += size * leading;
    }
    draw(atlas);
}

// Only the lines containing controller references are omitted from the printed page.
void Launcher::drawIssueLabels(int number, const MenuRect &sheet) {
    if (aboutScreen_.guide == 7 || aboutScreen_.guide == 8)
        return;
    if (aboutScreen_.guide == 5) {
        if (number == 2) {
            const auto &move = prompts_.move;
            const std::string steer = move[0].empty() ? "Move with the left stick or D-pad."
                : "Move up with " + move[0] + ", down with " + move[1] + ", left with " + move[2] + " and right with " + move[3] + ".";
            const std::string button = prompts_.connected ? prompts_.aim[0] : "the bottom face button";
            drawMagazineParagraph(sheet, steer + " In Mode 1 your ship starts fast. Hold " + button +
                " for slower, more precise movement (Control Mode 2 reverses this relationship).",
                72, 565, 600, 678, 26, 32.f / 26);
        }
        return;
    }
    if (aboutScreen_.guide == 4) {
        if (number != 3)
            return;
        const auto &move = prompts_.move;
        const std::string rotate = move[2].empty()
            ? "Move the left stick sideways or press left or right on the D-pad to turn your lander."
            : "Turn left with " + move[2] + " or right with " + move[3] + ".";
        std::string thrust = prompts_.connected ? prompts_.aim[0] : "the bottom face button";
        if (prompts_.rightShoulderAvailable)
            thrust += " or " + (prompts_.connected ? prompts_.top[3] : "the right shoulder button");
        const std::string stick = prompts_.stickAim[2].empty() ? "Move the right stick sideways"
            : "Use " + prompts_.stickAim[2] + " or " + prompts_.stickAim[3];
        const std::string lt = prompts_.triggerAim[0].empty() ? prompts_.top[0] : prompts_.triggerAim[0];
        const std::string rt = prompts_.triggerAim[1].empty() ? prompts_.top[1] : prompts_.triggerAim[1];
        drawMagazineParagraph(sheet, rotate, 36, 600, 645, 662, 28, 36.f/28);
        drawMagazineParagraph(sheet, "Hold " + thrust + " to fire the engines. Ease off as you reach the ledge.",
                              36, 728, 645, 827, 28, 36.f/28);
        drawMagazineParagraph(sheet, stick + " to bend your shots, or squeeze " + lt + " to aim left and " + rt
                              + " to aim right.", 36, 892, 645, 995, 28, 36.f/28);
        return;
    }
    if (aboutScreen_.guide == 6) {
        if (number != 3 && number != 4)
            return;
        const bool controls = number == 3;
        std::string copy = controls ? fiveaday_issue::controller : fiveaday_issue::days;
        const auto replace = [&](const char *token, const std::string &label) {
            const auto at = copy.find(token);
            if (at != std::string::npos)
                copy.replace(at, std::string(token).size(), label);
        };
        if (controls && !prompts_.move[0].empty()) {
            replace("the [left stick] or [D-pad]", "these controls (up, down, left, right): " +
                    prompts_.move[0] + ", " + prompts_.move[1] + ", " + prompts_.move[2] + ", " + prompts_.move[3]);
        }
        replace("[left stick]", "left stick");
        replace("[D-pad]", "D-pad");
        replace("[Start]", prompts_.pause);
        replace("[D-pad left]", prompts_.move[2].empty() ? "D-pad left" : prompts_.move[2]);
        replace("[D-pad right]", prompts_.move[3].empty() ? "D-pad right" : prompts_.move[3]);
        replace("[A]", prompts_.connected ? prompts_.select : "the bottom face button");

        drawMagazineParagraph(sheet, copy, 48, controls ? 775.f : 744.f, 616, 995,
                              controls ? 29.f : 27.f, controls ? 41.f/29 : 38.f/27);
        return;
    }
    if (aboutScreen_.guide == 1) {
        if (number == 4) drawIssueControls(sheet);
        return;
    }
    const float sx = sheet.w / 512, sy = sheet.h / 768;
    const auto line = [&](const std::string &value, float x, float y, float size, float width, bool bold) {
        const float fit = std::min(1.f, width / std::max(1.f, textWidth(value, size, bold)));
        text(value, sheet.x + x*sx, sheet.y + y*sy, size*sx*fit, {.125f,.145f,.12f}, false, bold);
    };
    if (aboutScreen_.guide == 3) {
        if (number != 3)
            return;
        if (!newsletterType_) {
            std::vector<uint8_t> bytes;
            if (readBundledAsset("goatup", "manual-type.png", bytes))
                newsletterType_ = loadTexture(bytes.data(), bytes.size());
        }
        if (!newsletterType_)
            return;
        const auto &move = prompts_.move;
        const std::string steer = move[2].empty() ? "Move with the left stick or D-pad."
            : "Move left with " + move[2] + " and right with " + move[3] + ".";
        const std::string paragraph = "Controller. " + steer + " Press " + prompts_.aim[0] +
            " to jump. A quick tap gives you a short hop. Hold the button for a higher jump and "
            "keep it held to jump again on landing. Press " + prompts_.pause + " to pause or resume.";
        // Match the 32-point typewriter lettering and baseline spacing of the 1024px proof.
        const Colour white{1, 1, 1};
        float baseline = 1055;
        size_t start = 0;
        while (start < paragraph.size()) {
            size_t end = std::min(start + 45, paragraph.size());
            if (end < paragraph.size() && paragraph[end] != ' ') {
                const size_t space = paragraph.rfind(' ', end);
                if (space != std::string::npos && space > start)
                    end = space;
            }
            for (size_t i = start; i < end; ++i) {
                const unsigned char ch = paragraph[i];
                const int glyph = (ch >= 32 && ch <= 126 ? ch : '?') - 32;
                const float u = (glyph % 16) / 16.f, v = (glyph / 16) / 6.f;
                quad({sheet.x + (72.f + (i - start) * 19.2f) * sx / 2,
                      sheet.y + (baseline - 32) * sy / 2, 16 * sx, 24 * sy},
                     u, v, u + 1.f / 16, v + 1.f / 6, white, white);
            }
            baseline += 41.28f;
            start = end;
            if (start < paragraph.size() && paragraph[start] == ' ')
                ++start;
        }
        draw(newsletterType_);
        return;
    }
    if (aboutScreen_.guide == 2) {
        if (number == 3) {
            line(prompts_.pause, 252, 170, 14, 110, true);
            line(prompts_.face[0], 267, 272, 8, 12, true);
            line(prompts_.face[1], 284, 256, 8, 12, true);
            const std::string left = prompts_.move[2].empty() ? "D-pad left / left stick left" : prompts_.move[2];
            const std::string right = prompts_.move[3].empty() ? "D-pad right / left stick right" : prompts_.move[3];
            line("Left bat: " + prompts_.aim[0] + " or " + left, 24, 443, 21, 464, true);
            line("Right bat: " + prompts_.aim[1] + " or " + right, 24, 476, 21, 464, true);
            line("Release the button or let the stick return to centre", 24, 529, 21, 464, false);
            line("before placing another bat of the same kind.", 24, 557, 21, 464, false);
            line("Press " + prompts_.pause + " to pause or resume.", 24, 606, 21, 464, false);
        } else if (number == 4) {
            const std::string confirm = prompts_.connected ? prompts_.select : "the bottom face button";
            line("controller, use left or right on the level row and press " + confirm + " to",
                 24, 419, 18, 464, false);
        }
        return;
    }
    if (number == 3) {
        line(prompts_.start, 320, 145, 18, 154, true);
        line("automatically. Press " + prompts_.pause + " to pause. In JETS!,", 24, 515, 22, 465, false);
    } else if (number == 4) {
        const std::string confirm = prompts_.connected ? prompts_.select : "the bottom face button";
        line("game name and press " + confirm + " to cycle. Solar and Deep", 24, 610, 20, 464, false);
    }
}

void Launcher::drawIssue() {
    auto &m = magazine_;
    const AboutRackLayout rack(layout_);
    const auto area = rack.shelves;
    const float t = m.opening * m.opening * (3 - 2 * m.opening);
    const Colour dim{0, 0, 0, .72f * t};
    rect({0, area.y, layout_.width, area.h}, dim, dim);
    const auto cover = rack.cover(AboutRackLayout::firstGame + aboutScreen_.guide);
    const auto fit = issuePageRect();
    const MenuRect sheet{cover.x + (fit.x - cover.x) * t, cover.y + (fit.y - cover.y) * t,
                         cover.w + (fit.w - cover.w) * t, cover.h + (fit.h - cover.h) * t};
    const iox::CanvasTransform pixels(layout_, surface_.width, surface_.height);
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, int((layout_.height - area.y - area.h) * pixels.scaleY), surface_.width,
              int(area.h * pixels.scaleY));
    const Colour white{1, 1, 1};
    if (auto texture = issueTexture(aboutScreen_.guide, m.current)) {
        quad(sheet, 0, 0, 1, 1, white, white);
        draw(texture);
        drawIssueLabels(m.current, sheet);
    } else {
        rect(sheet, {.94f, .89f, .78f}, {.94f, .89f, .78f});
        text("Page unavailable", sheet.cx(), sheet.cy(), 18, {.2f, .16f, .12f});
    }
    if (m.turn < 1) {
        const float progress = m.turn * m.turn * (3 - 2 * m.turn);
        const bool forward = m.current > m.previous;
        const float edge = forward ? 1 - progress : progress;
        const float u0 = forward ? 0.f : edge, u1 = forward ? edge : 1.f;
        quad({sheet.x + u0 * sheet.w, sheet.y, (u1 - u0) * sheet.w, sheet.h}, u0, 0, u1, 1, white,
             white);
        draw(issueTexture(aboutScreen_.guide, m.previous));
        if (m.previous == 4 || (aboutScreen_.guide != 1 && m.previous == 3) ||
            (aboutScreen_.guide == 5 && m.previous == 2)) {
            const int left = int(std::floor((sheet.x + u0 * sheet.w) * pixels.scaleX));
            const int right = int(std::ceil((sheet.x + u1 * sheet.w) * pixels.scaleX));
            const int bottom = int((layout_.height - area.y - area.h) * pixels.scaleY);
            glScissor(left, bottom, right - left, int(area.h * pixels.scaleY));
            drawIssueLabels(m.previous, sheet);
            glScissor(0, bottom, surface_.width, int(area.h * pixels.scaleY));
        }
        // The folded edge widens in mid-turn and catches the light on its reverse.
        const float fold = std::sin(progress * 3.14159265f) * sheet.w * .13f;
        for (int i = 0; i < 12; ++i) {
            const float u = float(i) / 12;
            const float x = sheet.x + edge * sheet.w + (forward ? -(1 - u) : u) * fold;
            const float light = .68f + .31f * std::sin(u * 3.14159265f);
            const Colour paper{light, light * .97f, light * .88f};
            rect({x, sheet.y, fold / 12, sheet.h}, paper, paper);
        }
    }
    if (m.opening == 1) {
        for (int item = 1; item <= 2; ++item) {
            if (!visibleControl(item))
                continue;
            const auto b = issueButton(item);
            const float sign = item == 1 ? -1.f : 1.f;
            for (int shadow = 1; shadow >= 0; --shadow) {
                const float cx = b.cx() + shadow, cy = b.cy() + shadow;
                const float v = shadow ? 0.f : 1.f;
                vertices_.insert(vertices_.end(), {{cx + sign * 9, cy, 0, 0, v, v, v, .68f},
                                                   {cx - sign * 6, cy - 12, 0, 0, v, v, v, .68f},
                                                   {cx - sign * 6, cy + 12, 0, 0, v, v, v, .68f}});
                draw(white_);
            }
        }
    }
    glDisable(GL_SCISSOR_TEST);
}

void Launcher::touchIssue(const TouchEvent &e, float x, float y) {
    auto &m = magazine_;
    auto &f = m.fingers;
    if (e.phase == TouchPhase::Cancel) {
        f = {};
        m.tapped = -1;
        return;
    }
    if (e.phase == TouchPhase::Down) {
        if (f[0].down && f[1].down)
            return;
        const int slot = f[0].down ? 1 : 0;
        if (!f[1 - slot].down) {
            m.tapped = hit(x, y);
            if (m.tapped < 0 && issuePageRect().contains(x, y))
                m.tapped = -2;
            m.startX = x;
            m.startY = y;
        } else {
            m.tapped = -1;
            m.lastTap = 0;
        }
        f[slot] = {e.id, x, y, true};
        return;
    }
    const int slot = f[0].down && f[0].id == e.id ? 0 : 1;
    auto &p = f[slot];
    if (!p.down || p.id != e.id)
        return;
    if (std::hypot(x - m.startX, y - m.startY) > 5)
        m.tapped = -1;
    if (e.phase == TouchPhase::Move) {
        const auto &other = f[1 - slot];
        if (other.down) {
            const auto pageRect = issuePageRect();
            const float distance = std::hypot(other.x - p.x, other.y - p.y);
            if (distance > 1) {
                const float zoom =
                    std::clamp(m.zoom * std::hypot(other.x - x, other.y - y) / distance, 1.f, 5.f);
                const float factor = 1 - zoom / m.zoom;
                m.panX += (x - p.x) / 2 + ((other.x + p.x) / 2 - pageRect.cx()) * factor;
                m.panY += (y - p.y) / 2 + ((other.y + p.y) / 2 - pageRect.cy()) * factor;
                m.targetZoom = m.zoom = zoom;
            }
        } else {
            m.panX += x - p.x;
            m.panY += y - p.y;
        }
        issuePageRect();
        p.x = x;
        p.y = y;
    } else if (e.phase == TouchPhase::Up) {
        p.down = false;
        int tapped = m.tapped;
        m.tapped = -1;
        if (tapped == -2 && issuePageRect().contains(x, y)) {
            const uint64_t now = SDL_GetTicks();
            if (m.lastTap && now - m.lastTap < 360 &&
                std::hypot(x - m.lastTapX, y - m.lastTapY) < 16) {
                toggleIssueZoom(x, y);
                m.lastTap = 0;
            } else {
                m.lastTap = now;
                m.lastTapX = x;
                m.lastTapY = y;
            }
        } else if (tapped >= 0 && tapped == hit(x, y)) {
            if (!tapped)
                back();
            else
                turnIssue(tapped == 1 ? -1 : 1);
        }
    }
}
} // namespace mino
