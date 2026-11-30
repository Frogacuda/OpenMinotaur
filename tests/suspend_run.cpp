#include "native_classic.h"
#include "run_state_io.h"
#include "suspend_slots.h"
#include "../cores/fiveaday/world.h"
#include "../cores/goatup/world.h"
#include "../cores/superoxwars/frontend.h"
#ifdef MINO_DEFLEX_SUSPEND_CHECK
#include "../reconstruction/deflex/world.h"
#endif

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>

#define REQUIRE(condition)                                                                         \
    do {                                                                                           \
        if (!(condition))                                                                          \
            throw std::runtime_error(#condition);                                                  \
    } while (false)

using gr::reconstruction::ios::Classic;
using gr::reconstruction::ios::DarwinRandom;
using mino::SuspendSlots;
using Result = SuspendSlots::RestoreResult;

namespace {
constexpr const char *game = "gridrunner-classic";
constexpr const char *control = "gridrunner";

void competingResumes(const SuspendSlots &slots) {
    REQUIRE(slots.save("competing", {42}));
    Result first{}, second{};
    const auto accept = [](const auto &) { return true; };
    std::thread a([&] { first = slots.restore("competing", accept); });
    std::thread b([&] { second = slots.restore("competing", accept); });
    a.join();
    b.join();
    REQUIRE((first == Result::Restored && second == Result::Missing) ||
            (first == Result::Missing && second == Result::Restored));
}

void advance(Classic &run, uint32_t from, uint32_t to) {
    for (uint32_t tick = from; tick < to; ++tick) {
        const double dx = tick % 90 < 45 ? .025 : -.025;
        run.tick(dx, 0, tick);
    }
}

SuspendSlots::State capture(const Classic &run) {
    SuspendSlots::State data;
    mino::RunStateWriter writer(data);
    run.writeSuspendedRun(writer);
    return data;
}

void goatTick(goatup::World &world, bool climb) {
    goatup::ClimbInput input;
    if (climb) {
        // Follow the closest solid cell of the next platform using ordinary input.
        double target = world.goat.heading, shortest = 10;
        if (const auto *p = world.tower.find(std::max(1, world.game.highestPlatform + 1)))
            for (int tile = 0; tile < goatup::PlatformTiles; ++tile) {
                const double angle = (tile + .5) / goatup::PlatformTiles - .5;
                const double distance = std::abs(angle - world.goat.heading);
                if (p->tiles[size_t(tile)] > 0 && distance < shortest) {
                    target = angle;
                    shortest = distance;
                }
            }
        input = {goatup::ClimbInput::Method::DirectAxis,
                 std::clamp((target - world.goat.heading) * 15., -.65, .65), true};
    }
    world.tick(input);
    std::vector<goatup::ActorDraw> draw;
    world.prepareBackground(draw);
    draw.clear();
    world.prepareForeground(draw);
}

SuspendSlots::State capture(const goatup::World &run) {
    SuspendSlots::State data;
    mino::RunStateWriter writer(data);
    run.writeSuspendedRun(writer);
    return data;
}

uint64_t goatTrace(goatup::World &world, bool climb) {
    uint64_t hash = 14695981039346656037ull;
    const int ticks = climb ? 90 : 340;
    for (int tick = 0; tick < ticks; ++tick) {
        goatTick(world, climb);
        for (const auto byte : capture(world)) {
            hash ^= byte;
            hash *= 1099511628211ull;
        }
    }
    if (!climb)
        REQUIRE(world.game.returning);
    return hash;
}

template <class Archive, class Record> void transferRecords(Archive &io, Record &records) {
    io(records.bonuses, records.uniqueBonuses, records.billyGoats, records.mostKids,
       records.highestPlatform);
}

void goatSuspension(const SuspendSlots &slots, bool write, bool summit) {
    const std::string id = summit ? "goat-summit" : "goatup";
    const auto proof = id + "-proof";
    goatup::CollectionRecord records;
    goatup::World world(records, write ? 1 : 999, write);
    world.actors.spriteSize = [](int) { return goatup::Vec2{1, 1}; };
    world.actors.sound = [](int, int) {};
    world.game.stopSound = [](int) {};

    if (write) {
        if (summit) {
            world.tower.scroll = float(512. * .4 - .6);
            world.goat.jumped = true;
            world.game.ticks = 100;
            for (int i = 0; i < 1200 && !world.game.summitBirdSent; ++i)
                goatTick(world, false);
            REQUIRE(world.game.summitBirdSent && !world.game.returning);
        } else {
            for (int i = 0; i < 180; ++i)
                goatTick(world, true);
            REQUIRE(world.goat.historyCount >= 9 && world.tower.find(1));
            world.kids.create();
            world.effects.conveyorCap(*world.tower.find(1), 185, 0, 20);
            world.effects.splash(4, -.01f, 1, world.goat.position, 0x00ff40ff, 0x008000ff);
            REQUIRE(world.kids.count() == 1 && world.effects.particles() >= 4);
        }
        REQUIRE(!world.game.gameOver);
        REQUIRE(slots.save(id, capture(world)));
        const auto recordsAtSuspend = records;
        const auto hash = goatTrace(world, !summit);
        SuspendSlots::State expected;
        mino::RunStateWriter io(expected);
        transferRecords(io, recordsAtSuspend);
        io(hash);
        REQUIRE(slots.save(proof, expected));
    } else {
        uint64_t expectedHash = 0;
        REQUIRE(slots.restore(proof, [&](const auto &data) {
            mino::RunStateReader io(data);
            transferRecords(io, records);
            io(expectedHash);
            return io.complete();
        }) == Result::Restored);
        REQUIRE(slots.restore(id, [&](const auto &data) {
            mino::RunStateReader io(data);
            return world.restoreSuspendedRun(io) && capture(world) == data;
        }) == Result::Restored);
        REQUIRE(goatTrace(world, !summit) == expectedHash);
        REQUIRE(!slots.exists(id));
    }
}

#ifdef MINO_DEFLEX_SUSPEND_CHECK
struct DeflexDraw : deflex::GridRenderer, deflex::ActorRenderer {
    void quad(const std::array<deflex::GridVertex, 6> &, bool, int) override {}
    void emit(const deflex::ActorSprite &) override {}
};

void deflexTick(deflex::World &world, int tick) {
    if (tick % 33 == 12)
        world.input.pending = (tick / 33) % 2;
    world.tick(false);
    DeflexDraw draw;
    const neon::vec2d view{480, 320};
    world.drawGrid(draw, draw, view, false);
    world.drawActors(draw, view, false, false);
    world.drawActors(draw, view, true, false);
}

SuspendSlots::State deflexCapture(const deflex::World &world) {
    SuspendSlots::State state;
    mino::RunStateWriter io(state);
    REQUIRE(world.writeSuspendedRun(io));
    return state;
}

uint64_t deflexTrace(deflex::World &world, int first, int end) {
    uint64_t hash = 14695981039346656037ull;
    for (int i = first; i < end; ++i) {
        deflexTick(world, i);
        for (const auto &sound : world.sounds) {
            hash = (hash ^ uint64_t(sound.sample)) * 1099511628211ull;
            hash = (hash ^ uint64_t(sound.volume)) * 1099511628211ull;
        }
        world.sounds.clear();
        if (world.context.levelFinished) {
            hash = (hash ^ uint64_t(world.context.levelFrames)) * 1099511628211ull;
            hash = (hash ^ uint64_t(world.context.levelSucceeded)) * 1099511628211ull;
            break;
        }
        if (i % 5 == 0 || i == end - 1)
            for (const auto byte : deflexCapture(world))
                hash = (hash ^ byte) * 1099511628211ull;
    }
    return hash;
}

void deflexSuspension(const SuspendSlots &slots, bool write) {
    const std::vector<neon::vec2d> sizes(1024, {16, 16});
    int laterRuns = 0;
    for (int level = 0; level < deflex::kPlayableLevelCount; ++level) {
        for (const int tick : {24, 150}) try {
            const auto id = "deflex-" + std::to_string(level) + "-" + std::to_string(tick);
            const auto proof = id + "-proof";
            deflex::Progress progress;
            deflex::World world(level, progress, sizes, write ? 42 : 123,
                                write ? deflex::WorldMode::Standard : deflex::WorldMode::Scenery);
            if (write) {
                deflexTrace(world, 0, tick);
                if (tick == 150 && world.context.levelFinished)
                    continue;
                REQUIRE(slots.save(id, deflexCapture(world)));
                SuspendSlots::State expected;
                mino::RunStateWriter io(expected);
                io(deflexTrace(world, tick, tick + 86));
                REQUIRE(slots.save(proof, expected));
            } else {
                if (tick == 150 && !slots.exists(id))
                    continue;
                uint64_t expectedHash = 0;
                REQUIRE(slots.restore(proof, [&](const auto &data) {
                    mino::RunStateReader io(data);
                    io(expectedHash);
                    return io.complete();
                }) == Result::Restored);
                REQUIRE(slots.restore(id, [&](const auto &data) {
                    mino::RunStateReader io(data);
                    return world.restoreSuspendedRun(io) && deflexCapture(world) == data;
                }) == Result::Restored);
                REQUIRE(deflexTrace(world, tick, tick + 86) == expectedHash);
            }
            if (tick == 150)
                ++laterRuns;
        } catch (const std::exception &error) {
            throw std::runtime_error("Deflex level " + std::to_string(level + 1) + ", tick " +
                                     std::to_string(tick) + ": " + error.what());
        }
    }
    REQUIRE(laterRuns > 0);
    std::cout << "Deflex: 52 opening snapshots and " << laterRuns << " later snapshots\n";
}
#endif

SuspendSlots::State fiveADayCapture(const fiveaday::World &world) {
    SuspendSlots::State state;
    mino::RunStateWriter io(state);
    REQUIRE(world.writeSuspendedRun(io));
    return state;
}

uint64_t fiveADayTrace(fiveaday::World &world, int count, uint64_t &sounds) {
    uint64_t hash = 14695981039346656037ull;
    std::vector<fiveaday::ActorDraw> draws;
    for (int tick = 0; tick < count; ++tick) {
        const double horizontal = tick % 80 < 40 ? .4 : -.3;
        world.tick({{horizontal, -.4}, tick % 45 < 30});
        draws.clear();
        world.prepareForeground(draws);
        REQUIRE(world.checkpoint.empty() && !world.gameOver);
        if (tick % 10 == 0 || tick == count - 1)
            for (const auto byte : fiveADayCapture(world))
                hash = (hash ^ byte) * 1099511628211ull;
    }
    return hash ^ sounds;
}

void fiveADaySuspension(const SuspendSlots &slots, bool write) {
    for (int era = 0; era < 6; ++era) try {
        const auto id = "fiveaday-" + std::to_string(era);
        const auto proof = id + "-proof";
        uint64_t sounds = 0;
        fiveaday::World world(write ? 81 : 123);
        world.sound = [&](int sample, int gain) {
            sounds = (sounds ^ uint64_t(sample)) * 1099511628211ull;
            sounds = (sounds ^ uint64_t(gain)) * 1099511628211ull;
        };
        if (write) {
            world.start(era, 6);
            fiveADayTrace(world, 170, sounds);
            for (const char birth : std::string("SLJBPDNM:"))
                world.obey(birth);
            // Include a carried fruit and its live owner in separate lists.
            REQUIRE(dynamic_cast<fiveaday::Fruit *>(world.fruits)->parent);
            auto *boss = dynamic_cast<fiveaday::Boss *>(world.enemies);
            REQUIRE(boss);
            fiveaday::Bomber *bomber = nullptr;
            for (auto *actor = world.enemies; actor && !bomber; actor = actor->next)
                bomber = dynamic_cast<fiveaday::Bomber *>(actor);
            REQUIRE(bomber);
            world.add(world.enemies, new fiveaday::HomingMissile(world, *boss));
            world.add(world.enemies, new fiveaday::Mine(world, *boss));
            world.add(world.enemies, new fiveaday::Bomb(world, *bomber));
            world.radialShoot(*boss, 5, 0, 1, .005f);
            ++world.scriptCursor; // Normal sequence increments after the boss opcode.
            REQUIRE(slots.save(id, fiveADayCapture(world)));
            sounds = 0;
            SuspendSlots::State expected;
            mino::RunStateWriter io(expected);
            io(fiveADayTrace(world, 220, sounds));
            REQUIRE(slots.save(proof, expected));
        } else {
            uint64_t expected = 0;
            REQUIRE(slots.restore(proof, [&](const auto &data) {
                mino::RunStateReader io(data);
                io(expected);
                return io.complete();
            }) == Result::Restored);
            REQUIRE(slots.restore(id, [&](const auto &data) {
                mino::RunStateReader io(data);
                return world.restoreSuspendedRun(io) && fiveADayCapture(world) == data;
            }) == Result::Restored);
            REQUIRE(dynamic_cast<fiveaday::Fruit *>(world.fruits)->parent);
            REQUIRE(fiveADayTrace(world, 220, sounds) == expected);
        }
    } catch (const std::exception &error) {
        throw std::runtime_error("Five a Day era " + std::to_string(era + 1) + ": " + error.what());
    }
}

SuspendSlots::State oxCapture(const superoxwars::Scene &scene, const superoxwars::Frontend &front) {
    SuspendSlots::State state;
    mino::RunStateWriter io(state);
    REQUIRE(scene.writeSuspendedRun(io));
    front.writeSuspendedRun(io);
    return state;
}

uint64_t oxTrace(superoxwars::World &world, superoxwars::Scene &scene,
                 superoxwars::Frontend &front, int frames, uint64_t &events) {
    uint64_t hash = 14695981039346656037ull;
    std::vector<superoxwars::ActorDraw> draw, overlay;
    std::vector<superoxwars::TextLine> text;
    for (int tick = 0; tick < frames; ++tick) {
        superoxwars::PlayerInput input;
        input.analogMovement = {tick % 70 < 35 ? .4 : -.4, -.15};
        input.worldInfluence = tick % 100 < 50 ? .25 : -.25;
        world.tick(input);
        front.prepare(world, scene, text, overlay);
        world.prepare(draw);
        world.prepareForeground(draw);
        world.finishForeground();
        REQUIRE(world.coverageStop.empty() && front.screen == superoxwars::Frontend::Screen::Playing);
        if (tick % 10 == 0 || tick == frames - 1)
            for (const auto byte : oxCapture(scene, front))
                hash = (hash ^ byte) * 1099511628211ull;
    }
    return hash ^ events;
}

void oxSuspension(const SuspendSlots &slots, bool write) {
    for (int area = 0; area < superoxwars::Scene::SupportedAreas; ++area) try {
        const auto id = "superoxwars-" + std::to_string(area);
        const auto proof = id + "-proof";
        superoxwars::World world(write ? 21 : 903);
        superoxwars::Scene scene(world);
        superoxwars::Frontend front;
        front.records.unlocked = superoxwars::Scene::SupportedAreas - 1;
        front.records.starts[size_t(area)].lives = 9;
        uint64_t events = 0;
        world.sound = [&](int sound, int gain) {
            events = (events ^ uint64_t(sound)) * 1099511628211ull;
            events = (events ^ uint64_t(gain)) * 1099511628211ull;
        };
        world.checkpoint = [&](int level) {
            events = (events ^ uint64_t(level)) * 1099511628211ull;
        };
        world.achievement = [&](int goal) { front.goal(goal); };
        if (write) {
            front.attach(world, scene);
            front.run(world, scene);
            front.selectedLevel = area;
            front.phase = superoxwars::Frontend::Phase::Start;
            front.run(world, scene);
            oxTrace(world, scene, front, 180, events);
            if (area == 9)
                REQUIRE(std::isinf(scene.waves.fractionStep)); // Scripted zero-count wave.
            if (area % 2 == 1) {
                world.blueTotal = world.redTotal = 6;
                world.blueRemaining = 1;
                world.redRemaining = 2;
                scene.bossPhase = true;
                world.bossPresent = false;
                scene.beginBonus();
            }
            REQUIRE(slots.save(id, oxCapture(scene, front)));
            events = 0;
            SuspendSlots::State expected;
            mino::RunStateWriter io(expected);
            io(oxTrace(world, scene, front, 300, events));
            if (area % 2 == 1)
                REQUIRE(world.level == area + 1);
            REQUIRE(slots.save(proof, expected));
        } else {
            uint64_t expected = 0;
            REQUIRE(slots.restore(proof, [&](const auto &data) {
                mino::RunStateReader io(data);
                io(expected);
                return io.complete();
            }) == Result::Restored);
            REQUIRE(slots.restore(id, [&](const auto &data) {
                mino::RunStateReader io(data);
                REQUIRE(scene.restoreSuspendedRun(io, front));
                REQUIRE(front.restoreSuspendedRun(io));
                REQUIRE(oxCapture(scene, front) == data);
                return true;
            }) == Result::Restored);
            front.connect(world, scene);
            REQUIRE(oxTrace(world, scene, front, 300, events) == expected);
        }
    } catch (const std::exception &error) {
        throw std::runtime_error("Super Ox Wars area " + std::to_string(area + 1) + ": " + error.what());
    }
}
} // namespace

int main(int argc, char **argv) try {
    REQUIRE(argc == 3);
    const std::string phase = argv[1];
    const SuspendSlots slots(argv[2]);
    DarwinRandom random(phase == "write" ? 97 : 555);
    Classic run(&random);
    REQUIRE(!run.runInProgress());

    if (phase == "write") {
        run.start();
        advance(run, 1, 150);
        REQUIRE(run.runInProgress());
        REQUIRE(slots.save(game, {1, 2, 3}));
        REQUIRE(slots.save(game, capture(run)));
        REQUIRE(!slots.save(game, {}));
        REQUIRE(!slots.save("../outside", {1}));
        advance(run, 150, 320);
        REQUIRE(slots.save(control, capture(run)));
        REQUIRE(slots.save("damaged", {42}));
        const auto damaged = std::filesystem::path(argv[2]) / "suspended-runs" / "damaged.run";
        std::fstream file(damaged, std::ios::in | std::ios::out | std::ios::binary);
        file.seekp(-1, std::ios::end);
        file.put(43);
        file.close();
        REQUIRE(file);
        REQUIRE(slots.save("interrupted", {21}));
        goatSuspension(slots, true, false);
        goatSuspension(slots, true, true);
        fiveADaySuspension(slots, true);
        oxSuspension(slots, true);
#ifdef MINO_DEFLEX_SUSPEND_CHECK
        deflexSuspension(slots, true);
#endif
    } else if (phase == "interrupted") {
        slots.restore("interrupted", [](const auto &) -> bool { std::_Exit(0); });
        throw std::runtime_error("interrupted restore never entered callback");
    } else if (phase == "restore") {
        REQUIRE(slots.exists(game) && slots.exists(control));
        REQUIRE(slots.restore(game, [&](const auto &data) {
            auto truncated = data;
            truncated.pop_back();
            mino::RunStateReader reader(truncated);
            REQUIRE(!run.restoreSuspendedRun(reader));
            REQUIRE(!run.runInProgress());
            return false;
        }) == Result::Rejected);
        REQUIRE(slots.exists(game));
        REQUIRE(slots.restore(game, [&](const auto &data) {
            mino::RunStateReader reader(data);
            return run.restoreSuspendedRun(reader);
        }) == Result::Restored);
        REQUIRE(run.runInProgress());
        REQUIRE(!slots.exists(game) && slots.exists(control));
        advance(run, 150, 320);
        REQUIRE(slots.restore(control, [&](const auto &data) {
            REQUIRE(data == capture(run));
            return true;
        }) == Result::Restored);
        REQUIRE(slots.restore("interrupted", [](const auto &data) {
            return data == SuspendSlots::State{21};
        }) == Result::Restored);
        goatSuspension(slots, false, false);
        goatSuspension(slots, false, true);
        fiveADaySuspension(slots, false);
        oxSuspension(slots, false);
#ifdef MINO_DEFLEX_SUSPEND_CHECK
        deflexSuspension(slots, false);
#endif
    } else {
        REQUIRE(phase == "consumed");
        const auto unexpected = [](const auto &) -> bool { throw std::runtime_error("replayed"); };
        REQUIRE(slots.restore(game, unexpected) == Result::Missing);
        REQUIRE(slots.restore(control, unexpected) == Result::Missing);
        REQUIRE(slots.restore("damaged", unexpected) == Result::Rejected);
        REQUIRE(slots.exists("damaged"));
        REQUIRE(slots.discard("damaged") && !slots.exists("damaged"));
        REQUIRE(slots.discard("damaged") && !slots.discard("../outside"));
        const auto directory = std::filesystem::path(argv[2]) / "suspended-runs" / "directory.run";
        REQUIRE(std::filesystem::create_directory(directory));
        REQUIRE(!slots.discard("directory") && std::filesystem::is_directory(directory));
        competingResumes(slots);
    }
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
