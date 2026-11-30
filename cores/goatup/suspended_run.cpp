#include "world.h"
#include "original_tables.h"
#include "suspend_state.h"

namespace goatup {

template <class Archive, class State> void World::transferRun(Archive &io, State &world) {
    auto &tower = world.tower;
    io(tower.scroll, tower.angle, tower.tileStep, tower.fade, tower.dim, tower.smashableVisible);
    for (auto &p : tower.platforms) {
        io(p.active, p.visible, p.smashable, p.level, p.theme, p.offscreenTicks, p.special,
           p.y, p.displacement, p.thicknessScale, p.thickness, p.belt, p.tiles, p.spawnable);
        for (auto &point : p.centres)
            suspend::point(io, point);
    }

    auto &game = world.game;
    io(game.returning, game.pregnant, game.atTop, game.laps, game.lastTheme, game.highestGenerated,
       game.climbSpeed, game.returnSpeed, game.targetClimbSpeed, game.pickupSpeedThreshold,
       game.ticks, game.highestPlatform, game.sessionHighestPlatform, game.flightTicks,
       game.flightWarning, game.flightFlash, game.gameOver, game.lowGravity, game.demo,
       game.summitVisited, game.bridgeJustRemoved, game.diveRequested, game.tallyBegun,
       game.tallyComplete, game.summitBirdSent, game.diveSpacing, game.targetDiveSpacing);

    auto &goat = world.goat;
    suspend::point(io, goat.position);
    suspend::point(io, goat.velocity);
    suspend::point(io, goat.scale);
    suspend::point(io, goat.projectedScale);
    suspend::colour(io, goat.drawColour);
    io(goat.platform, goat.lastPlatform, goat.jumpTicks, goat.kids, goat.rotationLock, goat.heading,
       goat.lastDrive, goat.beltFactor, goat.walked, goat.pregnancy, goat.standingY, goat.angle,
       goat.radius, goat.frame, goat.jumped, goat.touchRebaseRequested, goat.specialLandingSound,
       goat.historyCursor, goat.historyCount);
    for (auto &h : goat.history) {
        suspend::point(io, h.position);
        suspend::point(io, h.scale);
        io(h.angle, h.frame, h.platform, h.platformOffset, h.standingY, h.grounded);
    }

    auto &actors = world.actors;
    io(actors.runBonuses, actors.uniqueRunBonuses, actors.runBillyGoats, actors.runBirths,
       actors.score, actors.mode, actors.hazardGrace, actors.hazardDuration, actors.hazardWarning,
       actors.hazardFlash, actors.pendingKidLoss, actors.rewardKids, actors.achievements,
       actors.paused, actors.tablet, actors.flash, actors.slowDownDeficit, actors.slowDownRemaining,
       actors.slowDownNoticeTicks, actors.effectSequence, actors.effectOrder);
    suspend::colour(io, actors.cyclingBonusColour);
    suspend::colour(io, actors.vulnerableColour);
    suspend::colour(io, actors.protectionColour);

    auto &kids = world.kidState;
    io(kids.tally, kids.releaseOrdinal, kids.tallyMultiplier, kids.mostInRun, kids.statusKind,
       kids.statusTicks);

    auto &fb = world.feedback;
    io(fb.inputFlipped, fb.rotation, fb.x, fb.y, fb.scaleX, fb.scaleY, fb.colour[0], fb.colour[1],
       fb.colour[2], fb.colour[3]);
    io(world.paused, world.zoneTicks, world.captionTicks, world.summitTicks, world.goalTicks,
       world.goal, world.feedbackPhase, world.touching_, world.kidReleaseTicks_,
       world.bridgeFeedback_);
    io.text(world.caption);
    io.text(world.summitCaption);
}

void World::writeSuspendedRun(mino::RunStateWriter &io) const {
    io(random.state());
    transferRun(io, *this);
    effects.writeSuspendedRun(io, tower);
    denizens.writeSuspendedRun(io);
    kids.writeSuspendedRun(io);
}

bool World::restoreSuspendedRun(mino::RunStateReader &io) {
    uint32_t seed = 0;
    io(seed);
    transferRun(io, *this);
    if (!io.valid() || paused || game.gameOver || game.demo || game.lastTheme < -1 ||
        game.lastTheme > 8 || tower.tileStep <= 0 || goat.kids < 0 ||
        goat.historyCursor >= goat.history.size() || goat.historyCount > goat.history.size() ||
        size_t(kidState.statusKind) >= original::KidMessages.size())
        return false;
    if (!effects.restoreSuspendedRun(io, game, goat) || !denizens.restoreSuspendedRun(io) ||
        !kids.restoreSuspendedRun(io) || !io.complete())
        return false;

    // Runtime bindings and lifetime records come from the fresh World. The
    // next ordinary tick rebuilds the derived HUD and drawing command caches.
    random.seed(seed);
    return true;
}

} // namespace goatup
