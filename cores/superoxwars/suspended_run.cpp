#include "suspend_state.h"
#include "air_enemy.h"
#include "effects.h"
#include "frontend.h"
#include "ground_features.h"
#include "original_tables.h"
#include "pickups.h"
#include "projectiles.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <tuple>
#include <utility>

namespace superoxwars {
namespace {
using mino::RunStateReader;
using mino::RunStateWriter;
using suspend::colour;
using suspend::point;

// The source divides by the scripted pod count. Zero-count waves still
// launch one pod and leave an infinity in the inactive scheduler afterward.
void waveFraction(RunStateWriter &io, float value) {
    uint32_t bits;
    std::memcpy(&bits, &value, sizeof(bits));
    io(bits);
}

void waveFraction(RunStateReader &io, float &value) {
    uint32_t bits = 0;
    io(bits);
    std::memcpy(&value, &bits, sizeof(bits));
    if (std::isnan(value))
        io.reject();
}

template <class Archive, class Phase> void airPhase(Archive &io, Phase &p) {
    point(io, p.target);
    point(io, p.towards);
    point(io, p.cruise);
    point(io, p.acceleration);
    point(io, p.damping);
    io(p.gates, p.clock, p.spin, p.spinDamping, p.wobble, p.signClock, p.signStep, p.targetX,
       p.targetY, p.nearX, p.nearY, p.forwardSpeed, p.gunSpeed, p.gunRate, p.gunType, p.gunChance,
       p.eventChance);
}

template <class Archive, class Actor> void transferActor(Archive &io, Actor &a) {
    using T = std::remove_const_t<Actor>;
    suspend::base(io, a);
    if constexpr (std::is_base_of_v<GroundEnemy, T>) {
        io(a.cell, a.armour, a.archetype, a.bias, a.reward, a.deathSound, a.gunState, a.burstCount,
           a.burstLeft, a.gunMode, a.gunChance, a.shotCount, a.layerFrame, a.layerPalette,
           a.gunClock, a.warmup, a.cooldown, a.interval, a.spread, a.turnRate, a.spin, a.pulse,
           a.layerScale, a.layerAlpha, a.baseAngle, a.active, a.departed, a.wasHit);
        point(io, a.layerOffset);
        point(io, a.muzzle);
        point(io, a.emissionOffset);
        point(io, a.emissionMultiplier);
        colour(io, a.baseColour);
        if constexpr (std::is_same_v<Archive, RunStateReader>)
            if (a.cell < 0 || size_t(a.cell) >= a.world.tiles.cells.size())
                io.reject();
    }
    if constexpr (std::is_base_of_v<PlayerBullet, T>)
        io(a.palette, a.impacted, a.arcStep, a.arcRemaining, a.repeatStep, a.repeatInterval,
           a.repeatClock, a.repeatAngle, a.repeatCount);
    if constexpr (std::is_base_of_v<HomingMissile, T>)
        io(a.tracking, a.turnRate, a.speed);

    if constexpr (std::is_same_v<T, Ship>) {
        if constexpr (std::is_same_v<Archive, RunStateWriter>) {
            io(int(a.state));
        } else {
            int state = 0;
            io(state);
            if (state < int(Ship::State::Flying) || state > int(Ship::State::GameOver))
                io.reject();
            a.state = Ship::State(state);
        }
        io(a.shotSpeed, a.fireRate, a.firePhase, a.trailDistance, a.stateTicks, a.trailCursor,
           a.power, a.shotCycle, a.shotThisTick);
        for (auto &p : a.history)
            point(io, p);
    } else if constexpr (std::is_same_v<T, LaunchPod>) {
        auto &p = a.launch;
        point(io, p.position);
        io(p.phase, p.phaseStep, p.secondPhase, p.secondStep, p.amplitude, p.archetype, p.path,
           p.ordinal, p.waveOrdinal, p.group, p.fraction, a.remaining);
    } else if constexpr (std::is_same_v<T, AirEnemy>) {
        for (auto &p : a.phases)
            airPhase(io, p);
        point(io, a.previousStep);
        point(io, a.originScale);
        point(io, a.externalAcceleration);
        io(a.shotCount, a.deathShotCount, a.deathShotType, a.shotSpread, a.shotJitter,
           a.speedVariation, a.deathShotSpread, a.phase, a.archetype, a.lifeTicks, a.armour,
           a.reward, a.groupIndex, a.paletteSlot, a.displayScale, a.wobble, a.wobblePhase,
           a.wobbleStep, a.gunClock, a.lastTravel, a.wasHit);
    } else if constexpr (std::is_same_v<T, Crater>) {
        io(a.phase, a.phaseStep);
        point(io, a.positionDelta);
        const uint32_t *cycles[] = {nullptr, original::CraterColours.data(),
                                    original::EdgeColours.data()};
        if constexpr (std::is_same_v<Archive, RunStateWriter>) {
            const auto found = std::find(std::begin(cycles), std::end(cycles), a.cycle);
            io(uint32_t(found - std::begin(cycles)));
        } else {
            uint32_t index = 0;
            io(index);
            if (index >= std::size(cycles))
                io.reject();
            else
                a.cycle = cycles[index];
        }
    } else if constexpr (std::is_same_v<T, Ear>) {
        io(a.hingeState, a.hingeStep, a.queued);
    } else if constexpr (std::is_same_v<T, Fence>) {
        io(a.material);
    } else if constexpr (std::is_same_v<T, Mine>) {
        io(a.countdown, a.column, a.scriptRow);
    } else if constexpr (std::is_same_v<T, Pyramid>) {
        io(a.activated, a.countdown, a.period, a.missiles, a.spawnPhase);
    } else if constexpr (std::is_same_v<T, ColourOrb>) {
        io(a.clock, a.clockRate);
    } else if constexpr (std::is_same_v<T, Follower>) {
        io(a.slot, a.lifetime, a.decay);
    } else if constexpr (std::is_same_v<T, LifePickup>) {
        io(a.collected, a.fade);
    } else if constexpr (std::is_same_v<T, LifeToken>) {
        io(a.side, a.slot, a.state, a.progress, a.targetX);
    } else if constexpr (std::is_same_v<T, EnemyBullet>) {
        io(a.lifetime, a.paletteSlot);
    } else if constexpr (std::is_same_v<T, ShotSpark>) {
        io(a.paletteSlot, a.fade, a.turn, a.clock);
    } else if constexpr (std::is_same_v<T, Butterfly>) {
        io(a.wingPhase);
    } else if constexpr (std::is_same_v<T, Explosion>) {
        io(a.opacity, a.fade, a.growth);
    } else if constexpr (std::is_same_v<T, FloatingScore>) {
        io.text(a.digits);
        io(a.paletteSlot, a.opacity);
    } else if constexpr (std::is_same_v<T, Fragment>) {
        io(a.travel, a.spin, a.clock, a.lifetimeRate, a.gravity);
    }
}

// Tuple positions are the saved type IDs. Scene and frontend actors have
// separate IDs because their original owners supply constructor bindings.
using Actors = std::tuple<Ship, PlayerBullet, LaunchPod, AirEnemy, GroundEnemy, Crater, Eyeball,
                          Nose, Horn, Ear, Tooth, Flower, Fox, Fence, Mine, Pyramid, ColourOrb,
                          BonusTile, WeaponPickup, Follower, LifePickup, LifeToken, OxBlock,
                          EnemyBullet, ShotSpark, HomingMissile, Butterfly, Explosion,
                          FloatingScore, Fragment>;
using ActorIndices = std::make_index_sequence<std::tuple_size_v<Actors>>;

template <size_t I> bool writeActor(RunStateWriter &io, const Entity &entity) {
    using T = std::tuple_element_t<I, Actors>;
    if (typeid(entity) != typeid(T))
        return false;
    io(uint32_t(I));
    transferActor(io, static_cast<const T &>(entity));
    return true;
}

template <size_t... I>
bool writeActor(RunStateWriter &io, const Entity &entity, std::index_sequence<I...>) {
    return (writeActor<I>(io, entity) || ...) || suspend::writeSceneActor(io, entity) ||
           suspend::writeFrontendActor(io, entity);
}

template <size_t I> std::unique_ptr<Entity> readActor(RunStateReader &io, World &world) {
    using T = std::tuple_element_t<I, Actors>;
    std::unique_ptr<T> value;
    if constexpr (std::is_constructible_v<T, World &, RestoreActor>)
        value = std::make_unique<T>(world, RestoreActor{});
    else
        value = std::make_unique<T>(world);
    transferActor(io, *value);
    return value;
}

template <size_t... I>
std::unique_ptr<Entity> readActor(RunStateReader &io, Scene &scene, Frontend &frontend,
                                  std::index_sequence<I...>) {
    using Loader = std::unique_ptr<Entity> (*)(RunStateReader &, World &);
    constexpr Loader loaders[]{readActor<I>...};
    uint32_t kind = 0;
    io(kind);
    if (!io.valid())
        return {};
    if (kind < sizeof...(I))
        return loaders[kind](io, scene.world);
    auto value = suspend::readSceneActor(io, scene, suspend::LocalActor(kind));
    if (value)
        return value;
    return suspend::readFrontendActor(io, scene.world, frontend, suspend::LocalActor(kind));
}

template <class Archive, class W> void transferWorld(Archive &io, W &w) {
    point(io, w.input.movement);
    point(io, w.input.analogMovement);
    io(w.input.alternate, w.input.worldInfluence);
    io(w.tiles.cells, w.tiles.rowOffset);
    for (auto &p : w.tiles.positions)
        point(io, p);
    point(io, w.tiles.origin);
    point(io, w.tiles.scroll);
    point(io, w.tiles.scale);
    io(w.ticks, w.paused, w.demo, w.gameMode, w.backgroundMode, w.terminalTilesRemaining);
    auto &present = w.presentation;
    auto &fb = present.feedback;
    io(fb.inputFlipped, fb.rotation, fb.x, fb.y, fb.scaleX, fb.scaleY, fb.colour[0], fb.colour[1],
       fb.colour[2], fb.colour[3], present.pulse, present.shakeTicks);
    point(io, present.textScroll);
    io(w.lives, w.area, w.level, w.score, w.redScore, w.blueScore, w.particleBudget,
       w.blueRemaining, w.redRemaining, w.blueTotal, w.redTotal, w.bossPresent,
       w.sessionAchievements, w.blueCollected, w.redCollected, w.foxFound,
       w.enemyBulletOverride, w.enemyBulletFrame, w.enemyBulletPalette, w.weaponFollowers,
       w.soundWanted, w.groupSize, w.groupKills, w.chain, w.oxStreak, w.oxTimer,
       w.lifeTokens[0], w.lifeTokens[1], w.lifeDropBudget, w.enemyShotChance, w.polarityPulse,
       w.polarity, w.weaponPower, w.weaponThreat, w.scrollSpeed, w.healthFade,
       w.relativeControls, w.tabletTouch, w.holdPolarity, w.lateralTilt, w.layerTilt);
    colour(io, w.flowerColour);
    point(io, w.camera);
    point(io, w.scrollDelta);
    point(io, w.contactPosition);
    point(io, w.contactNormal);
    for (auto &c : w.palette)
        colour(io, c);
    for (auto &m : w.messages) {
        io.text(m.text);
        io(m.row, m.x, m.ticks, m.palette);
        colour(io, m.colour);
    }
    io.sequence(w.messageLines, [](auto &ar, auto &m) {
        ar.text(m.text);
        ar(m.x, m.row);
        colour(ar, m.colour);
    }, 1024);
    for (size_t i = 0; i < w.pointers.size(); ++i) {
        point(io, w.pointers[i]);
        point(io, w.touchAnchor[i]);
        point(io, w.touchPrevious[i]);
        point(io, w.touchDelta[i]);
    }
    io(w.pointerHeld, w.touchMoves, w.freshPress, w.pressLatched);
    point(io, w.touchSlope);
    point(io, w.touchStick);
    point(io, w.touchRelative);
}
} // namespace

template <class Archive, class State> void Scene::transferRun(Archive &io, State &s) {
    auto &terrain = s.terrain;
    io(terrain.cursor, terrain.worldRow, terrain.script, terrain.mirrored, terrain.actorGlyph,
       terrain.actorTint, terrain.rowSeeds);
    for (auto &c : terrain.colours)
        colour(io, c);
    auto &w = s.waves;
    io(w.active, w.blocked, w.cursor, w.rowDelay, w.remaining, w.interval, w.countdown,
       w.archetype, w.path, w.group, w.groupCursor, w.ordinal, w.waveOrdinal, w.archetypeCount);
    waveFraction(io, w.fraction);
    waveFraction(io, w.fractionStep);
    io(w.script_, w.seeds_, w.phase_, w.phaseStep_, w.podPhase_,
       w.podPhaseStep_, w.amplitudePhase_, w.amplitudeStep_, w.sweep_, w.sweepStep_);
    io(s.speed, s.boundary, s.bossPhase, s.bonusState, s.bonusTimer, s.seeds, s.flowerPhase,
       s.shotChanceStep);
    for (auto *bonus : {&s.blueBonus, &s.redBonus}) {
        io(bonus->remaining, bonus->initial, bonus->steps, bonus->step, bonus->finalScore);
        io.text(bonus->heading);
        io.text(bonus->detail);
    }
}

bool Scene::writeSuspendedRun(RunStateWriter &io) const {
    if (world.demo || world.paused || !world.player || world.player->state == Ship::State::GameOver ||
        !world.coverageStop.empty())
        return false;
    io(world.random.state());
    transferRun(io, *this);
    transferWorld(io, std::as_const(world));
    for (const auto *head : world.lists) {
        uint32_t count = 0;
        for (auto *actor = head; actor; actor = actor->next)
            ++count;
        io(count);
        for (auto *actor = head; actor; actor = actor->next)
            if (!writeActor(io, *actor, ActorIndices{}))
                return false;
    }
    return true;
}

bool Scene::restoreSuspendedRun(RunStateReader &io, Frontend &frontend) {
    uint32_t seed = 0;
    io(seed);
    transferRun(io, *this);
    transferWorld(io, world);
    if (!io.valid() || world.demo || world.paused || world.area < 0 ||
        world.area >= SupportedAreas || world.level < 0 || world.tiles.rowOffset < 0 ||
        world.tiles.rowOffset >= TileScreen::BufferRows || terrain.script < 0 ||
        size_t(terrain.script) >= original::RowsLength.size() || terrain.cursor < 0 ||
        terrain.cursor >= int(original::RowsLength[size_t(terrain.script)]) ||
        waves.script_ < 0 || size_t(waves.script_) >= original::WavesLength.size() ||
        waves.cursor < 0 || waves.cursor >= int(original::WavesLength[size_t(waves.script_)]))
        return false;
    for (size_t domain = 0; domain < world.lists.size(); ++domain) {
        auto &head = world.lists[domain];
        uint32_t count = 0;
        io(count);
        if (!io.valid() || head || count > 65536)
            return false;
        Entity *tail = nullptr;
        for (uint32_t i = 0; i < count; ++i) {
            auto value = readActor(io, *this, frontend, ActorIndices{});
            if (!io.valid() || !value)
                return false;
            if (auto *ship = dynamic_cast<Ship *>(value.get())) {
                if (world.player || domain != size_t(Domain::Player) ||
                    ship->state == Ship::State::GameOver)
                    return false;
                world.player = ship;
            }
            auto *actor = value.release();
            actor->prev = tail;
            if (tail)
                tail->next = actor;
            else
                head = actor;
            tail = actor;
        }
    }
    if (!world.player)
        return false;
    world.random.seed(seed);
    connect();
    return true;
}

template <class Archive, class State> void Frontend::transferRun(Archive &io, State &f) {
    io(f.selectedLevel, f.selection, f.screenTicks, f.attractIndex, f.attractTick, f.pauseOpacity,
       f.exitOpacity, f.levelPulse, f.pulseDirection, f.fromBeginning, f.touchBlocked,
       f.textRevision, f.clearGrid, f.playRowOffset, f.enterSelect_, f.banked_, f.pendingClear_,
       f.lastPage_);
    const auto number = [](auto &ar, auto &n) { ar(n); };
    io.sequence(f.clearRows, number, 1024);
    io.sequence(f.goals_, number, 64);
    io.sequence(f.writes_, [](auto &ar, auto &line) {
        ar(line.x, line.y, line.colour, line.centred);
        ar.text(line.text);
    }, 1024);
}

void Frontend::writeSuspendedRun(RunStateWriter &io) const {
    transferRun(io, *this);
}

bool Frontend::restoreSuspendedRun(RunStateReader &io) {
    Frontend candidate = *this;
    transferRun(io, candidate);
    if (!io.complete() || candidate.selectedLevel < 0 ||
        size_t(candidate.selectedLevel) >= records.starts.size())
        return false;
    for (int id : candidate.goals_)
        if (id < 0 || size_t(id) >= original::GoalNames.size())
            return false;
    candidate.screen = Screen::Playing;
    candidate.phase = Phase::Play;
    candidate.quitRequested = false;
    *this = std::move(candidate);
    return true;
}
} // namespace superoxwars
