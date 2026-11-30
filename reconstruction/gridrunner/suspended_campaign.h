#pragma once
#include "native_draw.h"
#include "run_state_io.h"

namespace gr::reconstruction::ios::suspend {

template <class IO, class V> void vector(IO &io, V &v) { io(v.x, v.y); }

template <class IO, class C> void tint(IO &io, C &c) {
    io(c.r, c.g, c.b, c.a, c.phase, c.speed, c.amplitude, c.base);
}

template <class IO, class E> void entity(IO &io, E &e) {
    io(e.dead, e.flag05, e.wrapped, e.noWrap, e.contact08, e.contact09, e.acceptsContact,
       e.field0c, e.age, e.type, e.depth, e.sprite, e.drawDelay, e.collisionGroup,
       e.collisionFlags, e.angle, e.response, e.fieldFc, e.field104, e.field108, e.flashTicks,
       e.mass, e.radius);
    tint(io, e.tint);
    vector(io, e.position);
    vector(io, e.velocity);
    vector(io, e.damping);
    vector(io, e.wrapExtent);
    vector(io, e.scale);
}

template <class IO, class S> void stars(IO &io, S &s) {
    for (auto &star : s.stars())
        entity(io, star);
}

template <class IO, class D> void draw(IO &io, D &d) {
    io.sequence(d.suspendedSprites(), [](auto &archive, auto &sprite) {
        vector(archive, sprite.position);
        vector(archive, sprite.scale);
        tint(archive, sprite.tint);
        archive(sprite.frame, sprite.angle, sprite.depth, sprite.diameter, sprite.beamRow,
                sprite.beamRadius, sprite.chargeFraction, sprite.charging);
    }, 100000);
}

} // namespace gr::reconstruction::ios::suspend
