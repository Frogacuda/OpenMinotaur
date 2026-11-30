#include "scene.h"
#include "game_entities.h"
#include "neon_modules.h"
#include <iterator>
#include <memory>
#include <tuple>
#include <unordered_map>

namespace NEON_GAME::Neon_Internals {
namespace {
constexpr uint32_t maxActors = 32768;

template <class IO, class V> void vector(IO &io, V &v) { io(v.x, v.y); }

template <class IO, class C> void tint(IO &io, C &c) {
    io(c.r, c.g, c.b, c.a);
    for (int i = 0; i < 3; ++i)
        io(c.phase[i], c.speed[i], c.amp[i], c.base[i]);
}

template <class IO, class A> void array(IO &io, A &a) {
    for (auto &value : a)
        io(value);
}

template <class IO, class E> void entityFields(IO &io, E &e) {
    using Actor = std::remove_cv_t<E>;
    io(e.dead, e.active, e.wrapped, e.noWrap, e.touching, e.hit, e.fc, e.age, e.type,
       e.spriteIndex, e.group, e.flags, e.rot, e.elasticity, e.wrapWidth, e.wrapHeight,
       e.scaleX, e.scaleY, e.hp, e.mass, e.nearest, e.size);
    tint(io, e.col);
    vector(io, e.pos);
    vector(io, e.vel);
    vector(io, e.drag);
    if constexpr (std::is_base_of_v<craft, Actor>) {
        io(e.thrusting, e.drawAngle, e.turnRate, e.joy, e.power, e.autopilot, e.historyCount,
           e.maxSpeed);
        vector(io, e.thrust);
        vector(io, e.force);
        for (auto &position : e.history)
            vector(io, position);
    }
    if constexpr (std::is_base_of_v<spaceCraft, Actor>) {
        io(e.weapon, e.spin, e.spinDecay, e.trailDist, e.apTimer, e.apThrustTimer, e.apThrust,
           e.apReturning);
        array(io, e.phase);
        array(io, e.phaseSpeed);
        vector(io, e.apDir);
    }
    if constexpr (std::is_same_v<Actor, jet>)
        io(e.life, e.distance, e.trailCountdown, e.slot, e.cruise, e.aiPhase, e.aiPhaseSpeed,
           e.aiTurn);
    if constexpr (std::is_same_v<Actor, tank>) {
        io(e.bumped, e.distance, e.trailCountdown, e.powerLevel, e.spin, e.spinDecay,
           e.apTimer, e.pathResult, e.pathLength);
        vector(io, e.apDir);
    }
    if constexpr (std::is_same_v<Actor, jetTrail>)
        io(e.startDist, e.dist, e.baseSize, e.life, e.smoke);
    if constexpr (std::is_same_v<Actor, tankTrail>)
        io(e.startDist, e.dist);
    if constexpr (std::is_base_of_v<_particle, Actor>) {
        io(e.life, e.fade, e.fromDynamic, e.toDynamic, e.sizeStart, e.sizeEnd);
        tint(io, e.from);
        tint(io, e.to);
    }
    if constexpr (std::is_base_of_v<explosion, Actor>)
        io(e.count, e.radius, e.seed);
    if constexpr (std::is_same_v<Actor, scoreExplosion>)
        io(e.colourType, e.digitScale);
    if constexpr (std::is_same_v<Actor, scoreExplosion> ||
                  std::is_same_v<Actor, minotaurLoveHeart>) {
        array(io, e.digits);
        vector(io, e.digitPos);
        if constexpr (std::is_same_v<IO, mino::RunStateWriter>) {
            io(uint32_t(e.digitPtr - e.digits));
        } else {
            uint32_t index = 0;
            io(index);
            if (index >= std::size(e.digits))
                io.reject();
            else
                e.digitPtr = e.digits + index;
        }
    }
    if constexpr (std::is_base_of_v<bull, Actor>)
        io(e.damage, e.bounceShots, e.power);
    if constexpr (std::is_same_v<Actor, saucer>) {
        io(e.big, e.kind, e.moveTimer, e.shotTimer, e.shotReload, e.aimedCount, e.burst,
           e.colourType, e.moveFlags, e.accel);
        vector(io, e.burstVel);
        vector(io, e.maxVel);
        if constexpr (std::is_same_v<IO, mino::RunStateReader>)
            if (unsigned(e.big) > 1)
                io.reject();
    }
    if constexpr (std::is_same_v<Actor, mine>)
        io(e.fuse, e.fuseRate, e.count, e.kind);
    if constexpr (std::is_same_v<Actor, collectible>)
        io(e.spin);
    if constexpr (std::is_same_v<Actor, tankMinotaur>) {
        io(e.countdown, e.cellX, e.cellY);
        tint(io, e.f0cc);
    }
    if constexpr (std::is_same_v<Actor, thePlanet>) {
        io(e.spin, e.orbitDir, e.age2, e.generation, e.flashT, e.flashDecay);
        tint(io, e.flashColour);
    }
    if constexpr (std::is_same_v<Actor, theSun>) {
        io(e.collapsed);
        array(io, e.pulse);
        array(io, e.pulseSpeed);
    }
}

template <class IO, class G> void gunFields(IO &io, G &g) {
    io(g.disabled, g.shotSprite, g.reload, g.angle, g.speed, g.shotFade, g.shotDrag,
       g.shotSize, g.bounceShots, g.timer);
}

bool writeGun(mino::RunStateWriter &io, const gun *g) {
    if (!g) {
        io(uint8_t(0));
        return true;
    }
    const auto *tank = dynamic_cast<const tankGun *>(g);
    const uint8_t type = tank ? 1 : dynamic_cast<const spaceCraftGun *>(g) ? 2 : 3;
    if (type == 3 && typeid(*g) != typeid(gun))
        return false;
    io(type);
    gunFields(io, *g);
    if (tank)
        io(tank->burst);
    return true;
}

bool readGun(mino::RunStateReader &io, craft &owner) {
    uint8_t type = 0;
    io(type);
    if (!type)
        return io.valid();
    std::unique_ptr<gun> g;
    switch (type) {
    case 1: g = std::make_unique<tankGun>(); break;
    case 2: g = std::make_unique<spaceCraftGun>(); break;
    case 3: g = std::make_unique<gun>(); break;
    default: return false;
    }
    gunFields(io, *g);
    if (auto *tank = dynamic_cast<tankGun *>(g.get()))
        io(tank->burst);
    if (!io.valid())
        return false;
    g->owner = &owner;
    owner.gun = g.release();
    return true;
}

// Tuple order is the on-disk actor kind numbering in version 1.
using Types = std::tuple<entity, spaceCraft, jet, tank, jetTrail, tankTrail, _particle, explosion,
                         scoreExplosion, bull, enemyBull, spaceCraftBull, tankBull, saucerShot,
                         saucer, mine, collectible, tankMinotaur, thePlanet, theSun, gravParticle,
                         solarFlare, starFieldStar, minotaurLoveHeart>;

template <size_t I = 0> bool writeActor(mino::RunStateWriter &io, const entity &e) {
    if constexpr (I == std::tuple_size_v<Types>) {
        return false;
    } else {
        using Actor = std::tuple_element_t<I, Types>;
        if (typeid(e) != typeid(Actor))
            return writeActor<I + 1>(io, e);
        const auto &a = static_cast<const Actor &>(e);
        io(uint32_t(I + 1), a.game != nullptr);
        entityFields(io, a);
        if constexpr (std::is_base_of_v<craft, Actor>)
            return writeGun(io, a.gun);
        return true;
    }
}

template <size_t I = 0>
std::unique_ptr<entity> readActor(mino::RunStateReader &io, uint32_t type, spaceWars &live) {
    if constexpr (I == std::tuple_size_v<Types>) {
        return {};
    } else {
        if (type != I + 1)
            return readActor<I + 1>(io, type, live);
        using Actor = std::tuple_element_t<I, Types>;
        auto e = std::make_unique<Actor>();
        bool hasGame = false;
        io(hasGame);
        e->game = hasGame ? &live : nullptr;
        entityFields(io, *e);
        if constexpr (std::is_base_of_v<craft, Actor>) {
            if (!readGun(io, *e) || unsigned(e->joy) >= 4)
                return {};
        }
        return e;
    }
}

template <class G> auto lists(G &g) {
    return std::tie(g.players, g.planets, g.list154, g.bullets, g.particles, g.minotaurs,
                    g.saucers, g.enemyShots);
}

bool writeLists(mino::RunStateWriter &io, const spaceWars &g) {
    std::unordered_map<const entity *, uint32_t> ids;
    std::unordered_map<const gun *, uint32_t> guns;
    std::vector<const entity *> order{nullptr};
    bool valid = true;
    auto write = [&](const entity *head) {
        uint32_t count = 0;
        for (auto *e = head; e && valid; e = e->next) {
            const auto id = uint32_t(order.size());
            valid = id <= maxActors && ids.emplace(e, id).second;
            order.push_back(e);
            ++count;
            if (const auto *c = dynamic_cast<const craft *>(e); c && c->gun)
                guns.emplace(c->gun, id);
        }
        io(count);
        for (auto *e = head; e && valid; e = e->next)
            valid = writeActor(io, *e);
    };
    std::apply([&](auto ...heads) { (write(heads), ...); }, lists(g));
    if (!valid)
        return false;
    auto link = [&](const entity *target) {
        const auto found = ids.find(target);
        valid = valid && (!target || found != ids.end());
        io(found == ids.end() ? 0u : found->second);
    };
    link(g.sun);
    for (size_t i = 1; i < order.size(); ++i) {
        link(order[i]->owner);
        // Tank shots can award points through their gun. The other shot classes
        // never consult the historical gun pointer.
        if (auto *shot = dynamic_cast<const tankBull *>(order[i])) {
            const auto found = guns.find(shot->gun);
            valid = valid && found != guns.end();
            io(found == guns.end() ? 0u : found->second);
        }
    }
    return valid;
}

bool readLists(mino::RunStateReader &io, spaceWars &g, spaceWars &live) {
    std::vector<entity *> order{nullptr};
    auto read = [&](entity *&head) {
        uint32_t count = 0;
        io(count);
        if (count > maxActors + 1 - order.size())
            io.reject();
        entity *previous = nullptr;
        entity **link = &head;
        for (uint32_t i = 0; i < count && io.valid(); ++i) {
            uint32_t type = 0;
            io(type);
            auto e = readActor(io, type, live);
            if (!e) {
                io.reject();
                return;
            }
            e->prev = previous;
            *link = e.release();
            previous = *link;
            link = &previous->next;
            order.push_back(previous);
        }
    };
    std::apply([&](auto &...heads) { (read(heads), ...); }, lists(g));
    auto link = [&]() -> entity * {
        uint32_t id = 0;
        io(id);
        if (id >= order.size()) {
            io.reject();
            return nullptr;
        }
        return order[id];
    };
    g.sun = link();
    if (g.sun && !dynamic_cast<theSun *>(g.sun))
        io.reject();
    for (size_t i = 1; i < order.size() && io.valid(); ++i) {
        auto &e = *order[i];
        e.owner = link();
        if ((dynamic_cast<jetTrail *>(&e) && !dynamic_cast<jet *>(e.owner)) ||
            (dynamic_cast<tankTrail *>(&e) && !dynamic_cast<tank *>(e.owner)))
            io.reject();
        if (auto *shot = dynamic_cast<tankBull *>(&e)) {
            auto *from = dynamic_cast<tank *>(link());
            if (!from || !from->gun)
                io.reject();
            else
                shot->gun = from->gun;
        }
    }
    return io.valid() && g.players;
}

template <class IO, class G> void worldFields(IO &io, G &g) {
    array(io, g.fbColour);
    for (auto &group : g.startBonus)
        array(io, group);
    array(io, g.shields);
    array(io, g.scores);
    array(io, g.lives);
    io(g.fbRot, g.fbScaleX, g.fbScaleY, g.fbX, g.fbY, g.flash, g.paused, g.pauseArmed,
       g.onlineOK, g.shellCommand, g.postScore, g.postBoard, g.pulse, g.inputFlipped,
       g.resetRequest, g.joyZones, g.bgColour, g.titleMode, g.frameCount, g.running, g.demo,
       g.pauseTapTimer, g.inited, g.isPad, g.planetsOn, g.minotaursOn, g.sunOn, g.bouncyShots,
       g.shields3, g.levelEnding, g.levelDone, g.showHud, g.waitRelease, g.survival, g.dingSent,
       g.level, g.volume, g.goalsDone, g.maxSaucers, g.saucerCount, g.startLevel, g.saucerTimer,
       g.maze, g.msgTimer, g.state, g.maxPlayers, g.lastMode, g.lastPlayers, g.lastStartLevel,
       g.minesHit, g.timeLeft, g.planetsSpawned, g.warp, g.blackHole, g.startBonusDue,
       g.massScale, g.massGrowth, g.mode, g.subMode, g.nPlayers, g.rescued, g.rescuedThisLevel,
       g.levelsNoRescue, g.levelsCleared, g.infoPage, g.pausedState, g.hiBoard, g.hiNew,
       g.hiReturn, g.hiTimer, g.entryScore, g.entryLevel, g.entryBoard);
    io.text(g.entryName);
}

template <class IO, class G> void gridFields(IO &io, G &g) {
    io(g.labelMode, g.visible, g.shrink, g.curLabel, g.blockChar, g.scrollX, g.scrollY,
       g.colOffset, g.rowOffset, g.fontY, g.glyphLiteral, g.glyphW, g.glyphH, g.firstChar);
    array(io, g.scrollCount);
    tint(io, g.printColour);
}

template <class IO, class G> void gridCells(IO &io, G &g) {
    for (int y = 0; y <= g.rowsN; ++y)
        for (int x = 0; x <= g.cols; ++x) {
            auto &cell = g.rows[y][x];
            io(cell.fgOn, cell.ch, cell.attr, cell.label, cell.width, cell.height, cell.angle,
               cell.frame, cell.flags);
            tint(io, cell.col);
            tint(io, cell.bg);
        }
}

bool readGrid(mino::RunStateReader &io, cellGrid &g) {
    int cols = 0, rows = 0;
    io(cols, rows);
    if (!io.valid() || cols <= 0 || cols >= cellGrid::kMaxCells ||
        rows <= 0 || rows >= cellGrid::kMaxCells)
        return false;
    g.setSize(cols, rows);
    if (g.cols != cols || g.rowsN != rows)
        return false;
    gridFields(io, g);
    gridCells(io, g);
    return io.valid() && g.colOffset >= 0 && g.colOffset <= cols &&
           g.rowOffset >= 0 && g.rowOffset <= rows;
}

void installGrid(cellGrid &live, cellGrid &next) {
    std::swap(live.rows, next.rows);
    std::swap(live.cols, next.cols);
    std::swap(live.rowsN, next.rowsN);
    live.labelMode = next.labelMode;
    live.visible = next.visible;
    live.shrink = next.shrink;
    live.curLabel = next.curLabel;
    live.blockChar = next.blockChar;
    live.scrollX = next.scrollX;
    live.scrollY = next.scrollY;
    live.colOffset = next.colOffset;
    live.rowOffset = next.rowOffset;
    live.fontY = next.fontY;
    live.glyphLiteral = next.glyphLiteral;
    live.glyphW = next.glyphW;
    live.glyphH = next.glyphH;
    live.firstChar = next.firstChar;
    std::copy(std::begin(next.scrollCount), std::end(next.scrollCount),
              std::begin(live.scrollCount));
    live.printColour = next.printColour;
}
} // namespace

bool writeSuspendedScene(mino::RunStateWriter &io, const spaceWars &g) {
    io(neonRandomState(), gameplayColourPhases(), g.grid->cols, g.grid->rowsN);
    gridFields(io, *g.grid);
    gridCells(io, *g.grid);
    worldFields(io, g);
    return writeLists(io, g);
}

bool restoreSuspendedScene(mino::RunStateReader &io, spaceWars &live) {
    spaceWars next(spaceWars::Restore{});
    cellGrid grid;
    uint32_t seed = 0;
    std::array<float, 4> phases{};
    io(seed, phases);
    if (!live.grid || !readGrid(io, grid))
        return false;
    worldFields(io, next);
    if (!io.valid() || next.state != 4 || next.demo || next.paused || !next.running ||
        next.resetRequest || next.shellCommand != 0 || unsigned(next.mode) >= 4 ||
        unsigned(next.subMode) >= 3 || next.nPlayers < 1 || next.nPlayers > 4)
        return false;
    // Explosion constructors draw a seed. Decoding cannot perturb the live stream.
    struct RandomGuard {
        uint32_t seed;
        ~RandomGuard() { neonSrand(seed); }
    } random{neonRandomState()};
    if (!readLists(io, next, live) || !io.complete())
        return false;
    next.grid = live.grid;
    next.hs = std::move(live.hs);
    live.reset(0);
    live = std::move(next);
    std::apply([](auto &...heads) { ((heads = nullptr), ...); }, lists(next));
    installGrid(*live.grid, grid);
    random.seed = seed;
    restoreGameplayColourPhases(phases);
    for (auto *e = live.saucers; e; e = e->next)
        if (auto *ship = dynamic_cast<saucer *>(e); ship && !ship->dead)
            live.saucerSound(ship->big);
    return true;
}

} // namespace NEON_GAME::Neon_Internals
