#pragma once

#include "game_catalog.h"
#include <string_view>

namespace mino {
struct GameGuide {
    const char *id;
    const char *play;
    const char *touch;
    const char *tilt;
    const char *controller;
    const char *strategy;
};

// Gameplay follows the bundled games and their original help screens. Input
// descriptions follow the native cores and use the default iOX controller map.
inline constexpr std::array<GameGuide, kGameCatalog.size()> kGameGuides{{
    {"minorescue",
     "Fly through the debris and scoop up stranded minotaurs. Your ship fires automatically. "
     "Solar Rescue and Deep Space offer different hazards. Tanks and Jets are separate local "
     "multiplayer games.",
     "Touch and drag away from your starting point to move. Lift to coast. In a multiplayer "
     "mode, start the gesture in the area marked by your score colour. Double-tap near the "
     "middle to pause.",
     "This game has no tilt controls.",
     "Steer with the left stick or D-pad. In local multiplayer, use a controller slot for each "
     "player or share the screen using the touch areas. Start opens the game's pause menu.",
     "Saving minotaurs builds your multiplier. In Solar Rescue, intercept rocks and catch "
     "minotaurs before they fall into the sun. Enough debris can turn the sun into a black hole."},
    {"minotron",
     "Clear arenas of enemies and rescue the little animals. Normal uses manual aim. Assisted "
     "adds a helper droid with a smaller pickup roster. Simplified aims and fires automatically. "
     "Hard restricts power-ups to the original Llamatron set.",
     "Drag to move. In Adaptive, the first touch steers and the second aims. A quick aiming "
     "swipe locks the firing direction so you can strafe. Fixed handedness layouts assign "
     "movement and aim to opposite sides. Simplified needs only the movement touch.",
     "This game has no tilt controls.",
     "Move with the left stick or D-pad. Aim and fire with the right stick or the four face "
     "buttons as directions. Shoulders and triggers can fire along your current aim. In "
     "Simplified, focus on moving and dodging.",
     "Pick up power-ups and rescue animals as you clear the wave. Use the game's Resume Best "
     "feature to revisit a reached wave and improve the score you brought into it."},
    {"deflex",
     "The ball moves on its own. Place one of two angled deflectors in its path to turn it "
     "toward targets. Each level has its own layout and objective.",
     "Tap the left or right deflector at the bottom. Time the tap so the ball reaches the "
     "deflector at the right point in its path.",
     "This game has no tilt controls.",
     "Use the bottom face button, D-pad left or left-stick left for one deflector. Use the "
     "right face button, D-pad right or left-stick right for the other. Release before placing "
     "another deflector of the same kind.",
     "Watch the incoming diagonal and plan where the next bounce will send the ball. "
     "Unnecessary placements can cost shell on levels that charge for deflectors."},
    {"goatup",
     "Climb an endless tower as it scrolls. Eat grass, kiss billy goats and build a trail of "
     "kids. Keep jumping upward to stay ahead of the bottom of the screen.",
     "Drag horizontally in the movement area and hold the jump area to jump. The default "
     "puts jump on the far right. Choose the mirrored control layout for jump on the left.",
     "Choose the tilt control layout. Lean left or right to move and touch anywhere to jump.",
     "Move with the left stick or D-pad and press the bottom face button to jump. Hold jump "
     "through a climb when you want to keep hopping.",
     "Use the platforms to reach grass and other goats, but leave enough time to climb before "
     "the screen overtakes you. Your trail of kids can help you deal with enemies."},
    {"minos",
     "Pilot a lander into the cavern, collect the requested object, then fly it back out. "
     "Read the mission briefing and watch fuel and shield on the way down and back.",
     "In the phone layout, drag in the lower half to rotate and hold in the upper half for "
     "thrust. Tablet layouts split steering and thrust across the sides, with a mirrored "
     "option. Use short bursts to land gently.",
     "Tilt can influence projectile drift. When using tilt steering, lean left or right to "
     "rotate and keep using the thrust touch. Look for the tilt option in the pause menu "
     "when the game detects motion hardware and a controller.",
     "Rotate with the left stick or D-pad and thrust with the bottom face button or right "
     "shoulder. Right-stick left/right or the difference between RT and LT influences "
     "projectile drift.",
     "Turn early to counter your momentum. Keep enough fuel for the return trip. A hard "
     "landing, collisions or running dry can eat through your shield."},
    {"gridrunner",
     "Sweep across the grid and shoot down waves of enemies. Your ship fires automatically. "
     "Pure begins at the start, Casual starts from a reached stage, and Survival has its "
     "own rules and leaderboard.",
     "Drag to move the ship relative to your finger. Mode 1 uses normal touch movement and "
     "Mode 2 accelerates it. Lift and reposition your finger to begin another drag.",
     "Gridrunner and Gridrunner Classic have no tilt controls.",
     "Use the left stick or D-pad. In Mode 1 movement starts fast and holding the bottom "
     "face button slows it. Mode 2 starts slower and holding the same button speeds it up.",
     "Keep moving and watch threats approaching from the edges. Gridrunner Classic is a "
     "separate VIC-20-inspired game on the same iOX icon. It uses drag or left stick/D-pad "
     "movement and automatic fire."},
    {"fiveaday",
     "Fly down the tunnel, avoid hazards and shoot enemies. Weapons fire automatically. "
     "Collect the five progress fruits to open the way to the next section.",
     "Touch and drag from your starting point to steer around the tunnel. A held touch "
     "speeds up the departure when you leave a section.",
     "Enable tilt in the pause menu and lean to steer around the tunnel. A held touch "
     "still speeds up departure.",
     "Steer with the left stick or D-pad. Holding a direction or the bottom, left or top "
     "face button speeds up departure.",
     "Watch the tunnel wall as well as the enemies ahead. Pick up fruit when you have a "
     "clear line to it. Collected fruit contributes to the fruit-set bonuses."},
    {"superoxwars",
     "Fly up the screen through waves of enemies and ground targets. The ship fires "
     "automatically. Blue and red pickups contribute to separate scores and change "
     "the support and shots available to you.",
     "Drag to move the ship. Reposition your finger as needed for room to dodge.",
     "Lean left or right to tilt the world, shifting layered scenery and influencing enemy "
     "bullets. With a controller connected, the game's pause menu can turn physical tilt off.",
     "Move with the left stick or D-pad. Hold the bottom face button for precision movement. "
     "Lean the world with the right stick or RT minus LT. Center the stick and release the "
     "triggers to hand world influence back to physical tilt when enabled.",
     "Favour one colour to build its score and strengthen that side. Collecting the other "
     "colour shifts the balance, so choose a route that matches the score you are chasing."},
    {"goatup2",
     "Explore stages, collect items and find the exit. Use jumps and the goat's fart attack "
     "to handle enemies. Checkpoints let you reattempt the tricky parts of a stage.",
     "Drag in the movement area and hold the jump area to jump. The default places jump "
     "at lower right. The mirrored layout puts jump on the left. Each touch keeps its "
     "role until you lift it.",
     "Enable tilt in the game's pause options, then lean left or right to move. Touch "
     "anywhere to jump.",
     "Move with the left stick or D-pad. Small stick movements allow finer positioning. "
     "Press the bottom face button to jump and Start for the game's pause menu.",
     "Look for checkpoints and routes through hazards. The built-in editor also lets you "
     "make and play your own stages."},
}};

constexpr bool guidesMatchCatalog() {
    for (size_t i = 0; i < kGameCatalog.size(); ++i)
        if (std::string_view(kGameGuides[i].id) != kGameCatalog[i].id)
            return false;
    return true;
}
static_assert(guidesMatchCatalog(), "Supply a guide for each game in catalog order");
} // namespace mino
