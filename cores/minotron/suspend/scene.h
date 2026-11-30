#pragma once
#include "run_state_io.h"

namespace NEON_GAME::Neon_Internals {
class theGame;
struct RunPhaseState {
    int idleTimer, lastBeast;
    bool buttonDebounce;
    float fade;
};
RunPhaseState gameplayRunState();
void restoreGameplayRunState(const RunPhaseState &);
bool writeSuspendedScene(mino::RunStateWriter &, const theGame &);
bool restoreSuspendedScene(mino::RunStateReader &, theGame &);
} // namespace NEON_GAME::Neon_Internals
