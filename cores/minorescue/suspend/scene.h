#pragma once
#include "run_state_io.h"

namespace NEON_GAME::Neon_Internals {
class spaceWars;
bool writeSuspendedScene(mino::RunStateWriter &, const spaceWars &);
bool restoreSuspendedScene(mino::RunStateReader &, spaceWars &);
} // namespace NEON_GAME::Neon_Internals
