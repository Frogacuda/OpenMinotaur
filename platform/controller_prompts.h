#pragma once
#include <array>
#include <string>

namespace mino {
struct ControllerPrompts {
    bool connected = false;
    std::string select, back;
    // Bottom, right, left, top in SDL positional order.
    std::array<std::string, 4> face{"South", "East", "West", "North"};
    std::array<std::string, 4> aim = face;
    std::array<std::string, 4> top{"Left Trigger", "Right Trigger", "Left Shoulder", "Right Shoulder"};
    // Set only when custom bindings change directional movement, aiming or fire.
    std::array<std::string, 4> move, stickAim;
    std::string fire, pageDirections, scrollDirections;
    std::string system = "Select", start = "Start", pause = "Start";
    std::array<std::string, 2> triggerAim;
    bool rightShoulderAvailable = true;
};
} // namespace mino
