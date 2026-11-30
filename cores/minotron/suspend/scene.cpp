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

template <class IO, class V> void vector3(IO &io, V &v) { io(v.x, v.y, v.z); }

template <class IO, class E> void entityFields(IO &io, E &e) {
    using Actor = std::remove_cv_t<E>;
    io(e.dead, e.active, e.wrapped, e.noWrap, e.touching, e.hit, e.fc, e.age, e.type,
       e.zOffset, e.spriteIndex, e.drawDelay, e.group, e.flags, e.rot, e.elasticity,
       e.speedLimitX, e.speedLimitY, e.wrapWidth, e.wrapHeight, e.scaleX, e.scaleY,
       e.baseScaleX, e.baseScaleY, e.baseSprite, e.health, e.hp, e.flashFrames, e.seekSpeed,
       e.seekTurnRate, e.seekHeading, e.seekAccelX, e.seekAccelY, e.mass, e.size,
       e.targetDistance);
    tint(io, e.col);
    vector(io, e.pos);
    vector(io, e.vel);
    vector(io, e.drag);
    if constexpr (std::is_base_of_v<_particle, Actor>) {
        io(e.life, e.fade, e.fromDynamic, e.toDynamic, e.sizeStart, e.sizeEnd);
        tint(io, e.from);
        tint(io, e.to);
    }
    if constexpr (std::is_base_of_v<playerMinotaur, Actor>) {
        io(e.moveTouch, e.aimCursor, e.moveCursor, e.fireTimer, e.fireReload, e.trailDist,
           e.trailIndex, e.rescued, e.invincible, e.invT, e.invDT);
        vector(io, e.aimTouchPos);
        vector(io, e.moveTouchPos);
        vector(io, e.lastMove);
        vector(io, e.lastAim);
        vector(io, e.aimDir);
        for (auto &point : e.trail)
            vector(io, point);
    }
    if constexpr (std::is_same_v<aiDroid, Actor>)
        io(e.aimAngle, e.bob, e.droidType, e.changed);
    if constexpr (std::is_same_v<basicBull, Actor>)
        io(e.life);
    if constexpr (std::is_same_v<beast, Actor>)
        io(e.f164, e.gfx, e.timer, e.followingSlot, e.rescuerType, e.rescued);
    if constexpr (std::is_same_v<powerup, Actor>)
        io(e.phase, e.life, e.kind);
    if constexpr (std::is_same_v<littleBonus, Actor>)
        io(e.framesRemaining, e.growthPerFrame, e.paletteIndex);
    if constexpr (std::is_same_v<staticObstacle, Actor>)
        io(e.f168, e.f16c, e.f170);
    if constexpr (std::is_same_v<shrapnel, Actor>)
        io(e.f168);
    if constexpr (std::is_same_v<turd, Actor>)
        io(e.harmlessFrames, e.spin);
    if constexpr (std::is_base_of_v<gruntle, Actor>) {
        io(e.gfx, e.animType, e.timer, e.timerReload, e.animCount, e.baseScX, e.baseScY, e.speed,
           e.blob);
    }
    if constexpr (std::is_same_v<spiny, Actor>)
        io(e.f1a0);
    if constexpr (std::is_base_of_v<mandy, Actor>)
        io(e.accelX, e.accelY, e.facingLocked);
    if constexpr (std::is_same_v<shootingMandy, Actor>)
        io(e.shotTimer, e.shotReload, e.rockTimer, e.rockReload, e.shotSpeed);
    if constexpr (std::is_same_v<sixteenTons, Actor>)
        io(e.falling, e.trackSpeed, e.riseSpeed, e.fallAccel);
    if constexpr (std::is_same_v<brolly, Actor>)
        io(e.closed, e.rainTimer, e.rainReload);
    if constexpr (std::is_base_of_v<hlaser, Actor>)
        io(e.accelX, e.accelY);
    if constexpr (std::is_same_v<pointyArrow, Actor>)
        io(e.mode, e.timer);
    if constexpr (std::is_base_of_v<killerRobot, Actor>)
        io(e.brainChance);
    if constexpr (std::is_same_v<lavvy, Actor>)
        io(e.rollTimer, e.rollReload);
    if constexpr (std::is_same_v<yinYang, Actor>)
        io(e.mineTimer, e.mineReload);
    if constexpr (std::is_same_v<yyMine, Actor>)
        io(e.life);
    if constexpr (std::is_same_v<teapot, Actor>)
        io(e.stun);
    if constexpr (std::is_base_of_v<skier, Actor>)
        io(e.gfx, e.stun, e.moveType, e.baseSize, e.stunDrag);
    if constexpr (std::is_same_v<licker, Actor>)
        io(e.trail);
    if constexpr (std::is_same_v<firingBiscuit, Actor>)
        io(e.shotTimer, e.shotReload);
    if constexpr (std::is_same_v<recogniser, Actor>)
        io(e.turnTimer, e.turnReload, e.entered, e.dropTimer, e.dropReload);
    if constexpr (std::is_same_v<hydrant, Actor>)
        io(e.turnTimer, e.turnReload, e.mode, e.shotTimer, e.shotReload, e.speed);
    if constexpr (std::is_same_v<sheepipede, Actor>) {
        io(e.trailIndex, e.segments, e.hitDelay, e.wobble, e.segHp, e.dropTimer, e.dropReload);
        for (auto &point : e.trail)
            vector(io, point);
    }
    if constexpr (std::is_same_v<astroSmashCannon, Actor>) {
        io(e.lockX, e.lockY, e.shotTimer, e.shotReload, e.rockTimer, e.rockReload, e.f198, e.f1a0,
           e.shotSprite, e.f1ac);
        vector(io, e.shotVel);
    }
    if constexpr (std::is_same_v<astroSmashRock, Actor>) {
        io(e.generations, e.pieces, e.life);
        vector(io, e.target);
    }
    if constexpr (std::is_same_v<fhg, Actor>) {
        io(e.heading, e.turn, e.speed, e.turnTimer, e.dropTimer, e.dropReload, e.turnReload, e.drops,
           e.trailIndex, e.trailDist, e.dying);
        for (auto &point : e.trail) {
            vector(io, point.pos);
            io(point.alpha);
        }
        array(io, e.trailRot);
    }
    if constexpr (std::is_same_v<falseTeeth, Actor>) {
        io(e.shotTimer, e.shotReload, e.trailIndex, e.trailDist, e.dying, e.r1, e.a1, e.a2, e.da1,
           e.a3, e.a4, e.da2, e.da3, e.da4, e.r2);
        for (auto &point : e.trail) {
            vector(io, point.pos);
            io(point.alpha);
        }
    }
    if constexpr (std::is_same_v<kevinToms, Actor>) {
        io(e.trailIndex, e.trailDist, e.dying, e.r1, e.a1, e.a2, e.da1, e.a3, e.a4, e.da2, e.da3,
           e.da4, e.a5, e.da5, e.shotTimer, e.shotReload, e.burst, e.r2, e.phase, e.stun);
        for (auto &point : e.trail) {
            vector(io, point.pos);
            io(point.alpha);
        }
    }
    if constexpr (std::is_same_v<brainBull, Actor>) {
        io(e.turnTimer, e.turnReload, e.axis, e.trailIndex, e.trailDist, e.dying);
        for (auto &point : e.trail) {
            vector(io, point.pos);
            io(point.alpha);
        }
    }
    if constexpr (std::is_same_v<shootableEnemyBullet, Actor>) {
        io(e.edgeBehavior, e.framesRemaining, e.invulnerableFrames, e.killingShotSurvives,
           e.spriteAngleOffset, e.flightMode, e.spinPerFrame);
    }
    if constexpr (std::is_same_v<genericEnemyBull, Actor>)
        io(e.hittingShotSurvives);
    if constexpr (std::is_same_v<explosion, Actor>)
        io(e.count, e.radius, e.seed);
    if constexpr (std::is_same_v<shatterBit, Actor>) {
        io(e.rate, e.texX, e.texY, e.pieceW, e.pieceH, e.f19c);
        vector(io, e.target);
    }
}

// Tuple order fixes the serialized kind numbering for this snapshot version.
using Types = std::tuple<entity, playerMinotaur, aiDroid, basicBull, droidBull, expandaBull, beast,
                         powerup, littleBonus, staticObstacle, raindrop, shrapnel, turd, bogroll,
                         gruntle, spiny, mandy, shootingMandy, sixteenTons, brolly, hlaser, vlaser,
                         bigBlobby, smallBlobby, spinner, pointyArrow, killerRobot, runningMan,
                         killerRam, zombeast, lavvy, yinYang, yyMine, teapot, skier, licker, biscuit,
                         firingBiscuit, beachball, recogniser, hydrant, sheepipede, astroSmashCannon,
                         astroSmashRock, fhg, falseTeeth, kevinToms, brainBull, shootableEnemyBullet,
                         genericEnemyBull, skateboard, _particle, explosion, droplet, shatterBit>;

template <size_t I = 0> bool writeActor(mino::RunStateWriter &io, const entity &e) {
    if constexpr (I == std::tuple_size_v<Types>) {
        return false;
    } else {
        using Actor = std::tuple_element_t<I, Types>;
        if (typeid(e) != typeid(Actor))
            return writeActor<I + 1>(io, e);
        io(uint32_t(I + 1), e.game != nullptr);
        entityFields(io, static_cast<const Actor &>(e));
        return true;
    }
}

template <size_t I = 0>
std::unique_ptr<entity> readActor(mino::RunStateReader &io, uint32_t type, theGame &live) {
    if constexpr (I == std::tuple_size_v<Types>) {
        return {};
    } else {
        if (type != I + 1)
            return readActor<I + 1>(io, type, live);
        using Actor = std::tuple_element_t<I, Types>;
        std::unique_ptr<Actor> e;
        if constexpr (std::is_same_v<Actor, aiDroid>)
            e = std::make_unique<Actor>(theGame::Restore{});
        else
            e = std::make_unique<Actor>();
        bool hasGame = false;
        io(hasGame);
        e->game = hasGame ? &live : nullptr;
        entityFields(io, *e);
        return e;
    }
}

template <class G> auto lists(G &g) {
    return std::tie(g.players, g.projectiles, g.obstacles, g.particles, g.beasts, g.enemies,
                    g.enemyShots);
}

bool writeLists(mino::RunStateWriter &io, const theGame &g) {
    std::unordered_map<const entity *, uint32_t> ids;
    std::vector<const entity *> order{nullptr};
    bool valid = true;
    auto write = [&](const entity *head) {
        uint32_t count = 0;
        for (auto *e = head; e && valid; e = e->next) {
            const auto id = uint32_t(order.size());
            valid = id <= maxActors && ids.emplace(e, id).second;
            order.push_back(e);
            ++count;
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
        io(found == ids.end() ? 0u : found->second);
    };
    for (size_t i = 1; i < order.size(); ++i) {
        if (auto *player = dynamic_cast<const playerMinotaur *>(order[i]))
            link(player->demoTarget);
        if (auto *robot = dynamic_cast<const killerRobot *>(order[i]))
            link(robot->prey);
    }
    return true;
}

bool readLists(mino::RunStateReader &io, theGame &g, theGame &live) {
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
        if (id >= order.size() || (id && !dynamic_cast<beast *>(order[id]))) {
            io.reject();
            return nullptr;
        }
        return order[id];
    };
    for (size_t i = 1; i < order.size() && io.valid(); ++i) {
        if (auto *player = dynamic_cast<playerMinotaur *>(order[i]))
            player->demoTarget = link();
        if (auto *robot = dynamic_cast<killerRobot *>(order[i]))
            robot->prey = link();
    }
    return io.valid() && dynamic_cast<playerMinotaur *>(g.players);
}

template <class IO, class G> void gameFields(IO &io, G &g) {
    io(g.bgLayer, g.fbRot, g.fbScaleX, g.fbScaleY, g.fbX, g.fbY, g.flash, g.paused, g.pauseArmed,
       g.onlineOK, g.shellCommand, g.gameMode, g.postScoreValue, g.postScoreCategory, g.msgTimer,
       g.inputFlipped, g.resumeResetRequested, g.savedVolumeLoaded, g.bgColour,
       g.frontEndTouchMode, g.frameCount, g.running, g.demo, g.f2d4, g.gridConfigured, g.isPad,
       g.spawnQueueDrained, g.levelEnding, g.waitRelease, g.practice, g.endurance,
       g.bootNotificationSent, g.forcePowerup, g.resumeBest, g.newLevelBest, g.levelFlags,
       g.demoLevel, g.level, g.volume, g.goalsDone, g.selLevel, g.message, g.state, g.maxPlayers,
       g.lastMode, g.lastPlayers, g.lastStartLevel, g.deathPauseFrames, g.furthest, g.banner,
       g.spawnCount, g.nBeasts, g.nObstacles, g.nPlayers, g.shotSpeed, g.shotDelay,
       g.fiveWayShots, g.gruntDelay, g.gruntSpeed, g.gruntSpeedMul, g.stepSpeedAdd,
       g.liveEnemyCount, g.hotShotFrames, g.hotShotsPermanent, g.powerupTimer,
       g.forcedPowerupKind, g.beastLoveFrames, g.beastAttractionFrames, g.spreadShots,
       g.reflectiveShots, g.spreadPowerupDue, g.rescueChain, g.levelBonusStep, g.levelBonusPoints,
       g.shakeFrames, g.extraLove, g.maxGruntSpeed, g.driftAngle, g.driftSpeed, g.driftPhaseX,
       g.driftPhaseY, g.driftPhaseStepX, g.driftPhaseStepY, g.beamCycleFrames, g.beamCycleLength,
       g.beamFireFrames, g.restarts, g.bombsCollected, g.pickupBonusIndex, g.pickupsThisLevel,
       g.pickupHistoryCount, g.deathsThisRun, g.rescuedAllBeforeKills, g.bonusPickupChain,
       g.movementTouchStarted, g.confirmResumeReset, g.achievement, g.infoPage, g.pausedState,
       g.hiBoard, g.hiNew, g.hiReturn, g.hiTimer, g.entryScore, g.entryLevel, g.entryBoard);
    array(io, g.fbColour);
    array(io, g.spawnQueue);
    array(io, g.score);
    array(io, g.lives);
    array(io, g.fb90);
    array(io, g.pickupHistory);
    array(io, g.f1198);
    vector(io, g.worldDrift);
    vector(io, g.gravity);
    vector(io, g.movementTouchOrigin);
    for (auto &c : g.gcol)
        tint(io, c);
    io.text(g.entryName);
}

template <class IO, class G> void gridFields(IO &io, G &g) {
    io(g.labelCount, g.labelMode, g.visible, g.f297e, g.cursorOn, g.cursorPhase, g.hashMode,
       g.maxChar, g.typeDecay, g.typeScale, g.scriptPos, g.machine, g.machineMax, g.typeDelay,
       g.typeDelayReload, g.typeWait, g.typeWait2, g.winLeft, g.winRight, g.winTop, g.winBottom,
       g.blink, g.blinkReload, g.curX, g.curY, g.f29d0, g.f29d4, g.fgIndex, g.bgIndex,
       g.fillIndex, g.borderIndex, g.cursorChar, g.loopDepth, g.curLabel, g.blockChar, g.scrollX,
       g.scrollY, g.colOffset, g.rowOffset, g.fontY, g.bgLiteral, g.glyphLiteral, g.glyphW,
       g.glyphH, g.firstChar, g.hashToggle, g.waitRelease, g.f2f71, g.f2f72, g.f30f8, g.f30fc,
       g.frameCount, g.noProp);
    array(io, g.labelChar);
    array(io, g.scrollCount);
    array(io, g.loopPos);
    array(io, g.loopCount);
    for (auto &value : g.palette)
        tint(io, value);
    for (auto &value : g.palette2)
        tint(io, value);
    for (auto &value : g.labelPos)
        vector(io, value);
    for (auto &value : g.passScale)
        vector(io, value);
    tint(io, g.printColour);
    vector(io, g.origin);
    for (auto &wave : g.ripples)
        io(wave.x, wave.y, wave.strength);
}

template <class IO, class C> void cellFields(IO &io, C &c) {
    io(c.attr, c.fadeFlags, c.f4, c.fc, c.fgAngle, c.bgAngle, c.baseZ, c.fgOn, c.fgState,
       c.bgState, c.scale, c.decay, c.ch, c.bgOn, c.fgT, c.fgSpeed, c.bgT, c.bgSpeed, c.label,
       c.fgIcon, c.bgIcon, c.pass, c.special, c.zOffset, c.z, c.angle, c.width, c.height,
       c.regionX, c.regionY, c.regionW, c.regionH, c.frame, c.flags, c.tilesX, c.tilesY, c.gapX,
       c.gapY, c.shatter, c.literalOverride);
    vector(io, c.pos);
    vector3(io, c.rot);
    vector3(io, c.rotVel);
    vector3(io, c.offset);
    vector3(io, c.vel);
    tint(io, c.col);
    tint(io, c.bg);
    tint(io, c.fgFrom);
    tint(io, c.bgFrom);
    tint(io, c.fadeTo);
    tint(io, c.bgTo);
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
    for (int y = 0; y <= rows && io.valid(); ++y)
        for (int x = 0; x <= cols; ++x)
            cellFields(io, g.rows[y][x]);
    if (!io.valid() || g.colOffset < 0 || g.colOffset > cols || g.rowOffset < 0 ||
        g.rowOffset > rows || unsigned(g.labelCount) > std::size(g.labelChar))
        return false;
    for (int i = 0; i < g.labelCount; ++i)
        if (unsigned(g.labelChar[i]) >= 24) // kTheSprites and size tables
            return false;
    return true;
}

void installGrid(cellGrid &live, cellGrid &next) {
    std::swap(live.rows, next.rows);
    std::swap(live.cols, next.cols);
    std::swap(live.rowsN, next.rowsN);
    for (int y = 0; y <= live.rowsN; ++y)
        for (int x = 0; x <= live.cols; ++x)
            live.rows[y][x].owner = &live;
    live.labelCount = next.labelCount;
    live.labelMode = next.labelMode;
    live.visible = next.visible;
    live.f297e = next.f297e;
    live.cursorOn = next.cursorOn;
    live.cursorPhase = next.cursorPhase;
    live.hashMode = next.hashMode;
    live.maxChar = next.maxChar;
    live.typeDecay = next.typeDecay;
    live.typeScale = next.typeScale;
    live.scriptPos = next.scriptPos;
    live.machine = next.machine;
    live.machineMax = next.machineMax;
    live.typeDelay = next.typeDelay;
    live.typeDelayReload = next.typeDelayReload;
    live.typeWait = next.typeWait;
    live.typeWait2 = next.typeWait2;
    live.winLeft = next.winLeft;
    live.winRight = next.winRight;
    live.winTop = next.winTop;
    live.winBottom = next.winBottom;
    live.blink = next.blink;
    live.blinkReload = next.blinkReload;
    live.curX = next.curX;
    live.curY = next.curY;
    live.f29d0 = next.f29d0;
    live.f29d4 = next.f29d4;
    live.fgIndex = next.fgIndex;
    live.bgIndex = next.bgIndex;
    live.fillIndex = next.fillIndex;
    live.borderIndex = next.borderIndex;
    live.cursorChar = next.cursorChar;
    live.loopDepth = next.loopDepth;
    live.curLabel = next.curLabel;
    live.blockChar = next.blockChar;
    live.scrollX = next.scrollX;
    live.scrollY = next.scrollY;
    live.colOffset = next.colOffset;
    live.rowOffset = next.rowOffset;
    live.fontY = next.fontY;
    live.bgLiteral = next.bgLiteral;
    live.glyphLiteral = next.glyphLiteral;
    live.glyphW = next.glyphW;
    live.glyphH = next.glyphH;
    live.firstChar = next.firstChar;
    live.hashToggle = next.hashToggle;
    live.waitRelease = next.waitRelease;
    live.f2f71 = next.f2f71;
    live.f2f72 = next.f2f72;
    live.f30f8 = next.f30f8;
    live.f30fc = next.f30fc;
    live.frameCount = next.frameCount;
    live.noProp = next.noProp;
    std::copy(std::begin(next.labelChar), std::end(next.labelChar), std::begin(live.labelChar));
    std::copy(std::begin(next.scrollCount), std::end(next.scrollCount), std::begin(live.scrollCount));
    std::copy(std::begin(next.loopPos), std::end(next.loopPos), std::begin(live.loopPos));
    std::copy(std::begin(next.loopCount), std::end(next.loopCount), std::begin(live.loopCount));
    std::copy(std::begin(next.palette), std::end(next.palette), std::begin(live.palette));
    std::copy(std::begin(next.palette2), std::end(next.palette2), std::begin(live.palette2));
    std::copy(std::begin(next.labelPos), std::end(next.labelPos), std::begin(live.labelPos));
    std::copy(std::begin(next.passScale), std::end(next.passScale), std::begin(live.passScale));
    std::copy(std::begin(next.ripples), std::end(next.ripples), std::begin(live.ripples));
    live.printColour = next.printColour;
    live.origin = next.origin;
}
} // namespace

bool writeSuspendedScene(mino::RunStateWriter &io, const theGame &g) {
    const auto globals = gameplayRunState();
    io(neonRandomState(), useRobot, autoAim, reducedPowerups, hard, globals.idleTimer,
       globals.lastBeast, globals.buttonDebounce, globals.fade);
    gameFields(io, g);
    io(g.grid->cols, g.grid->rowsN);
    gridFields(io, *g.grid);
    for (int y = 0; y <= g.grid->rowsN; ++y)
        for (int x = 0; x <= g.grid->cols; ++x)
            cellFields(io, g.grid->rows[y][x]);
    return writeLists(io, g);
}

bool restoreSuspendedScene(mino::RunStateReader &io, theGame &live) {
    theGame next(theGame::Restore{});
    cellGrid grid;
    uint32_t seed = 0;
    bool robot = false, aim = false, reduced = false, hardMode = false;
    RunPhaseState globals{};
    io(seed, robot, aim, reduced, hardMode, globals.idleTimer, globals.lastBeast,
       globals.buttonDebounce, globals.fade);
    gameFields(io, next);
    if (!io.valid() || !live.grid || next.state != 4 || !next.running || next.demo ||
        next.paused || next.resumeResetRequested || next.shellCommand != 0 ||
        next.deathPauseFrames < 0 || unsigned(next.gameMode) >= 4 ||
        unsigned(next.level) >= 100 || unsigned(next.spawnCount) > std::size(next.spawnQueue) ||
        next.nPlayers < 1 || next.nPlayers > 2 || !readGrid(io, grid))
        return false;
    // Restore the live RNG even on a rejected read. Particle constructors can draw from it.
    struct RandomGuard {
        uint32_t seed;
        ~RandomGuard() { neonSrand(seed); }
    } random{neonRandomState()};
    if (!readLists(io, next, live) || !io.complete())
        return false;
    next.grid = live.grid;
    next.saveData = live.saveData;
    next.hs = std::move(live.hs);
    live.reset(0);
    live = std::move(next);
    std::apply([](auto &...heads) { ((heads = nullptr), ...); }, lists(next));
    installGrid(*live.grid, grid);
    random.seed = seed;
    useRobot = robot;
    autoAim = aim;
    reducedPowerups = reduced;
    hard = hardMode;
    restoreGameplayRunState(globals);
    return true;
}

} // namespace NEON_GAME::Neon_Internals
