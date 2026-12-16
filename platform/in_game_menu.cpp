#include "in_game_menu.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <exception>
#include <iterator>

namespace mino {
namespace {
using namespace neon::widgets;
constexpr int panelWidth = 600, rowHeight = 92, rowGap = 104;
constexpr int firstRow = -150 - rowGap, firstResumeRow = -54;
struct MenuChoice {
    const char *label;
    InGameMenu::Action action;
};
constexpr MenuChoice choices[] = {{"RESUME", InGameMenu::Action::Resume},
                                  {"Display", InGameMenu::Action::Display},
                                  {"Control", InGameMenu::Action::Control},
                                  {"Suspend and Exit", InGameMenu::Action::Suspend},
                                  {"Exit to iOX", InGameMenu::Action::Exit}};
constexpr int exitRow = int(std::size(choices)) - 1;
constexpr int suspendRow = exitRow - 1;

int visibleChoice(int row, bool canSuspend) {
    return row + (!canSuspend && row >= suspendRow);
}

int rowAt(double x, double y, int width, int height, int first, int count) {
    const double scale = std::min(width, height) / 1000.;
    if (scale <= 0 || std::abs(x - width / 2.) > panelWidth * scale / 2.)
        return -1;
    const double localY = (y - height / 2.) / scale - first;
    for (int i = 0; i < count; ++i)
        if (localY >= i * rowGap && localY <= i * rowGap + rowHeight)
            return i;
    return -1;
}

Value menuRow(int index, Value label, Value y, Value visible, int fontSize) {
    return Value::Object{
        {"id", "row-" + std::to_string(index)}, {"kind", "group"},
        {"x", -panelWidth / 2}, {"y", std::move(y)}, {"visible", std::move(visible)},
        {"size", Value::Array{panelWidth, rowHeight}},
        {"children",
         Value::Array{
             Value::Object{
                 {"id", "focus"}, {"kind", "vector"}, {"closed", true},
                 {"visible", Value::Array{"==", Value::Array{"read", "focus"}, index}},
                 {"points", Value::Array{Value::Array{0, 0}, Value::Array{panelWidth, 0},
                                         Value::Array{panelWidth, rowHeight},
                                         Value::Array{0, rowHeight}}},
                 {"lineWidth", 2.4}, {"color", Value::Array{.38, .86, 1, 1}}},
             Value::Object{{"id", "label"}, {"kind", "text"},
                           {"y", 26 + (37 - fontSize) / 2}, {"fontSize", fontSize},
                           {"font", "vectrex-menu"}, {"align", "center"},
                           {"text", std::move(label)}, {"color", Value::Array{1, .87, .34, 1}}}}}};
}

Value menuDocument() {
    Value::Array rows;
    for (int i = 0; i < int(std::size(choices)); ++i) {
        Value y = i == exitRow
                      ? Value(Value::Array{"if", Value::Array{"read", "suspend"},
                                           firstRow + exitRow * rowGap,
                                           firstRow + suspendRow * rowGap})
                      : Value(firstRow + i * rowGap);
        rows.emplace_back(menuRow(i, choices[i].label, std::move(y),
                                  i == suspendRow ? Value(Value::Array{"read", "suspend"})
                                                  : Value(true), 37));
    }
    rows.emplace_back(Value::Object{{"id", "suspend-error"},
                                    {"kind", "text"},
                                    {"y", firstRow + (exitRow + 1) * rowGap + 8},
                                    {"fontSize", 25},
                                    {"font", "vectrex-menu"},
                                    {"align", "center"},
                                    {"text", "Could not save the suspended run."},
                                    {"visible", Value::Array{"read", "suspendError"}},
                                    {"color", Value::Array{1, .58, .38, 1}}});
    constexpr int promptWidth = 680;
    Value::Array resumeRows{
        Value::Object{{"id", "resume-prompt"}, {"kind", "group"},
                      {"x", -promptWidth / 2}, {"y", firstResumeRow - 112},
                      {"size", Value::Array{promptWidth, rowHeight}},
                      {"children", Value::Array{
                          Value::Object{{"id", "game"}, {"kind", "logic"},
                                        {"value", Value::Array{"read", "game"}}},
                          Value::Object{{"id", "message-first-line"}, {"kind", "text"},
                                        {"fontSize", 23}, {"font", "neon-hud"},
                                        {"align", "center"}, {"text", "{game} has a"},
                                        {"color", Value::Array{.88, .94, 1, 1}}},
                          Value::Object{{"id", "message-second-line"}, {"kind", "text"},
                                        {"y", 34}, {"fontSize", 23}, {"font", "neon-hud"},
                                        {"align", "center"}, {"text", "resume file saved. Restore?"},
                                        {"color", Value::Array{.88, .94, 1, 1}}}}}},
        menuRow(0, "Resume Suspended Game", firstResumeRow, true, 25),
        menuRow(1, "Start New Game", firstResumeRow + rowGap, true, 25)};
    return Value::Object{
        {"widgetML", 1},
        {"root",
         Value::Object{
             {"id", "menu"},
             {"kind", "group"},
             {"children",
              Value::Array{
                  Value::Object{{"id", "dim"},
                                {"kind", "rect"},
                                {"placement", Value::Object{{"origin", "screen-top-left"}}},
                                {"color", Value::Array{0, 0, 0, .72}}},
                  Value::Object{
                      {"id", "choices"}, {"kind", "group"},
                      {"visible", Value::Array{"==", Value::Array{"read", "resume"}, false}},
                      {"children", std::move(rows)}},
                  Value::Object{
                      {"id", "resume-choices"}, {"kind", "group"},
                      {"visible", Value::Array{"read", "resume"}},
                      {"children", std::move(resumeRows)}}}}}}};
}
} // namespace

void InGameMenu::open(bool canSuspend) {
    focus_ = 0;
    canSuspend_ = canSuspend;
    suspendError_ = false;
}

void InGameMenu::move(int dy) {
    const int choiceCount = int(std::size(choices)) - !canSuspend_;
    focus_ = (focus_ + dy + choiceCount) % choiceCount;
}

InGameMenu::Action InGameMenu::selected() const {
    return choices[visibleChoice(focus_, canSuspend_)].action;
}

InGameMenu::Action InGameMenu::touch(double x, double y, int width, int height) {
    const int row = rowAt(x * width, y * height, width, height, firstRow,
                          int(std::size(choices)) - !canSuspend_);
    if (row < 0)
        return Action::None;
    focus_ = row;
    return selected();
}

int InGameMenu::resumeChoiceAt(double x, double y, int width, int height) {
    return rowAt(x, y, width, height, firstResumeRow, 2);
}

bool InGameMenu::draw(int width, int height) {
    return drawMenu(0, width, height,
                    {{"focus", visibleChoice(focus_, canSuspend_)}, {"suspend", canSuspend_},
                     {"suspendError", suspendError_}, {"resume", false}});
}

bool InGameMenu::drawResume(const std::string &game, int focus, unsigned framebuffer,
                            int width, int height) {
    return drawMenu(framebuffer, width, height, {{"focus", focus}, {"resume", true}, {"game", game}});
}

bool InGameMenu::drawMenu(unsigned framebuffer, int width, int height, Value::Object state) try {
    if (width <= 0 || height <= 0)
        return true;
    if (!ready_) {
        if (!Renderer::loadGlesEntryPoints([](const char *name) -> void * {
                return reinterpret_cast<void *>(SDL_GL_GetProcAddress(name));
            }))
            return false;
        runtime_.document(menuDocument());
        renderer_.assets(runtime_.document(), [](const auto &, auto &) { return false; });
        ready_ = true;
    }
    runtime_.observe({"iox-menu", 0, ++sequence_, std::move(state)});
    const auto &frame = runtime_.update(0, Viewport{width, height});
    renderer_.renderCached(
        frame, RenderTarget{framebuffer, width, height, {0, 0, double(width), double(height)}});
    return true;
} catch (const std::exception &error) {
    SDL_Log("In-game iOX menu: %s", error.what());
    return false;
}

void InGameMenu::release() {
    renderer_.release();
}

void InGameMenu::abandonGraphics() {
    renderer_.abandonGraphics();
    ready_ = false;
}
} // namespace mino
