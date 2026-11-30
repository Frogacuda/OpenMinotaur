#include "suspended_run.h"
#include "bge.h"
#include <memory>
#include <tuple>
#include <unordered_map>

namespace minos::suspend {
namespace {
constexpr uint32_t maxActors = 32768;

template <class IO, class V> void vector(IO &io, V &v) {
    io(v.x, v.y);
}

template <class IO, class A> void array(IO &io, A &a) {
    for (auto &value : a)
        io(value);
}

template <class IO, class C> void color(IO &io, C &c) {
    io(c.r, c.g, c.b, c.a);
    for (int k = 0; k < 3; ++k)
        io(c.phase[k], c.speed[k], c.amp[k], c.base[k]);
}

template <class IO, class A> void baseFields(IO &io, A &a) {
    io(a.dead, a.active, a.noWrap, a.touching, a.hit, a.collisionEnabled, a.fc, a.age, a.type,
       a.zOffset, a.spriteIndex, a.drawDelay, a.group, a.flags, a.rot, a.elasticity, a.word0fc,
       a.health, a.hp, a.flashFrames, a.mass, a.size, a.word160, a.wrapped);
    color(io, a.col);
    vector(io, a.pos);
    vector(io, a.vel);
    vector(io, a.drag);
    vector(io, a.wrap);
    vector(io, a.scale);
    vector(io, a.baseScale);
}

template <class IO, class A> void fields(IO &io, A &a) {
    using Actor = std::remove_cv_t<A>;
    baseFields(io, static_cast<std::conditional_t<std::is_const_v<A>, const Entity, Entity> &>(a));
    if constexpr (std::is_base_of_v<MapEntity, Actor>) {
        auto &map = static_cast<std::conditional_t<std::is_const_v<A>, const MapEntity, MapEntity> &>(a);
        io(map.score, map.damage, map.sound, map.column, map.row, map.hidden, map.burstOnClear);
    }
    if constexpr (std::is_base_of_v<Ship, Actor>) {
        io(a.f164, a.fuelPerThrust, a.damage, a.hitDamage, a.thrust, a.thrustTarget, a.launchHold,
           a.rotateHeld, a.thrustHeld, a.rotateSlot, a.thrustSlot, a.touches, a.secondTouch, a.age,
           a.sinceContact, a.analogDrive, a.dying, a.touchedDown, a.impact, a.airborne, a.isLanded,
           a.idleFuel, a.deathTimer, a.landingTimer, a.gunFacing, a.gravity);
        vector(io, a.shake);
        vector(io, a.lastLanding);
        vector(io, a.mapPos);
        vector(io, a.prevMapPos);
    }
    if constexpr (std::is_same_v<Sensor, Actor>) {
        io(a.touching, a.hazard, a.rated, a.sparkDecay, a.weight, a.shipLanded, a.impact);
        vector(io, a.offset);
        vector(io, a.rotated);
        vector(io, a.normal);
        array(io, a.cell);
    }
    if constexpr (std::is_same_v<Gun, Actor>) {
        io(a.disabled, a.spread, a.jitter, a.dirY, a.speed, a.word1a4, a.burst, a.interval, a.reload,
           a.left, a.wait, a.reloadLeft, a.flash);
        vector(io, a.offset);
        vector(io, a.rotated);
    }
    if constexpr (std::is_same_v<Shot, Actor>) {
        io(a.grow);
    }
    if constexpr (std::is_same_v<ThrustParticle, Actor>) {
        io(a.collides, a.spin, a.growth, a.life, a.fade, a.fall, a.lastTile, a.hot);
    }
    if constexpr (std::is_same_v<Bspark, Actor>) {
        io(a.age, a.ageRate, a.exploChance, a.colourIndex, a.maxScale);
    }
    if constexpr (std::is_same_v<Explo, Actor>) {
        io(a.from, a.to, a.t, a.rate);
    }
    if constexpr (std::is_same_v<Turret, Actor>) {
        vector(io, a.aim);
    }
    if constexpr (std::is_base_of_v<EnemyBull, Actor>) {
        io(a.aimX, a.fall, a.noDrift);
    }
    if constexpr (std::is_same_v<Faller, Actor>) {
        io(a.accel, a.spin, a.spinWhenFalling, a.falling, a.fading);
        vector(io, a.v184);
    }
    if constexpr (std::is_same_v<Saucer, Actor>) {
        io(a.awake, a.triggerDistance, a.phase, a.phaseStep, a.maxVy, a.xSpeed);
    }
    if constexpr (std::is_same_v<ScrambleRocket, Actor>) {
        io(a.launched, a.trigger);
        vector(io, a.dir);
    }
    if constexpr (std::is_same_v<Rocket, Actor>) {
        io(a.timer, a.burstAfter, a.mineRange);
    }
    if constexpr (std::is_same_v<Goat, Actor>) {
        io(a.state, a.lift, a.spin);
    }
    if constexpr (std::is_same_v<MHeart, Actor>) {
        io(a.age, a.ageRate, a.spin, a.alphaScale, a.sizeRate);
        vector(io, a.accel);
    }
    if constexpr (std::is_same_v<WavingMinotaur, Actor>) {
        io(a.phase, a.state, a.hop, a.hopVel, a.hopGravity, a.t, a.spinRate);
        vector(io, a.from);
        vector(io, a.home);
    }
    if constexpr (std::is_same_v<MotherSheep, Actor>) {
        io(a.state, a.heartAngle, a.heartStep, a.pulse, a.hum);
        vector(io, a.wobble);
        vector(io, a.rest);
    }
    if constexpr (std::is_same_v<FloatingScore, Actor>) {
        io(a.first, a.spriteBase, a.alpha, a.fade);
        array(io, a.digits);
    }
    if constexpr (std::is_same_v<DStar, Actor>) {
        io(a.depth, a.phase, a.phaseRate, a.presetting);
    }
    if constexpr (std::is_same_v<RestartPointer, Actor>) {
        vector(io, a.respawn);
        vector(io, a.screen);
    }
    if constexpr (std::is_same_v<PauseButton, Actor>) {
        io(a.baseSize, a.pressed, a.grow, a.growRate, a.glow);
    }
    if constexpr (std::is_same_v<PauseControl, Actor>) {
        io(a.baseSize, a.pressed, a.grow, a.growRate);
    }
    if constexpr (std::is_same_v<Osj, Actor>) {
        io(a.pauseGuide, a.life, a.colourIndex);
    }
    if constexpr (std::is_same_v<TitleStar, Actor>) {
        io(a.spin);
    }
    if constexpr (std::is_same_v<WavingBonusMinotaur, Actor>) {
        io(a.frame, a.leaving);
    }
    if constexpr (std::is_same_v<OpenFeintButton, Actor>) {
        io(a.baseSize, a.pressed, a.grow, a.growRate, a.kill);
    }
    if constexpr (std::is_same_v<Asteroid, Actor>) {
        io(a.spin, a.generation);
    }
    if constexpr (std::is_same_v<Invader, Actor>) {
        io(a.stepX, a.group, a.fireChance, a.dying, a.timer, a.frames, a.spriteBase);
    }
    if constexpr (std::is_same_v<InvBull, Actor>) {
        color(io, a.saved);
    }
    if constexpr (std::is_same_v<Galag, Actor>) {
        io(a.angle, a.angleRate, a.phase, a.phaseRate, a.fall, a.speed);
        vector(io, a.base);
        vector(io, a.wobble);
    }
    if constexpr (std::is_same_v<Grunt, Actor>) {
        io(a.period, a.speed, a.group, a.timer, a.frames);
    }
    if constexpr (std::is_same_v<Tet, Actor>) {
        io(a.hits, a.spinStep);
    }
}

// Indices are the stable serialized kinds for this format version.
using Types = std::tuple<Ship, VicLander, Taxi, AsteroidsSpaceship, Sensor, Gun, Shot,
                         ThrustParticle, Bspark, Explo, Turret, EnemyBull, CavernGoal, OneUp,
                         Faller, Saucer, ScrambleRocket, Rocket, Goat, MHeart, WavingMinotaur,
                         MotherSheep, ScRocket, FloatingScore, DStar, RestartPointer, PauseButton,
                         PauseControl, Osj, TitleStar, WavingBonusMinotaur, OpenFeintButton,
                         Asteroid, Invader, InvBull, Galag, Grunt, Slab, Ball, Tet>;

template <size_t I = 0> bool writeActor(mino::RunStateWriter &io, const Entity &e) {
    if constexpr (I == std::tuple_size_v<Types>) {
        return false;
    } else {
        using Actor = std::tuple_element_t<I, Types>;
        if (typeid(e) != typeid(Actor))
            return writeActor<I + 1>(io, e);
        const auto &a = static_cast<const Actor &>(e);
        io(uint32_t(I + 1));
        if constexpr (std::is_same_v<Actor, PauseControl>)
            io(uint32_t(a.action));
        fields(io, a);
        io(a.game != nullptr);
        return true;
    }
}

template <size_t I = 0>
std::unique_ptr<Entity> readActor(mino::RunStateReader &io, uint32_t kind, PlayState &live,
                                  GameServices &owner) {
    if constexpr (I == std::tuple_size_v<Types>) {
        return {};
    } else {
        if (kind != I + 1)
            return readActor<I + 1>(io, kind, live, owner);
        using Actor = std::tuple_element_t<I, Types>;
        std::unique_ptr<Actor> a;
        if constexpr (std::is_same_v<Actor, PauseControl>) {
            uint32_t action = 0;
            io(action);
            if (action > uint32_t(PauseControl::Action::Tilt))
                return {};
            a = std::make_unique<Actor>(PauseControl::Action(action));
        } else {
            a = std::make_unique<Actor>();
        }
        fields(io, *a);
        bool hasGame = false;
        io(hasGame);
        a->game = hasGame ? &owner : nullptr;
        a->g = &live;
        return a;
    }
}

template <class P> auto lists(P &p) {
    return std::tie(p.shots, p.shipList, p.list2d8, p.list2dc, p.debris, p.touchList,
                    p.bounceList, p.list2ec, p.list2f0);
}

template <class IO, class E, class Link> void actorLinks(IO &io, E &e, Link link) {
    if constexpr (std::is_const_v<E>) {
        if (auto *ship = dynamic_cast<const Ship *>(&e))
            for (auto *child : ship->children)
                link(io, child);
        if (auto *sensor = dynamic_cast<const Sensor *>(&e))
            link(io, sensor->ship);
        if (auto *gun = dynamic_cast<const Gun *>(&e))
            link(io, gun->ship);
    } else {
        if (auto *ship = dynamic_cast<Ship *>(&e)) {
            for (size_t i = 0; i < std::size(ship->children); ++i) {
                link(io, ship->children[i]);
                if (ship->children[i] &&
                    !(i < 5 ? dynamic_cast<Sensor *>(ship->children[i]) != nullptr
                            : dynamic_cast<Gun *>(ship->children[i]) != nullptr))
                    io.reject();
            }
        }
        if (auto *sensor = dynamic_cast<Sensor *>(&e))
            link(io, sensor->ship);
        if (auto *gun = dynamic_cast<Gun *>(&e))
            link(io, gun->ship);
    }
}

bool writeLists(mino::RunStateWriter &io, const PlayState &p) {
    std::unordered_map<const Entity *, uint32_t> ids;
    uint32_t next = 1;
    bool valid = true;
    auto write = [&](const Entity *head) {
        uint32_t count = 0;
        for (auto *e = head; e && valid; e = e->next) {
            valid = next <= maxActors && ids.emplace(e, next++).second;
            ++count;
        }
        io(count);
        for (auto *e = head; e && valid; e = e->next)
            valid = writeActor(io, *e);
    };
    std::apply([&](auto ...heads) { (write(heads), ...); }, lists(p));
    if (!valid)
        return false;
    std::vector<const Entity *> byId(ids.size() + 1);
    for (auto &id : ids)
        byId[id.second] = id.first;
    for (size_t i = 1; i < byId.size(); ++i) {
        actorLinks(io, *byId[i], [&](auto &archive, auto *target) {
            const auto found = ids.find(target);
            valid = valid && (!target || found != ids.end());
            archive(found == ids.end() ? 0u : found->second);
        });
    }
    return valid;
}

bool readLists(mino::RunStateReader &io, PlayState &p, PlayState &live, GameServices &owner) {
    std::vector<Entity *> ids{nullptr};
    auto read = [&](Entity *&head) {
        uint32_t count = 0;
        io(count);
        if (count > maxActors + 1 - ids.size())
            io.reject();
        Entity *previous = nullptr;
        Entity **link = &head;
        for (uint32_t i = 0; i < count && io.valid(); ++i) {
            uint32_t kind = 0;
            io(kind);
            auto e = readActor(io, kind, live, owner);
            if (!e) {
                io.reject();
                return;
            }
            e->prev = previous;
            *link = e.release();
            previous = *link;
            link = &previous->next;
            ids.push_back(previous);
        }
    };
    std::apply([&](auto &...heads) { (read(heads), ...); }, lists(p));
    for (size_t i = 1; i < ids.size() && io.valid(); ++i) {
        actorLinks(io, *ids[i], [&](auto &archive, auto *&target) {
            using Target = std::remove_reference_t<decltype(*target)>;
            uint32_t id = 0;
            archive(id);
            if (id >= ids.size()) {
                archive.reject();
                return;
            }
            target = dynamic_cast<Target *>(ids[id]);
            if (id != 0 && !target)
                archive.reject();
        });
    }
    return io.valid() && dynamic_cast<Ship *>(p.shipList) && !p.shipList->next;
}

template <class IO, class P> void playFields(IO &io, P &p) {
    io(p.cavernIndex, p.controllerInfluence, p.lateralTilt, p.analog, p.prefsButtons,
       p.prefsControl, p.touchLayout, p.touchGameplayEnabled, p.tiltEnabled, p.touchAvailable,
       p.tiltAvailable, p.controllerAvailable, p.iPad, p.paused, p.updatedMenus,
       p.exitToLauncherRequested, p.frameCount, p.muted, p.volume, p.reset310, p.fuel,
       p.shield, p.cleanRun, p.respawnedThisCavern, p.byte31e, p.cameraY, p.cameraStep,
       p.scrollLimit, p.screenY, p.scrollSpeed, p.flag203808, p.byte442, p.byte443,
       p.pauseGlowRequested, p.pauseRequested, p.gameOver, p.perfectLandingStreak, p.word478,
       p.lives, p.shipKind, p.clearAll, p.landed, p.shotDrift, p.rocketFlags, p.scoreTotal,
       p.launcherTimer, p.sector, p.goalBits, p.goalState, p.awardEligibilityGate, p.minosSaved,
       p.minosSavedTotal, p.cavernRescues, p.lastLandingRating, p.byte398, p.drawMode, p.runState,
       p.bgBright, p.approachTimer, p.buttonLatch, p.bossPresent, p.fuelWarn, p.fuelCritical,
       p.fuelTimer, p.shieldWarn, p.shieldTimer, p.landingBonus, p.rescueBonus, p.bonusPending,
       p.respawnRot, p.respawnLanded, p.hudReady, p.running, p.bgLayer, p.inputFlipped,
       p.byte6d, p.byte6e, p.phase, p.phaseSin, p.firePressed, p.fireHeld, p.keyRepeat,
       p.keyCode, p.keyCount, p.gameFinished, p.endScreenCountdown, p.shake, p.word39c,
       p.tutorial, p.tutorialShown, p.startCavern, p.byte447, p.reportScore, p.reportKind,
       p.missionTime, p.parTime, p.parTimeBase, p.rating, p.ratingShown, p.bgeRate,
       p.scoreBase, p.bonusT, p.bonusTotal, p.bonusPhase, p.bonusTimer, p.fuelBonus, p.timeBonus,
       p.bonusX, p.bonusStep, p.fuelShown, p.bgeKind, p.bgeCurrent, p.bgeIntervals, p.bgePeriod,
       p.bgeWaves, p.bgeGapReload, p.bgeTimer, p.bgeLeft, p.bgeGap, p.bgeColour, p.bgeDx,
       p.bgeAngle, p.bgeSpin, p.bgeSpeed, p.bgeSide, p.byte51, p.fbRot, p.byte70, p.word298,
       p.tipIndex, p.startupReported, p.byte47c, p.maxCavern, p.word484, p.word9d8,
       p.restartBest, p.infoPage);
    vector(io, p.bounceNormal);
    vector(io, p.scrollDelta);
    vector(io, p.bonusPos);
    vector(io, p.respawnPos);
    vector(io, p.contactPos);
    vector(io, p.bgeOrigin);
    array(io, p.padCell);
    array(io, p.bgColour);
    array(io, p.bgFade);
    array(io, p.selCavern);
    array(io, p.textBuf);
    array(io, p.prefs);
    array(io, p.flashOn);
    array(io, p.flashCountReload);
    array(io, p.flashOff);
    array(io, p.flashTimer);
    array(io, p.flashCount);
    array(io, p.fbPos);
    for (auto &c : p.colours)
        color(io, c);
    for (auto &c : p.stmPalette)
        color(io, c);
}

template <class IO, class M> void mapFields(IO &io, M &m) {
    io(m.columns, m.rows, m.fillChar, m.edgeChar, m.firstEdgeChar, m.lastEdgeChar,
       m.featureChar, m.coverChar, m.columnOpen, m.lineInSector, m.atlasColumns, m.tiles,
       m.row, m.column);
    vector(io, m.scroll);
    vector(io, m.origin);
    vector(io, m.fraction);
    vector(io, m.cellSize);
    vector(io, m.scale);
    io(m.atlas.atlasX, m.atlas.atlasY, m.atlas.pitchX, m.atlas.pitchY, m.atlas.marginX,
       m.atlas.marginY, m.atlas.tileW, m.atlas.tileH, m.atlas.textureW, m.atlas.textureH);
    array(io, m.flashModes);
    array(io, m.flashOnTiles);
    array(io, m.flashOffTiles);
    array(io, m.cells);
}
} // namespace

bool writePlay(mino::RunStateWriter &io, const PlayState &p) {
    playFields(io, p);
    for (auto &m : p.slots) {
        io(m.count, m.row, m.colour, m.text != nullptr);
        if (m.text)
            io.text(m.text);
    }
    return writeLists(io, p);
}

bool readPlay(mino::RunStateReader &io, PlayState &p, PlayState &live, GameServices &owner) {
    playFields(io, p);
    for (size_t i = 0; i < std::size(p.slots); ++i) {
        auto &m = p.slots[i];
        bool hasText = false;
        io(m.count, m.row, m.colour, hasText);
        if (hasText) {
            io.text(p.restoredMessages[i]);
            m.text = p.restoredMessages[i].c_str();
            if (m.colour < 0 || m.colour >= int(std::size(p.colours)))
                io.reject();
        }
    }
    return io.valid() && p.runState == 4 && p.running && !p.muted && !p.paused &&
           !p.gameOver && !p.gameFinished && !p.exitToLauncherRequested &&
           unsigned(p.shipKind) < 4 && unsigned(p.cavernIndex) < cavern::kCavernCount &&
           readLists(io, p, live, owner);
}

void writeMap(mino::RunStateWriter &io, const cavern::StripMap &map) {
    mapFields(io, map);
}

bool readMap(mino::RunStateReader &io, cavern::StripMap &map) {
    mapFields(io, map);
    return io.valid() && map.columns == 20 && map.rows == 25 &&
           map.cellSize.x > 0 && map.cellSize.y > 0 && map.atlasColumns > 0 &&
           map.atlas.textureW > 0 && map.atlas.textureH > 0;
}

} // namespace minos::suspend
