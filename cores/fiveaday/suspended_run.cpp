#include "world.h"
#include "run_state_io.h"

#include <memory>
#include <tuple>
#include <unordered_map>

namespace fiveaday {
namespace {

using mino::RunStateReader;
using mino::RunStateWriter;

template <class Archive, class Point> void point(Archive &io, Point &p) { io(p.x, p.y); }

template <class Archive, class C> void colour(Archive &io, C &c) {
    io(c.r, c.g, c.b, c.a);
}

template <class E> void enumValue(RunStateWriter &io, E value, E, E) { io(int(value)); }

template <class E> void enumValue(RunStateReader &io, E &value, E first, E last) {
    int raw = 0;
    io(raw);
    if ((raw < int(first) || raw > int(last)) && raw != int(E::GameOver))
        io.reject();
    value = E(raw);
}

template <class Archive, class State> void entity(Archive &io, State &e) {
    using T = std::remove_const_t<State>;
    point(io, e.position);
    point(io, e.velocity);
    point(io, e.scale);
    colour(io, e.colour);
    io(e.type, e.frame, e.health, e.age, e.radius, e.angle, e.dead, e.culled, e.collidable);
    if constexpr (std::is_base_of_v<Wrapped, T>) {
        point(io, e.retained);
        io(e.targetRadius, e.cullMargin, e.spinOffset, e.heading, e.cameraCoupling, e.wrapX, e.wrapY,
           e.wrapped, e.floating);
    }
    if constexpr (std::is_base_of_v<Attacker, T>) {
        io(e.suppressDeathBlast, e.damageRange, e.formationMember, e.carrier, e.enraged,
           e.formationLocked, e.armed, e.killedNow, e.wasHit, e.reward, e.weight, e.deathTicks,
           e.missileTicks, e.missileInterval, e.missileChance, e.shotTicks, e.shotInterval,
           e.shotChance, e.shotMode, e.formationColour, e.shotCount, e.missileFrame, e.shotSpread,
           e.gunAngle, e.gunAngleStep, e.missileHeading, e.missileTurn, e.missileRadius, e.turnStep,
           e.speed, e.orbitRadius, e.orbitGain, e.distance, e.tailDecay, e.tailLength,
           e.aimThreshold, e.shotSpeed, e.historyCursor);
        point(io, e.missileScale);
        point(io, e.course);
        for (auto &p : e.history)
            point(io, p);
    }
    if constexpr (std::is_same_v<T, Ship>) {
        enumValue(io, e.state, Ship::State::Flying, Ship::State::Bonus);
        point(io, e.impulse);
        point(io, e.cameraOrigin);
        io(e.targetHeading, e.turnRate, e.cameraTurn, e.flame, e.displayHealth, e.speedMultiplier,
           e.integrity, e.weaponEnergy, e.travel, e.damageTravel, e.hitFlash, e.exitAcceleration,
           e.damageSounds_, e.burstCount, e.burstTimeout, e.fireTicks, e.fireInterval, e.waitTicks,
           e.collected, e.shieldTicks, e.chasing, e.trailCursor);
        for (auto &p : e.trail)
            point(io, p);
    } else if constexpr (std::is_same_v<T, ScoreText>) {
        io.text(e.text);
        point(io, e.offset);
        io(e.advance, e.columns, e.lastScore, e.remaining, e.popup);
    } else if constexpr (std::is_same_v<T, Bullet>) {
        io(e.burst);
        point(io, e.initialVelocity);
    } else if constexpr (std::is_same_v<T, EnemyShot>) {
        io(e.ticks);
    } else if constexpr (std::is_same_v<T, HomingMissile>) {
        io(e.lifetime, e.retireWhenCulled);
    } else if constexpr (std::is_same_v<T, Bomber>) {
        io(e.bombTicks, e.bombInterval, e.soundTicks, e.soundInterval);
    } else if constexpr (std::is_same_v<T, Bomb>) {
        io(e.state, e.fuse, e.shotCount, e.spin, e.triggerRadius);
    } else if constexpr (std::is_same_v<T, Miner>) {
        io(e.mineTravel, e.mineSpacing, e.spawnRange, e.baseTurn, e.mineStyle);
    } else if constexpr (std::is_same_v<T, Mine>) {
        io(e.remaining, e.spin);
    } else if constexpr (std::is_same_v<T, Jellyfish>) {
        io(e.phase, e.phaseTicks, e.restTicks, e.diveTicks, e.shotTicks, e.shotInterval, e.shotCount,
           e.topSpeed, e.speed, e.targetHeading, e.travel, e.baseWidth, e.reflectionLatch);
    } else if constexpr (std::is_same_v<T, PinkPlane>) {
        io(e.shotPattern, e.soundPattern, e.patternCursor, e.phase, e.phaseTicks, e.restTicks,
           e.diveTicks, e.pulses, e.pulseCount, e.beatTicks, e.beatInterval, e.shotCount,
           e.targetHeading, e.speed);
    } else if constexpr (std::is_same_v<T, DecoyCloud>) {
        io(e.phase, e.phaseTicks, e.restTicks, e.diveTicks, e.bursts, e.burstCount, e.shotTicks,
           e.shotInterval, e.targetHeading, e.speed);
    } else if constexpr (std::is_same_v<T, Boss>) {
        io(e.maximumHealth, e.healthFraction, e.displayHealth, e.hitFlash, e.reflectionLatch);
    } else if constexpr (std::is_same_v<T, Fruit>) {
        if constexpr (std::is_same_v<Archive, RunStateWriter>) {
            io(int(e.state));
        } else {
            int state = 0;
            io(state);
            if (state < 0 || state > int(Fruit::State::Carried))
                io.reject();
            e.state = Fruit::State(state);
        }
        point(io, e.drift);
        io(e.spin, e.energy, e.index, e.minotaur);
    } else if constexpr (std::is_same_v<T, Cloud>) {
        io(e.phase, e.phaseStep, e.spin, e.minAlpha, e.targetAlpha, e.alphaScale, e.flash);
        colour(io, e.flashColour);
    } else if constexpr (std::is_same_v<T, Explosion>) {
        io(e.progress, e.progressStep, e.growth);
    } else if constexpr (std::is_same_v<T, Glow>) {
        io(e.fade);
    } else if constexpr (std::is_same_v<T, ProgressFruit>) {
        io(e.state, e.slideTicks, e.slideStep, e.spin);
    } else if constexpr (std::is_same_v<T, BonusFruit>) {
        io(e.spin, e.travel);
    } else if constexpr (std::is_same_v<T, Dash>) {
        io(e.travel);
    } else if constexpr (std::is_same_v<T, StageSun>) {
        io(e.flashColour, e.flashRadius, e.sounded, e.released);
    } else if constexpr (std::is_same_v<T, GameOverFruit>) {
        point(io, e.target);
        io(e.spin, e.delay, e.state);
    }
}

// Tuple positions are saved type IDs. Append new types when extending this format.
using Actors = std::tuple<ScoreText, Bullet, EnemyShot, Attacker, HomingMissile, Bomber, Bomb,
                          MinotaurKiller, Miner, Mine, Jellyfish, PinkPlane, DecoyCloud, Boss, Fruit,
                          Cloud, Explosion, Glow, ProgressFruit, BonusFruit, Dash, StageSun,
                          GameOverFruit>;

template <size_t I> bool saveActor(RunStateWriter &io, const Entity &e) {
    using T = std::tuple_element_t<I, Actors>;
    if (typeid(e) != typeid(T))
        return false;
    io(uint32_t(I));
    entity(io, static_cast<const T &>(e));
    return true;
}

template <size_t... I>
bool saveActor(RunStateWriter &io, const Entity &e, std::index_sequence<I...>) {
    return (saveActor<I>(io, e) || ...);
}

template <size_t I> std::unique_ptr<Entity> loadActor(World &world, RunStateReader &io) {
    using T = std::tuple_element_t<I, Actors>;
    std::unique_ptr<T> value;
    if constexpr (std::is_constructible_v<T, World &, RestoreActor>)
        value = std::make_unique<T>(world, RestoreActor{});
    else
        value = std::make_unique<T>(world);
    entity(io, *value);
    return value;
}

template <size_t... I>
std::unique_ptr<Entity> loadActor(World &world, RunStateReader &io, std::index_sequence<I...>) {
    using Loader = std::unique_ptr<Entity> (*)(World &, RunStateReader &);
    constexpr Loader loaders[]{loadActor<I>...};
    uint32_t tag = 0;
    io(tag);
    return io.valid() && tag < sizeof...(I) ? loaders[tag](world, io) : nullptr;
}

template <class W> auto lists(W &w) {
    return std::array{&w.bullets, &w.effects, &w.fruits, &w.enemies, &w.shots, &w.clouds,
                      &w.scenery, &w.hud};
}

template <class Archive, class W> void transferWorld(Archive &io, W &w) {
    point(io, w.input.direction);
    io(w.input.held);
    auto &l = w.currentLaunch;
    point(io, l.position);
    io(l.heading, l.turnScale, l.speedScale, l.orbitRadius, l.orbitGain, l.sideSign, l.formation,
       l.horizontal);
    point(io, w.camera);
    point(io, w.bossPosition);
    io(w.cameraAngle, w.progress, w.progressStep, w.week, w.month, w.year, w.scoreMultiplier,
       w.level, w.score, w.lives, w.fruitCount, w.fruitSets, w.formationKills, w.formations,
       w.formationBonusMultiplier, w.sky, w.cloudColour, w.achievements, w.sequencePaused,
       w.gameOver, w.paused, w.demo, w.tilt, w.gameOverFade, w.finalSky, w.finalCloud,
       w.gameOverTicks, w.letterFeedbackPending, w.letterFeedbackTicks, w.bossLaunched,
       w.bossDefeated, w.cleanStage, w.perfectDay, w.openingTutorial, w.repairHintPending,
       w.bossHintPending, w.bonusRemaining, w.bonusTicks, w.bonusInterval, w.ordinaryFruitTotal,
       w.powerFruitTotal, w.lifetimePlanes, w.lifetimeFruit, w.lifetimeMinotaurs, w.minotaursLost,
       w.damageTaken);
    const auto integer = [](auto &ar, auto &n) { ar(n); };
    io.sequence(w.bonusFrames, integer, 4096);
    io.sequence(w.awardMessages, integer, 1024);
    io(w.goal, w.levelEndedTicks, w.population, w.spawnTicks, w.spawnInterval, w.populationLimit,
       w.ticks);
    io.text(w.script);
    for (auto &m : w.messages) {
        io.text(m.text);
        io(m.row, m.ticks);
        colour(io, m.colour);
    }
    entity(io, w.ship);
    entity(io, w.scoreDisplay);
}

using ActorIndices = std::make_index_sequence<std::tuple_size_v<Actors>>;
} // namespace

bool World::writeSuspendedRun(RunStateWriter &io) const {
    if (gameOver || paused || demo || !checkpoint.empty())
        return false;
    io(random.state(), uint64_t(bonusCursor), uint64_t(scriptCursor));
    transferWorld(io, *this);

    // Preserve both scheduler order and cross-list carrier links.
    std::unordered_map<const Entity *, uint32_t> ids;
    for (const auto *head : lists(*this))
        for (auto *actor = *head; actor; actor = actor->next)
            ids.emplace(actor, uint32_t(ids.size() + 1));
    for (const auto *head : lists(*this)) {
        uint32_t count = 0;
        for (auto *actor = *head; actor; actor = actor->next)
            ++count;
        io(count);
        for (auto *actor = *head; actor; actor = actor->next) {
            if (!saveActor(io, *actor, ActorIndices{}))
                return false;
            if (const auto *fruit = dynamic_cast<const Fruit *>(actor)) {
                uint32_t parent = 0;
                if (fruit->state == Fruit::State::Carried && fruit->parent) {
                    const auto found = ids.find(fruit->parent);
                    if (found == ids.end())
                        return false;
                    parent = found->second;
                }
                io(parent);
            }
        }
    }
    return true;
}

bool World::restoreSuspendedRun(RunStateReader &io) {
    uint32_t seed = 0;
    uint64_t bonus = 0, command = 0;
    io(seed, bonus, command);
    transferWorld(io, *this);
    if (!io.valid() || gameOver || paused || demo || bonus > bonusFrames.size() ||
        command > script.size() + 1)
        return false;

    std::vector<Entity *> actors{nullptr};
    std::vector<std::pair<Fruit *, uint32_t>> links;
    for (auto *head : lists(*this)) {
        uint32_t count = 0;
        io(count);
        if (!io.valid() || *head || count > 65536)
            return false;
        Entity *tail = nullptr;
        for (uint32_t i = 0; i < count; ++i) {
            auto owned = loadActor(*this, io, ActorIndices{});
            if (!io.valid() || !owned)
                return false;
            if (auto *fruit = dynamic_cast<Fruit *>(owned.get())) {
                uint32_t id = 0;
                io(id);
                links.emplace_back(fruit, id);
            }
            auto *actor = owned.release();
            actors.push_back(actor);
            actor->prev = tail;
            if (tail)
                tail->next = actor;
            else
                *head = actor;
            tail = actor;
        }
    }
    if (!io.complete())
        return false;
    for (const auto &[fruit, id] : links) {
        if (!id)
            continue;
        if (id >= actors.size() || fruit->state != Fruit::State::Carried)
            return false;
        fruit->parent = dynamic_cast<Attacker *>(actors[id]);
        if (!fruit->parent)
            return false;
    }
    bonusCursor = size_t(bonus);
    scriptCursor = size_t(command);
    random.seed(seed);
    return true;
}

} // namespace fiveaday
