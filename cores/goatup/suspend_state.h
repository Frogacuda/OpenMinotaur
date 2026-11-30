#pragma once

#include "effects.h"
#include "run_state_io.h"

#include <memory>

namespace goatup::suspend {

template <class Archive, class Vector> void point(Archive &io, Vector &value) {
    io(value.x, value.y);
}

template <class Archive, class Colour> void colour(Archive &io, Colour &value) {
    io(value.r, value.g, value.b, value.a);
    for (size_t i = 0; i < 3; ++i)
        io(value.phase[i], value.speed[i], value.amp[i], value.base[i]);
}

template <class Archive, class Draw> void actorDraw(Archive &io, Draw &value) {
    point(io, value.position);
    point(io, value.scale);
    colour(io, value.colour);
    io(value.angle, value.radius, value.frame, value.particle);
}

inline int platformSlot(const TowerSurface &tower, const Platform *platform) {
    for (size_t i = 0; i < tower.platforms.size(); ++i)
        if (&tower.platforms[i] == platform)
            return int(i);
    return -1;
}

inline bool bindPlatform(TowerSurface &tower, int slot, Platform *&platform) {
    if (slot < -1 || slot >= int(tower.platforms.size()))
        return false;
    platform = slot == -1 ? nullptr : &tower.platforms[size_t(slot)];
    return true;
}

template <class Node, class Transfer>
void writeList(mino::RunStateWriter &io, const Node *head, Transfer transfer) {
    uint32_t count = 0;
    for (auto *node = head; node; node = node->next)
        ++count;
    io(count);
    for (auto *node = head; node; node = node->next)
        transfer(io, *node);
}

// Restore directly into a fresh owner so failure unwinds through its destructor.
// Append in serialized order because traversal order affects contacts and RNG.
template <class Node, class Construct, class Transfer>
bool readList(mino::RunStateReader &io, Node *&head, Construct construct, Transfer transfer) {
    uint32_t count = 0;
    io(count);
    if (!io.valid() || head || count > 65536)
        return false;
    Node *tail = nullptr;
    for (uint32_t i = 0; i < count; ++i) {
        auto node = construct();
        if (!transfer(io, *node) || !io.valid())
            return false;
        node->prev = tail;
        if (tail)
            tail->next = node.get();
        else
            head = node.get();
        tail = node.release();
    }
    return true;
}

} // namespace goatup::suspend
