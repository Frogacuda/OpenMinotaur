#pragma once

#include "game_states.h"
#include "run_state_io.h"

namespace minos::suspend {

bool writePlay(mino::RunStateWriter &, const PlayState &);
bool readPlay(mino::RunStateReader &, PlayState &candidate, PlayState &live, GameServices &);
void writeMap(mino::RunStateWriter &, const cavern::StripMap &);
bool readMap(mino::RunStateReader &, cavern::StripMap &);

} // namespace minos::suspend
