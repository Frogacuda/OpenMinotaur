#pragma once

#include "widget_renderer.h"

namespace mino {
class InGameMenu {
  public:
    enum class Action { None, Display, Control, Exit, Resume, Suspend };

    void open(bool canSuspend = false);
    void showSuspendError() { suspendError_ = true; }
    void move(int dy);
    Action selected() const;
    Action touch(double x, double y, int width, int height);
    bool draw(int width, int height);
    bool drawResume(const std::string &game, int focus, unsigned framebuffer, int width, int height);
    static int resumeChoiceAt(double x, double y, int width, int height);
    void release();
    void abandonGraphics();

  private:
    bool drawMenu(unsigned framebuffer, int width, int height, neon::widgets::Value::Object state);
    neon::widgets::Runtime runtime_;
    neon::widgets::Renderer renderer_{{1.35f, .35f, 1.25f, .22f, 1.30f}};
    bool ready_ = false;
    bool canSuspend_ = false, suspendError_ = false;
    int focus_ = 0;
    uint64_t sequence_ = 0;
};
} // namespace mino
