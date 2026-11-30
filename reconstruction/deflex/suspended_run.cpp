#include "frontend.h"
#include "run_state_io.h"

namespace deflex {
namespace {

template <class Archive, class Point> void xy(Archive &io, Point &p) {
    io(p.x, p.y);
}

template <class Archive, class Point> void xyz(Archive &io, Point &p) {
    io(p.x, p.y, p.z);
}

template <class Archive, class Colour> void colour(Archive &io, Colour &c) {
    io(c.r, c.g, c.b, c.a);
    for (size_t i = 0; i < 3; ++i)
        io(c.phase[i], c.speed[i], c.amp[i], c.base[i]);
}

template <class Archive, class EntityState> void entity(Archive &io, EntityState &e) {
    io(e.dead, e.enabled, e.noWrap, e.wrapped, e.age, e.kind, e.frame, e.skipDrawFrames,
       e.damageFlash, e.flags, e.size, e.mass, e.nearestDistance, e.angle, e.depth);
    xy(io, e.pos);
    xy(io, e.vel);
    xy(io, e.drag);
    xy(io, e.extent);
    xy(io, e.scale);
    colour(io, e.colour);
}

enum class ActorKind { Target, Bomb, Hazard, Weight, PongBall, PongBat };

template <class Archive, class T> void actor(Archive &io, T &e) {
    entity(io, e);
    using State = std::remove_const_t<T>;
    if constexpr (std::is_same_v<State, NumberedTarget>) {
        xy(io, e.anchor);
        xy(io, e.numberOffset);
        xy(io, e.numberScale);
        xy(io, e.bodyScale);
        xy(io, e.originalScale);
        xy(io, e.currentCell);
        io(e.digits, e.firstDigit, e.digitBase, e.phase, e.marker, e.movementFlags,
           e.behaviourFlags, e.value, e.valueDecay, e.award, e.collectProgress, e.numberSize,
           e.bodySize, e.spinPhase, e.spinLow, e.spinHigh, e.proximity, e.alphaProgress, e.baseAlpha);
    } else if constexpr (std::is_same_v<State, Hazard>) {
        io(e.variant, e.motionMode, e.damage, e.movementFlags, e.angleBias, e.oscillation);
    } else if constexpr (std::is_same_v<State, Weight>) {
        xy(io, e.restPosition);
        io(e.phase);
    } else if constexpr (std::is_same_v<State, Bomb>) {
        io(e.oscillation);
    } else if constexpr (std::is_same_v<State, PongBall>) {
        io(e.speed);
    }
}

template <class T>
bool writeActor(mino::RunStateWriter &io, const Entity &base, ActorKind kind) {
    if (const auto *derived = dynamic_cast<const T *>(&base)) {
        io(int(kind));
        actor(io, *derived);
        return true;
    }
    return false;
}

bool writeActors(mino::RunStateWriter &io, const std::list<std::unique_ptr<Entity>> &list) {
    io(uint32_t(list.size()));
    for (const auto &e : list)
        if (!(writeActor<NumberedTarget>(io, *e, ActorKind::Target) ||
              writeActor<Bomb>(io, *e, ActorKind::Bomb) ||
              writeActor<Hazard>(io, *e, ActorKind::Hazard) ||
              writeActor<Weight>(io, *e, ActorKind::Weight) ||
              writeActor<PongBall>(io, *e, ActorKind::PongBall) ||
              writeActor<PongBat>(io, *e, ActorKind::PongBat)))
            return false;
    return true;
}

template <class Archive, class ParticleState> void particle(Archive &io, ParticleState &p) {
    entity(io, p);
    colour(io, p.from);
    colour(io, p.to);
    io(p.life, p.fade, p.startScale, p.endScale, p.fromDynamic, p.toDynamic, p.gridDisplacement,
       p.fragment, p.freezeMovement, p.fragmentLife, p.fragmentFade);
    xy(io, p.regionOrigin);
    xy(io, p.regionSize);
    io.optional(p.tone, [](auto &ar, auto &tone) {
        ar(tone.baseX, tone.baseY, tone.count, tone.frames, tone.mode, tone.dead);
    });
    io.optional(p.button, [](auto &ar, auto &button) {
        ar(button.orientation, button.size, button.entranceAmplitude, button.phase,
           button.flashFrames, button.contactLatch, button.dead);
        xy(ar, button.position);
        xy(ar, button.spriteScale);
        colour(ar, button.colour);
    });
}

template <class Archive, class Grid> void grid(Archive &io, Grid &g) {
    io(g.colOffset, g.rowOffset, g.labelMode, g.curLabel, g.radiusBlendDisabled);
    for (auto &line : g.messageLines)
        io(line.state, line.count);
    for (auto &d : g.displacement) {
        xy(io, d.centre);
        io(d.strength);
    }
    for (int y = 0; y <= g.rows; ++y)
        for (int x = 0; x <= g.cols; ++x) {
            auto &c = g.cell(y, x);
            io(c.ch, c.fgOn, c.label, c.bgOn, c.fgState, c.bgState, c.fadeFlags, c.scale, c.decay,
               c.fgT, c.fgSpeed, c.bgT, c.bgSpeed, c.fgAngle, c.bgAngle, c.fgIcon, c.bgIcon,
               c.attr, c.durability);
            for (auto *v : {&c.col, &c.bg, &c.fgFrom, &c.bgFrom, &c.fadeTo, &c.bgTo})
                colour(io, *v);
            for (auto *v : {&c.rot, &c.rotVel, &c.offset, &c.vel})
                xyz(io, *v);
        }
}

template <class Archive, class Ball> void transferBall(Archive &io, Ball &b) {
    entity(io, b);
    for (auto &c : b.touchCells)
        xy(io, c);
    auto &f = b.flight;
    xy(io, f.position);
    xy(io, f.logical);
    xy(io, f.velocity);
    xy(io, f.previousCell);
    io(f.radius, f.turnSpeed, f.left, f.right, f.top, f.bottom, f.turnedInCell);
    auto &m = b.mesh;
    io(m.depleted, m.startupFrames, m.lossPhase, m.lossRate);
    xy(io, m.rotation);
    for (auto &p : m.points) {
        xyz(io, p.direction);
        io(p.colour, p.radius, p.shrink, p.state, p.detachedRadius, p.growth, p.life, p.fade,
           p.historyCursor);
        xy(io, p.origin);
        xy(io, p.rotation);
        xy(io, p.drift);
        for (auto &h : p.history)
            xyz(io, h);
    }
}

template <class Archive, class Sounds> void sounds(Archive &io, Sounds &pending) {
    io.sequence(pending, [](auto &ar, auto &sound) { ar(sound.sample, sound.volume); }, 4096);
}

} // namespace

template <class Archive, class State> void World::transferRun(Archive &io, State &w) {
    auto &level = w.level;
    io(level.definition.bytes_, level.mirrored, level.flippingDeflectors, level.flags,
       level.targetsRemaining, level.targetsCreated, level.hazardsCreated, level.deflectorsCreated);
    xy(io, level.ballCell);
    grid(io, level.grid);
    auto &c = w.context;
    io(c.voicePlayed, c.pendingParticleLoss, c.reactionFrames, c.frameCount, c.levelFinished,
       c.levelSucceeded, c.targetHit, c.ravished, c.score, c.bestScore, c.lastScore,
       c.framesSinceTarget, c.levelFrames, c.volume, c.bonusChain, c.pointScale, c.ballFraction,
       c.multiplier, c.volumeScale, c.targetFlash, c.numberFlash, c.attractionGain, c.secondaryGain);
    for (auto &p : c.palette)
        colour(io, p);
    io.optional(c.pongMotion, [](auto &ar, auto &pong) {
        xy(ar, pong.position);
        xy(ar, pong.velocity);
    });
    auto &in = w.input;
    io(in.nativeHeld, in.levelFinished, in.particleCost);
    io.optional(in.pending, [](auto &ar, auto &pending) { ar(pending); });
    for (auto &touch : in.touches) {
        io(touch.down);
        xy(io, touch.position);
    }
    for (auto &p : in.palette)
        colour(io, p);
    io(w.flightContext.secondaryTouch);
    io.optional(w.flightContext.cuedNote, [](auto &ar, auto &note) { xy(ar, note); });
    io(w.messageIndex_, w.messageDelay_, w.musicPair_, w.musicScale_, w.musicOffset_, w.notePlayed_,
       w.noteGate, w.showHUD, w.sessionAchievements, w.particleColour);
    colour(io, w.cyclingColour_);
    deflex::sounds(io, w.sounds);
    transferBall(io, *w.ball_);
    const auto transferParticle = [](auto &ar, auto &p) { particle(ar, p); };
    io.sequence(w.particles.world_, transferParticle, 65536);
    io.sequence(w.particles.overlay_, transferParticle, 65536);

    auto &v = w.gridView;
    io(v.starClock_, v.fontY, v.glyphW, v.glyphH, v.stars, v.cursorX, v.cursorY, v.cursorColour,
       v.cursorClock, v.cursorVisible);
    io.sequence(v.stars_, [](auto &ar, auto &star) {
        entity(ar, star);
        ar(star.phase, star.speed);
    }, 4096);
    for (auto &l : v.lines) {
        io.text(l.text);
        for (auto *p : {&l.pos, &l.scale, &l.to, &l.from, &l.away, &l.inScale, &l.outScale,
                        &l.currentScale})
            xy(io, *p);
        io(l.inCurve, l.outCurve, l.progress, l.inRate, l.outRate, l.spacing, l.currentSpacing,
           l.hold, l.state, l.sequence, l.align, l.phaseRate, l.charStep, l.alpha, l.phase, l.rgba);
    }
}

bool World::writeSuspendedRun(mino::RunStateWriter &io) const {
    if (mode_ != WorldMode::Standard || !ball_ || context.levelFinished)
        return false;
    const auto &g = level.grid;
    // Foreground/background sequence pointers are used by the history scripts.
    // The standard boards use cell fades and never carry a history sequence.
    for (int y = 0; y <= g.rows; ++y)
        for (int x = 0; x <= g.cols; ++x)
            if (g.cell(y, x).fgSeq || g.cell(y, x).bgSeq)
                return false;
    io(random.state(), g.cols, g.rows);
    transferRun(io, *this);
    return writeActors(io, targets_) && writeActors(io, hazards_);
}

bool World::restoreActors(mino::RunStateReader &io, std::list<std::unique_ptr<Entity>> &list,
                          Entity *&head, bool targets) {
    uint32_t count = 0;
    io(count);
    if (!io.valid() || count > 16384)
        return false;
    Entity *tail = nullptr;
    const auto add = [&](auto *raw) {
        std::unique_ptr<Entity> owned(raw);
        actor(io, *raw);
        if (!io.valid())
            return false;
        raw->prev = tail;
        if (tail)
            tail->next = raw;
        else
            head = raw;
        tail = raw;
        list.push_back(std::move(owned));
        return true;
    };
    for (uint32_t i = 0; i < count; ++i) {
        int kind = -1;
        io(kind);
        if (!io.valid() || kind < int(ActorKind::Target) || kind > int(ActorKind::PongBat) ||
            targets != (kind <= int(ActorKind::Bomb)))
            return false;
        bool added = false;
        switch (ActorKind(kind)) {
        case ActorKind::Target:
            added = add(new NumberedTarget);
            break;
        case ActorKind::Bomb:
            added = add(new Bomb);
            break;
        case ActorKind::Hazard:
            added = add(new Hazard);
            break;
        case ActorKind::Weight:
            added = add(new Weight);
            break;
        case ActorKind::PongBall:
            added = add(new PongBall);
            break;
        case ActorKind::PongBat:
            added = add(new PongBat);
            break;
        }
        if (!added)
            return false;
    }
    return true;
}

bool World::restoreSuspendedRun(mino::RunStateReader &io) {
    uint32_t seed = 0;
    int cols = 0, rows = 0;
    io(seed, cols, rows);
    const auto &record = level::kLevelRecords[context.levelIndex];
    if (!io.valid() || mode_ != WorldMode::Scenery || cols != record.columns || rows != record.rows)
        return false;
    level.grid.setSize(cols, rows);
    ball_ = std::make_unique<MainGameBall>();
    context.balls = ball_.get();
    transferRun(io, *this);
    if (!io.valid() || context.levelFinished || messageIndex_ < 0 ||
        messageIndex_ > level::kMessageSlots || musicPair_ < 0 ||
        musicPair_ > int((level::kRecordSize - 0xd18) / 4) || musicScale_ < 0)
        return false;
    if (!restoreActors(io, targets_, context.targets, true) ||
        !restoreActors(io, hazards_, hazardHead_, false) || !io.complete())
        return false;
    random.seed(seed);
    mode_ = WorldMode::Standard;
    return true;
}

bool Frontend::canSuspendRun() const {
    return page == Page::Game && world_ && !world_->context.levelFinished;
}

bool Frontend::writeSuspendedRun(mino::RunStateWriter &io) const {
    if (!canSuspendRun())
        return false;
    io(selected_, ticks_, volume_, feedbackScale_, pauseOpacity_);
    deflex::sounds(io, sounds);
    return world_->writeSuspendedRun(io);
}

bool Frontend::restoreSuspendedRun(mino::RunStateReader &io) {
    int selected = -1, ticks = 0, volume = 0;
    float feedback = 0, pauseOpacity = 0;
    std::vector<Sound> pending;
    io(selected, ticks, volume, feedback, pauseOpacity);
    deflex::sounds(io, pending);
    if (!io.valid() || selected < 0 || selected >= kPlayableLevelCount || ticks < 0 ||
        volume < 0 || volume > 15 || page != Page::Title)
        return false;
    auto candidate = std::make_unique<World>(selected, progress_, sizes_, 1, WorldMode::Scenery);
    if (!candidate->restoreSuspendedRun(io))
        return false;
    world_ = std::move(candidate);
    page = Page::Game;
    history_.reset();
    sparkles_.clear();
    cancel();
    selected_ = selected;
    ticks_ = ticks;
    volume_ = volume;
    feedbackScale_ = feedback;
    pauseOpacity_ = pauseOpacity;
    sounds = std::move(pending);
    return true;
}

} // namespace deflex
