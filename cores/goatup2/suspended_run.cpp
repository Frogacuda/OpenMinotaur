#include "suspend_state.h"
#include "campaign_actors.h"
#include <tuple>

namespace goatup2::suspend {
namespace {
constexpr uint32_t actorLimit = 32768;

template <class IO, class A> void actorFields(IO &io, A &a) {
    io(a.dead);
    vector(io, a.worldPosition);
    vector(io, a.stagePosition);
    vector(io, a.velocity);
    vector(io, a.drawScale);
    vector(io, a.savedDrawScale);
    vector(io, a.travelled);
    vector(io, a.damping);
    colour(io, a.colour);
    io(a.renderOffset, a.mediumFlags, a.changedMediumFlags, a.motionFlags, a.tileInteractionMask,
       a.mediumEntryAge, a.bubbleThreshold, a.freezeTicks, a.hopCounter, a.hopPeriod);
    vector(io, a.hopSpeed);
    io(a.gravity, a.effectiveGravity, a.buoyancy, a.submergedDamping, a.radius, a.elasticity,
       a.heading, a.sinkOffset, a.mass, a.contactHealth, a.attackPower, a.group, a.flags,
       a.drawDelay, a.category, a.age, a.flashTicks, a.stageDrawScale, a.stretch, a.serial,
       a.rewardValue, a.headbuttState, a.paletteIndex, a.followDelay, a.targetDelay, a.followedState);
    vector(io, a.savedStagePosition);
    io(a.active, a.touching, a.hit, a.directWorldDraw, a.readyForContacts, a.horizontalImpulse,
       a.verticalImpulse, a.policy.ledgeResponse, a.policy.groundedWallResponse,
       a.policy.airborneResponse, a.policy.automaticVerticalHandling, a.policy.solidCollisions,
       a.resting, a.landed, a.verticalContact, a.horizontalContact, a.oppositeContact259,
       a.oppositeContact25a, a.hazard, a.turnSignal, a.ledgeGrace, a.supportColumn, a.supportRow,
       a.forcedJumpTicks, a.sprite);
}

template <class IO, class A> void goatFields(IO &io, A &a) {
    actorFields(io, a);
    for (auto &position : a.checkpoints.positions)
        vector(io, position);
    io(a.checkpoints.gravities, a.checkpoints.cursor, a.hunger, a.zoom, a.forcedJumpSpeed,
       a.emissionRemainder, a.heldJumpFinished, a.jumpConsumed, a.headbuttFlag, a.heldJumpTicks,
       a.invulnerability, a.activeTicks, a.state, a.followingCount, a.teaProtection,
       a.attractCountdown, a.lastCheckpointDevice, a.deathSoundSuppressed, a.animationMode,
       a.baseSprite, a.attractFrequencyX, a.attractFrequencyY, a.followerCursor);
    vector(io, a.animationWeights);
    vector(io, a.attractCameraTarget);
    for (auto &sample : a.followerHistory) {
        vector(io, sample.position);
        io(sample.gravity, sample.speed, sample.state);
    }
}

template <class IO, class A> void scoreFields(IO &io, A &a) {
    io(a.value, a.firstDigit, a.lastDigit, a.firstGlyph, a.iconSprite, a.iconPaletteIndex,
       a.digits, a.life, a.fade, a.growth, a.layoutScale, a.screenSpace);
    vector(io, a.glyphScale);
    if constexpr (std::is_same_v<IO, mino::RunStateReader>) {
        if (a.firstDigit < 0 || a.lastDigit >= int(a.digits.size()) || a.firstDigit > a.lastDigit)
            io.reject();
    }
}

template <class IO, class A> void subtypeFields(IO &io, A &a) {
    using Actor = std::remove_cv_t<A>;
    if constexpr (std::is_same_v<Actor, KidActor>) {
        io(a.originalRadius);
    } else if constexpr (std::is_same_v<Actor, PickupActor>) {
        io(a.drawMarker, a.drawMain, a.uncountedLevelPickup);
        vector(io, a.markerWorldPosition);
    } else if constexpr (std::is_same_v<Actor, GrassBonusActor>) {
        io(a.bonusState);
    } else if constexpr (std::is_base_of_v<FloatingScoreActor, Actor>) {
        scoreFields(io, a);
        if constexpr (std::is_same_v<Actor, ExitTotalizer>)
            io(a.observedTotal);
    } else if constexpr (std::is_same_v<Actor, DeviceActor>) {
        io(a.variant, a.placementSlot, a.contactLatch);
    } else if constexpr (std::is_same_v<Actor, EnemyActor>) {
        io(a.patroller, a.variant, a.behavior, a.animationMode, a.baseSprite, a.launchCooldown,
           a.attackCooldown, a.riderAttached, a.charging, a.kind, a.cycleState, a.fireInterval,
           a.splitDepth, a.placementTransform, a.steeringRange, a.returnRadius, a.steeringAngle,
           a.steeringRate, a.spriteAngleOffset, a.verticalRebound);
        vector(io, a.animationWeights);
        vector(io, a.originalPosition);
        vector(io, a.originalVelocity);
    } else if constexpr (std::is_same_v<Actor, EnemyShotActor>) {
        io(a.lifetime, a.spin);
    } else if constexpr (std::is_same_v<Actor, EnemyBombActor>) {
        io(a.lifetime);
    } else if constexpr (std::is_same_v<Actor, CannonballActor>) {
        io(a.bounces, a.lifetime, a.hasLeftWater, a.spin, a.previousVerticalSpeed);
    }
}

// The ordering corresponds to the consecutive ActorKind wire values starting at Kid.
using StageTypes = std::tuple<KidActor, PickupActor, GrassBonusActor, ExitActor, FloatingScoreActor,
                              ExitTotalizer, DeviceActor, EnemyActor, EnemyShotActor, EnemyBombActor,
                              CannonballActor, DroppedFruitActor>;
static_assert(std::tuple_size_v<StageTypes> == uint32_t(ActorKind::DroppedFruit));

template <size_t I = 0> bool writeStageType(mino::RunStateWriter &io, const StageActor &a) {
    if constexpr (I == std::tuple_size_v<StageTypes>) {
        return false;
    } else {
        using Actor = std::tuple_element_t<I, StageTypes>;
        if (typeid(a) != typeid(Actor))
            return writeStageType<I + 1>(io, a);
        io(uint32_t(I + 1));
        subtypeFields(io, static_cast<const Actor &>(a));
        return true;
    }
}

template <size_t I = 0>
std::unique_ptr<StageActor> readStageType(mino::RunStateReader &io, StageRuntime &w, uint32_t kind) {
    if constexpr (I == std::tuple_size_v<StageTypes>) {
        return {};
    } else {
        if (kind != I + 1)
            return readStageType<I + 1>(io, w, kind);
        auto a = std::make_unique<std::tuple_element_t<I, StageTypes>>(w, RestoreActor{});
        subtypeFields(io, *a);
        return a;
    }
}

bool writeList(mino::RunStateWriter &io, const StageActor *head) {
    uint32_t count = 0;
    for (auto *a = head; a; a = a->next)
        if (++count > actorLimit)
            return false;
    io(count);
    for (auto *a = head; a; a = a->next) {
        if (!writeStageType(io, *a) && !writeRuntimeEffect(io, *a) && !writeLaunchFlash(io, *a))
            return false;
        actorFields(io, *a);
    }
    return true;
}

void readList(mino::RunStateReader &io, StageRuntime &w, StageActor *&head) {
    uint32_t count = 0;
    io(count);
    if (count > actorLimit)
        io.reject();
    StageActor **link = &head;
    StageActor *previous = nullptr;
    for (uint32_t i = 0; i < count && io.valid(); ++i) {
        uint32_t kind = 0;
        io(kind);
        auto a = kind <= uint32_t(ActorKind::DroppedFruit) ? readStageType(io, w, kind)
                 : kind == uint32_t(ActorKind::LaunchFlash) ? readLaunchFlash(io, w)
                 : readRuntimeEffect(io, w, ActorKind(kind));
        if (!a) {
            io.reject();
            return;
        }
        actorFields(io, *a);
        a->prev = previous;
        *link = a.release();
        previous = *link;
        link = &previous->next;
    }
}

template <class IO, class L, class B> void geometry(IO &io, L &layout, B &bounds) {
    io(layout.columns, layout.rows, bounds.halfWidth, bounds.halfHeight);
    vector(io, layout.scale);
    vector(io, layout.displayReciprocal);
    vector(io, layout.cellSize);
    vector(io, layout.viewportGap);
}

template <class IO, class W> void worldFields(IO &io, W &w) {
    io(w.glyphLookup, w.cursor.column, w.cursor.row, w.clock);
    vector(io, w.gridOffset);
    for (auto &c : w.terrainPalette)
        colour(io, c);
    colour(io, w.rainbow);
    io(w.medium.downwardRamp, w.medium.upwardRamp, w.medium.cachedVerticalCellSize,
       w.medium.sampleVolume, w.medium.splashSoundSuppressed, w.downwardCurrentPhase,
       w.upwardCurrentPhase, w.allocation.mediumFlags, w.allocation.changedMediumFlags,
       w.allocation.mediumEntryAge, w.allocation.oppositeContact25a, w.allocation.effectiveGravity,
       w.allocation.enemyAnimationVertical, w.allocation.cannonballSpin,
       w.allocation.splitChildGravity);
    io(w.score, w.stageTotal, w.highScore, w.recordCounter, w.multiplier, w.newRecord,
       w.exitContact, w.headbuttEvent, w.headbuttDisabled, w.sharedGrace, w.animationFrameFlags,
       w.jumpInput, w.attractTicks, w.movementIntent, w.gravityDirection, w.hazardContactCount,
       w.activeFollowers, w.exitOrdinal, w.exitBonus, w.requiredFruit, w.initialFruit,
       w.fruitPaletteIndex, w.stageIndex, w.grassSequence, w.bonusPickups, w.bestStageTime,
       w.timeRecordCounter, w.levelObjects, w.foundObjects, w.levelMinotaurs, w.foundMinotaurs,
       w.unlockExit, w.newBestStageTime, w.exitBonusStep, w.exitBonusProgress, w.sourceTime,
       w.placementReceiverRadius, w.alternateBurstSprite, w.cameraSettleFrames, w.dropFruitSequence,
       w.originalPauseFlag, w.lives, w.mode, w.modeDetail, w.stageTicks, w.exitFadeTicks,
       w.deathDisabled, w.terminal, w.playerVisible, w.sceneFade, w.displayFade,
       w.inputFriction, w.savedInputFriction);
    for (auto &m : w.messages) {
        io.text(m.text);
        io(m.ticks, m.row, m.style);
    }
    scalars(io, w.textRowsToClear, 256);
    io.sequence(w.spriteScales, [](auto &archive, auto &v) { vector(archive, v); }, 4096);
    io.sequence(w.sounds, [](auto &archive, auto &s) {
        archive(s.sample, s.gain, s.sourceOption);
        enumeration(archive, s.kind, uint32_t(RuntimeSound::Kind::Stop));
    }, actorLimit);
}

auto lists(StageRuntime &w) {
    return std::tie(w.ordinaryEffects, w.foregroundEffects, w.contactObjects, w.enemies,
                    w.grassBonuses, w.overlayEffects, w.placementOverlays);
}
auto lists(const StageRuntime &w) {
    return std::tie(w.ordinaryEffects, w.foregroundEffects, w.contactObjects, w.enemies,
                    w.grassBonuses, w.overlayEffects, w.placementOverlays);
}
} // namespace

bool writeWorld(mino::RunStateWriter &io, const StageRuntime &w) {
    geometry(io, w.layout, w.bounds);
    for (const auto *grid : {&w.working, &w.backup, &w.initialWorking, &w.initialBackup})
        scalars(io, *grid, GridCells);
    io(w.random.state());
    worldFields(io, w);
    goatFields(io, *w.goat);
    uint32_t rider = 0;
    if (w.goat->riding) {
        const StageActor *a = w.enemies;
        for (rider = 1; a && a != w.goat->riding; ++rider)
            a = a->next;
        if (!a)
            return false;
    }
    io(rider);
    return std::apply([&](auto ...heads) { return (writeList(io, heads) && ...); }, lists(w));
}

std::unique_ptr<StageRuntime> readWorld(mino::RunStateReader &io) {
    TerrainLayout layout{};
    TerrainBounds bounds{};
    geometry(io, layout, bounds);
    if (layout.columns <= 0 || layout.columns > 100 || layout.rows <= 0 || layout.rows > 100 ||
        layout.scale.x <= 0 || layout.scale.y <= 0 ||
        layout.displayReciprocal.x <= 0 || layout.displayReciprocal.y <= 0)
        return {};
    std::vector<uint32_t> working, backup, initialWorking, initialBackup;
    for (auto *grid : {&working, &backup, &initialWorking, &initialBackup}) {
        scalars(io, *grid, GridCells);
        if (grid->size() != GridCells || !io.valid())
            return {};
    }
    uint32_t seed = 0;
    io(seed);
    auto w = std::make_unique<StageRuntime>(layout, bounds, std::move(working), std::move(backup),
                                           StageAllocationInputs{}, MediumSharedState{}, seed);
    w->initialWorking = std::move(initialWorking);
    w->initialBackup = std::move(initialBackup);
    worldFields(io, *w);
    w->goat = std::make_unique<GoatActor>(*w, RestoreActor{});
    goatFields(io, *w->goat);
    uint32_t rider = 0;
    io(rider);
    std::apply([&](auto &...heads) { (readList(io, *w, heads), ...); }, lists(*w));
    if (rider != 0) {
        auto *a = w->enemies;
        for (; a && rider > 1; --rider)
            a = a->next;
        w->goat->riding = dynamic_cast<EnemyActor *>(a);
        if (!w->goat->riding)
            return {};
    }
    if (!io.valid() || w->stageIndex < 0 || w->stageIndex >= BankStageSlots ||
        w->goat->followerCursor >= w->goat->followerHistory.size() || w->terminal ||
        w->originalPauseFlag || w->attractTicks != 0)
        return {};
    return w;
}

void Access::applyFrontend(StageFrontend &target, StageFrontend &source) {
    using std::swap;
    swap(target.banks, source.banks);
    swap(target.names, source.names);
    source.page = StageFrontend::Page::Playing;
    source.keyboardNavigation = target.keyboardNavigation;
    target = std::move(source);
}

bool Access::bindBank(StageSession &s, Bank &bank, int stage) {
    StageSession current;
    current.setBank(bank);
    if (s.activeSlots_ != current.activeSlots_ || s.ordinal_ < 0 ||
        size_t(s.ordinal_) >= s.activeSlots_.size() || s.activeSlots_[size_t(s.ordinal_)] != stage)
        return false;
    s.bank_ = &bank;
    return true;
}

} // namespace goatup2::suspend
