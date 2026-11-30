#include "suspended_campaign.h"
#include <tuple>

namespace gr::reconstruction::ios {
namespace {
using suspend::tint;
using suspend::vector;
constexpr uint32_t maxActors = 32768;

template <class IO, class E> void actorFields(IO &io, E &e) {
    using Actor = std::remove_cv_t<E>;
    suspend::entity(io, e);
    if constexpr (std::is_base_of_v<Tao, Actor>) {
        io(e.arrival, e.arrivalStep, e.trailFrame);
        for (auto &point : e.trail)
            vector(io, point);
    }
    if constexpr (std::is_same_v<Actor, Ship>) {
        int32_t state = int32_t(e.state);
        io(state, e.fireTimer, e.firePeriod, e.fireBoost);
        if constexpr (std::is_same_v<IO, mino::RunStateReader>) {
            if (state < 0 || state > int32_t(Ship::State::Hidden))
                io.reject();
            e.state = Ship::State(state);
        }
    }
    if constexpr (std::is_same_v<Actor, Head>) {
        io(e.baseRadius, e.damageRadius, e.armour, e.originalArmour, e.frame, e.separation, e.bump,
           e.headCooldown, e.podCooldown, e.deathCountdown, e.baseSprite, e.opacities, e.modes,
           e.returnModes, e.targets, e.turnSteps, e.turnCounts, e.angles, e.opacity, e.mode,
           e.returnMode, e.turnTicks, e.target, e.turnStep, e.turning, e.movementAngle, e.speed);
        for (auto &point : e.positions)
            vector(io, point);
    }
    if constexpr (std::is_same_v<Actor, LaserBolt>)
        io(e.seed, e.frames);
    if constexpr (std::is_same_v<Actor, Fhbon>)
        io(e.baseSprite);
    if constexpr (std::is_same_v<Actor, Powerup>) {
        io(e.kind);
        if constexpr (std::is_same_v<IO, mino::RunStateReader>)
            if (unsigned(e.kind) >= 8)
                io.reject();
    }
    if constexpr (std::is_same_v<Actor, Pod> || std::is_same_v<Actor, Pod2>) {
        io(e.cell, e.row);
        if constexpr (std::is_same_v<IO, mino::RunStateReader>)
            if (unsigned(e.cell) >= e.world.cells.size())
                io.reject();
    }
    if constexpr (std::is_same_v<Actor, Pod>)
        io(e.baseScale);
    if constexpr (std::is_same_v<Actor, Pod2>)
        io(e.baseRadius);
    if constexpr (std::is_same_v<Actor, Spod>)
        io(e.acceleration, e.row, e.offspring);
    if constexpr (std::is_same_v<Actor, Shrapnel>)
        io(e.spin);
    if constexpr (std::is_same_v<Actor, ShrapnelBomb>)
        io(e.detonationY, e.fanCount, e.smart, e.fireTimer, e.firePeriod, e.armour);
    if constexpr (std::is_same_v<Actor, Cube>)
        io(e.entered, e.acceleration, e.armour, e.fragmentCount);
    if constexpr (std::is_same_v<Actor, AnalSurprise>)
        io(e.armour, e.fireTimer, e.firePeriod);
    if constexpr (std::is_same_v<Actor, Swarmer>)
        io(e.acceleration);
    if constexpr (std::is_same_v<Actor, Zakato>) {
        vector(io, e.physical);
        io(e.cellX, e.cellY, e.mode, e.bridgeVelocity, e.trailFrame, e.fading, e.fade,
           e.armour, e.variant);
        for (auto &point : e.trail)
            vector(io, point);
    }
    if constexpr (std::is_same_v<Actor, Barrel>)
        io(e.armour, e.spin, e.baseRadius);
    if constexpr (std::is_same_v<Actor, Xpart>)
        io(e.fade, e.fadeStep, e.growth, e.colour);
}

// Tuple indices are the wire kinds for this format version.
using Types = std::tuple<Ship, Head, MyBull, LaserZap, LaserBolt, LeftLaser, BottomLaser,
                         Fhbon, Powerup, Pod, Bomb, Pod2, Spod, EnemyBullet, Shrapnel,
                         ShrapnelBomb, Cube, AnalSurprise, Swarmer, Zakato, Barrel, Xpart>;

template <size_t I = 0> bool writeActor(mino::RunStateWriter &io, const Entity &e) {
    if constexpr (I == std::tuple_size_v<Types>) {
        return false;
    } else {
        using Actor = std::tuple_element_t<I, Types>;
        if (typeid(e) != typeid(Actor))
            return writeActor<I + 1>(io, e);
        io(uint32_t(I + 1));
        actorFields(io, static_cast<const Actor &>(e));
        return true;
    }
}

struct Bindings {
    Campaign &game;
    ShipWorld &ship;
    PickupWorld &pickups;
    PodWorld &pods;
    LaserWorld &lasers;
    EnemyWorld &enemies;

    template <class Actor> std::unique_ptr<Actor> make() {
        if constexpr (std::is_same_v<Actor, Ship>)
            return std::make_unique<Actor>(ship);
        else if constexpr (std::is_same_v<Actor, Head>)
            return std::make_unique<Actor>(game);
        else if constexpr (std::is_same_v<Actor, MyBull>) {
            if (!game.ship)
                return {};
            return std::make_unique<Actor>(ship.bulletBindings());
        } else if constexpr (std::is_constructible_v<Actor, LaserWorld &>)
            return std::make_unique<Actor>(lasers);
        else if constexpr (std::is_constructible_v<Actor, PodWorld &>)
            return std::make_unique<Actor>(pods);
        else if constexpr (std::is_constructible_v<Actor, EnemyWorld &>)
            return std::make_unique<Actor>(enemies);
        else if constexpr (std::is_constructible_v<Actor, PickupWorld &>)
            return std::make_unique<Actor>(pickups);
        else if constexpr (std::is_same_v<Actor, Xpart>)
            return std::make_unique<Actor>(game.palette);
        else
            return std::make_unique<Actor>();
    }
};

template <size_t I = 0>
std::unique_ptr<Entity> readActor(mino::RunStateReader &io, uint32_t kind, Bindings &bindings) {
    if constexpr (I == std::tuple_size_v<Types>) {
        return {};
    } else {
        if (kind != I + 1)
            return readActor<I + 1>(io, kind, bindings);
        auto actor = bindings.make<std::tuple_element_t<I, Types>>();
        if (actor)
            actorFields(io, *actor);
        return actor;
    }
}

template <class IO, class A> void controller(IO &io, A &ac) {
    io(ac.timeScale, ac.laserX, ac.deathRepel, ac.liveThreats, ac.laserFrozen,
       ac.bottomTrigger, ac.leftTrigger, ac.laserCharge, ac.powers, ac.hitFlash, ac.level,
       ac.dropChance, ac.dropIncrement, ac.dropReset, ac.warpUsed, ac.completed, ac.shipActive,
       ac.gameOver, ac.lives, ac.phase, ac.phaseTimer, ac.deflectionCount, ac.gridsWithoutDeath,
       ac.swarmerKills);
    tint(io, ac.headTint);
    tint(io, ac.bodyTint);
}

template <class IO, class G> void worldFields(IO &io, G &g) {
    io(g.clock, g.survival);
    controller(io, g.ac);
    vector(io, g.collision.lastPosition);
    vector(io, g.collision.normal);
    for (auto &c : g.palette)
        tint(io, c);
    for (auto &c : g.pickupTints)
        tint(io, c);
    auto scalar = [](auto &archive, auto &value) { archive(value); };
    io.sequence(g.cells, scalar, 1200);
    io.sequence(g.sounds, scalar, maxActors);
    io.sequence(g.achievements, scalar, 11);
}

template <class IO, class S, class P, class L, class E>
void bindingsFields(IO &io, S &ships, P &pods, L &lasers, E &enemies) {
    io(ships.alternateLayout, ships.clock, pods.decayPulse, pods.clearRow, lasers.barrelChance,
       lasers.zakatoCount, lasers.zakatoSpeed, enemies.feedback, enemies.clearRow,
       enemies.barrelChance);
    tint(io, ships.dyingTint);
    tint(io, pods.dimTint);
    tint(io, lasers.tint);
    tint(io, lasers.activeBeamTint);
    auto &bullets = ships.bulletBindings();
    tint(io, bullets.power0Tint);
    tint(io, bullets.power2Tint);
    tint(io, bullets.power1Tint);
}
} // namespace

Campaign::Campaign(Restore, std::function<Vec2(int32_t)> textureSize, DarwinRandom *sharedRandom)
    : ownedRandom(1), random(sharedRandom ? *sharedRandom : ownedRandom),
      effects{lists, random, palette, std::move(textureSize)}, ships_(*this), pickups_(*this),
      pods_(*this), lasers_(*this), enemies_(*this) {}

bool Campaign::writeSuspendedRun(mino::RunStateWriter &io) const {
    worldFields(io, *this);
    io(random.state(), feedback_, feedbackColour_, points_, launches_, completionTicks_,
       laserTimer_, laserPeriod_, podTimer_, podPeriod_, podQuota_, madePod_, pickupSequence_,
       goalsDone_, soundGains_, program.variables, program.wait, program.value,
       program.launchType, uint32_t(program.pc_), lists.nextId_);
    vector(io, input_);
    io.sequence(recentPickups_, [](auto &archive, auto &p) { archive(p.id, p.kind); }, maxActors);
    io.sequence(program.loops_, [](auto &archive, auto &loop) {
        archive(uint32_t(loop.pc), loop.remaining);
    }, 64);
    std::unordered_map<const Head *, uint64_t> heads;
    for (size_t i = 0; i < size_t(List::Count); ++i)
        for (auto *n = lists.first(List(i)); n; n = n->next)
            if (auto *h = dynamic_cast<const Head *>(n))
                heads.emplace(h, n->id);
    for (size_t i = 0; i < size_t(List::Count); ++i) {
        auto ids = lists.ids(List(i));
        if (ids.size() > maxActors)
            return false;
        io(uint32_t(ids.size()));
        for (auto *n = lists.first(List(i)); n; n = n->next) {
            const auto *e = dynamic_cast<const Entity *>(n);
            io(n->id);
            if (!e || !writeActor(io, *e))
                return false;
            if (auto *head = dynamic_cast<const Head *>(e)) {
                const auto parent = heads.find(head->parent);
                if ((head->type == 7 || head->mode == 3) && parent == heads.end())
                    return false;
                io(parent == heads.end() ? uint64_t(0) : parent->second);
            }
        }
    }
    bindingsFields(io, ships_, pods_, lasers_, enemies_);
    return true;
}

bool Campaign::restoreSuspendedRun(mino::RunStateReader &io) {
    worldFields(io, *this);
    if (!io.valid() || ac.level < 0 || ac.gameOver || cells.size() != 1200)
        return false;
    program = LevelProgram(ac.level, survival);
    uint32_t seed = 0, scriptPosition = 0;
    uint64_t nextId = 0;
    io(seed, feedback_, feedbackColour_, points_, launches_, completionTicks_, laserTimer_,
       laserPeriod_, podTimer_, podPeriod_, podQuota_, madePod_, pickupSequence_, goalsDone_,
       soundGains_, program.variables, program.wait, program.value, program.launchType,
       scriptPosition, nextId);
    if (scriptPosition > program.script_.size() || nextId == 0)
        return false;
    program.pc_ = scriptPosition;
    vector(io, input_);
    io.sequence(recentPickups_, [](auto &archive, auto &p) {
        archive(p.id, p.kind);
        if (unsigned(p.kind) >= 8)
            archive.reject();
    }, maxActors);
    io.sequence(program.loops_, [&](auto &archive, auto &loop) {
        uint32_t position = 0;
        archive(position, loop.remaining);
        if (position > program.script_.size())
            archive.reject();
        loop.pc = position;
    }, 64);

    Bindings bindings{*this, ships_, pickups_, pods_, lasers_, enemies_};
    std::unordered_map<uint64_t, Head *> heads;
    std::vector<std::pair<Head *, uint64_t>> parents;
    uint32_t actorCount = 0;
    for (size_t i = 0; i < size_t(List::Count) && io.valid(); ++i) {
        uint32_t count = 0;
        io(count);
        if (count > maxActors - actorCount)
            return false;
        actorCount += count;
        for (uint32_t j = 0; j < count && io.valid(); ++j) {
            uint64_t id = 0;
            uint32_t kind = 0;
            io(id, kind);
            if (!io.valid() || id == 0 || id >= nextId || lists.contains(id))
                return false;
            auto e = readActor(io, kind, bindings);
            if (!e || !io.valid())
                return false;
            if (auto *player = dynamic_cast<Ship *>(e.get())) {
                if (ship || List(i) != List::L3b0)
                    return false;
                ship = player;
                shipPosition = &player->position;
                pickups_.ship = pods_.ship = player;
            }
            if (auto *head = dynamic_cast<Head *>(e.get())) {
                uint64_t parent = 0;
                io(parent);
                heads.emplace(id, head);
                parents.emplace_back(head, parent);
            }
            lists.nextId_ = id;
            lists.append(List(i), std::move(e));
        }
    }
    if (!io.valid() || !ship || currentShip() != ship)
        return false;
    for (auto [head, parentId] : parents) {
        const auto parent = heads.find(parentId);
        if (parentId && (parent == heads.end() || parent->second == head))
            return false;
        if (parentId)
            head->parent = parent->second;
        else if ((head->type == 7 || head->mode == 3))
            return false;
    }
    lists.nextId_ = nextId;
    bindingsFields(io, ships_, pods_, lasers_, enemies_);
    if (!io.complete())
        return false;
    random.seed(seed);
    return true;
}

} // namespace gr::reconstruction::ios
