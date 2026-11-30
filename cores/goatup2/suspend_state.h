#pragma once

#include "run_state_io.h"
#include "stage_controls.h"
#include "stage_frontend.h"
#include "stage_session.h"

namespace goatup2::suspend {

template <class IO, class V> void vector(IO &io, V &v) {
    io(v.x, v.y);
}

template <class IO, class C> void colour(IO &io, C &c) {
    io(c.r, c.g, c.b, c.a);
    for (int channel = 0; channel < 3; ++channel)
        io(c.phase[channel], c.speed[channel], c.amp[channel], c.base[channel]);
}

template <class IO, class E> void enumeration(IO &io, E &value, uint32_t maximum) {
    uint32_t code = uint32_t(value);
    io(code);
    if constexpr (std::is_same_v<IO, mino::RunStateReader>) {
        if (code > maximum)
            io.reject();
        else
            value = E(code);
    }
}

template <class IO, class S> void scalars(IO &io, S &values, uint32_t limit) {
    io.sequence(values, [](auto &archive, auto &value) { archive(value); }, limit);
}

enum class ActorKind : uint32_t {
    Kid = 1, Pickup, GrassBonus, Exit, Score, Totalizer, Device, Enemy, EnemyShot, EnemyBomb,
    Cannonball, DroppedFruit, OrdinaryParticle, GroundParticle, Bubble, ExplosionFlash,
    DeathBanner, DeathSlide, LaunchFlash
};

bool writeRuntimeEffect(mino::RunStateWriter &, const StageActor &);
std::unique_ptr<StageActor> readRuntimeEffect(mino::RunStateReader &, StageRuntime &, ActorKind);
bool writeLaunchFlash(mino::RunStateWriter &, const StageActor &);
std::unique_ptr<StageActor> readLaunchFlash(mino::RunStateReader &, StageRuntime &);
bool writeWorld(mino::RunStateWriter &, const StageRuntime &);
std::unique_ptr<StageRuntime> readWorld(mino::RunStateReader &);

struct Access {
    template <class IO, class S> static void session(IO &io, S &s) {
        // Suspend is available only during Playing.
        io(s.reportTicks_, s.ordinal_, s.elapsedRunTicks_, s.extraGoatAwarded_,
           s.startingOrdinal_, s.livesBonus_, s.oldPureScore_, s.oldLifetimeScore_,
           s.oldFastestTime_, s.lifetimeImproved_, s.pureScoreBeaten_, s.fastestTimeBeaten_);
        scalars(io, s.activeSlots_, BankStageSlots);
    }
    static bool bindBank(StageSession &s, Bank &bank, int stage);

    template <class IO, class P> static void presentation(IO &io, P &p) {
        vector(io, p.camera.requested);
        vector(io, p.camera.backgroundRequest);
        vector(io, p.camera.upper);
        vector(io, p.camera.lower);
        vector(io, p.stars.cameraPosition_);
        io(p.camera.fastFrames, p.stars.depth_);
        io.sequence(p.stars.points_, [](auto &archive, auto &point) {
            archive(point.x, point.y, point.z, point.size, point.colour, point.sprite);
        }, 100);
        io(p.terrainFrames, p.visibleColumns_, p.visibleRows_, p.rightHandedTouch, p.phase_);
        for (auto &c : p.tilePalette_)
            colour(io, c);
        for (auto &point : p.orbit_)
            vector(io, point);
    }

    static void applyFrontend(StageFrontend &, StageFrontend &);

    template <class IO, class F> static void frontend(IO &io, F &f) {
        io(f.bank, f.level, f.touchMode, f.tiltEnabled, f.ticks_, f.buckTicks_, f.resetTicks_,
           f.slide_, f.buckRadius_, f.buckAngle_, f.playAspect_, f.nextAspect_, f.previousAspect_,
           f.navigation_.sel, f.navigation_.screen, f.touchAvailable_, f.motionAvailable_,
           f.armed_);
        io.text(f.previewName);
        io.sequence(f.buttons_, [](auto &archive, auto &b) {
            archive(b.action, b.sprite, b.radius, b.baseRadius, b.alpha);
            vector(archive, b.position);
            vector(archive, b.scale);
        }, 32);
    }

    template <class IO, class C> static void controls(IO &io, C &c) {
        // Device identities, touch gestures and button edges belong to the live input session.
        enumeration(io, c.hand, uint32_t(TouchHand::MovementRight));
        io(c.fastTouchResponse, c.signal_, c.digitalX_, c.digitalSignal_, c.tilt_,
           c.previousMotionX_, c.tiltX_, c.awaitNeutral_);
    }

    template <class IO, class H> static void hud(IO &io, H &h) {
        scalars(io, h.clearRows, 64);
        io.sequence(h.text, [](auto &archive, auto &entry) {
            archive(entry.column, entry.row);
            archive.text(entry.text);
            colour(archive, entry.colour);
        }, 256);
    }
};

} // namespace goatup2::suspend
