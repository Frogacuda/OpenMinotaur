#pragma once
#include "ground.h"
namespace superoxwars {
struct ColourOrb : GameEntity {
#ifdef MINO_PERSISTENT_SUSPEND
    ColourOrb(World &w, RestoreActor) : GameEntity(w) {}
#endif
    float clock = 0, clockRate = .04f;
    explicit ColourOrb(World &, const Entity &);
    void run() override;
    void hitBy(Entity &) override;
};
struct BonusTile : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    BonusTile(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    explicit BonusTile(World &, int cell, int kind);
    void hitBy(Entity &) override;
};
struct WeaponPickup : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    WeaponPickup(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    WeaponPickup(World &, int cell, int frame);
    void hitBy(Entity &) override;
};
struct Follower : GameEntity {
#ifdef MINO_PERSISTENT_SUSPEND
    Follower(World &w, RestoreActor) : GameEntity(w) {}
#endif
    int slot = 0;
    float lifetime = 1, decay = .0013f;
    Follower(World &, int frame);
    void run() override;
};
struct LifePickup : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    LifePickup(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    bool collected = false;
    float fade = 0;
    LifePickup(World &, int cell, int frame);
    void run() override;
    void hitBy(Entity &) override;
};
struct LifeToken : GameEntity {
#ifdef MINO_PERSISTENT_SUSPEND
    LifeToken(World &w, RestoreActor) : GameEntity(w) {}
#endif
    int side = 0, slot = 0, state = 0;
    float progress = 1, targetX = 0;
    LifeToken(World &, int frame);
    void run() override;
};
struct OxBlock : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    OxBlock(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    OxBlock(World &, int cell);
    void prepare(std::vector<ActorDraw> &) override;
    void hitBy(Entity &) override;
};
} // namespace superoxwars
