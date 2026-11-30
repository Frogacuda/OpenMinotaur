#pragma once
#include "ground.h"
namespace superoxwars {
struct Nose : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    Nose(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    Nose(World &w, int tile) : GroundEnemy(w, tile, 7) {}
    void run() override;
    void hitBy(Entity &) override;
};
struct Horn : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    Horn(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    Horn(World &, int tile);
    void run() override;
    void hitBy(Entity &) override;
};
struct Ear : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    Ear(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    int hingeState = 0;
    float hingeStep = 0;
    bool queued = false;
    Ear(World &, int tile);
    void run() override;
    void hitBy(Entity &) override;
    void prepare(std::vector<ActorDraw> &) override;
};
struct Tooth : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    Tooth(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    Tooth(World &, int tile, bool inverted);
    void run() override;
};
struct Flower : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    Flower(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    Flower(World &, int tile);
    void hitBy(Entity &) override;
};
struct Fox : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    Fox(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    Fox(World &, int tile);
};
struct Fence : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    Fence(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    uint32_t material = 3;
    Fence(World &, int tile, int variant);
    void run() override;
    void hitBy(Entity &) override;
};
struct Mine : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    Mine(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    int countdown = 0, column = 0, scriptRow = 0;
    Mine(World &, int tile, int row);
    void run() override;
    void hitBy(Entity &) override;
    void detonate();
};
struct Pyramid : GroundEnemy {
#ifdef MINO_PERSISTENT_SUSPEND
    Pyramid(World &w, RestoreActor tag) : GroundEnemy(w, tag) {}
#endif
    bool activated = false;
    int countdown = 3, period = 3, missiles = 0, spawnPhase = 0;
    Pyramid(World &, int tile);
    void run() override;
    void hitBy(Entity &) override;
    void prepare(std::vector<ActorDraw> &) override;
};
} // namespace superoxwars
