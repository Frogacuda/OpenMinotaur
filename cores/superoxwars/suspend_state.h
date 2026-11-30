#pragma once

#include "run_state_io.h"
#include "world.h"

#include <memory>

namespace superoxwars {
class Frontend;
class Scene;
namespace suspend {

enum class LocalActor : uint32_t { Backdrop = 256, Gauge, Label, Button };

template <class Archive, class Point> void point(Archive &io, Point &p) { io(p.x, p.y); }

template <class Archive, class Value> void colour(Archive &io, Value &c) {
    io(c.r, c.g, c.b, c.a);
}

template <class Archive, class Actor> void base(Archive &io, Actor &a) {
    point(io, a.position);
    point(io, a.velocity);
    point(io, a.damping);
    point(io, a.extent);
    point(io, a.scale);
    colour(io, a.colour);
    io(a.age, a.grace, a.type, a.frame, a.health, a.group, a.hitFlash, a.skipDraw, a.radius, a.angle,
       a.mass, a.z, a.dead, a.wrapped, a.noWrap, a.hidden, a.touching, a.hit, a.collidable,
       a.collisionFlags);
    if constexpr (std::is_base_of_v<GameEntity, std::remove_const_t<Actor>>)
        point(io, a.retained);
}

bool writeSceneActor(mino::RunStateWriter &, const Entity &);
std::unique_ptr<Entity> readSceneActor(mino::RunStateReader &, Scene &, LocalActor);
bool writeFrontendActor(mino::RunStateWriter &, const Entity &);
std::unique_ptr<Entity> readFrontendActor(mino::RunStateReader &, World &, Frontend &, LocalActor);

} // namespace suspend
} // namespace superoxwars
