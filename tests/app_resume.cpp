// Run once normally and once with --lose-context, in fresh processes. Compare
// traces: the recovery must retain game/audio state and the next rendered frames.
#define MINOTAUR_SHELL_TEST
#include "../platform/main.cpp"
#if defined(MINO_PERSISTENT_SUSPEND) && defined(MINO_CORE_GOATUP2)
#include "../cores/goatup2/bank_storage.h"
#include "../cores/goatup2/editor_document.h"
#endif
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#define REQUIRE(x)                                                                                 \
    do {                                                                                           \
        if (!(x))                                                                                  \
            throw std::runtime_error(std::string(#x) + ":" + std::to_string(__LINE__));            \
    } while (false)
uint64_t hashBytes(const void *data, size_t count, uint64_t h = 14695981039346656037ull) {
    auto *p = static_cast<const uint8_t *>(data);
    while (count--) {
        h ^= *p++;
        h *= 1099511628211ull;
    }
    return h;
}
void retainedBindings(App &app, bool lose, bool es) {
    using namespace neon::render;
    NeonDevice device;
    device.setHost(&app.host);
    REQUIRE(!device.Init(0, 32, 32, 0, 32, 32, 0));
    device.InitAllShaders();
    NeonBaseRender draw;
    draw.Init(&device);
    REQUIRE(!draw.GetVertexBufferWO(0, 3, -1, false));
    draw.initialised = 1;
    draw.primitive = GL_TRIANGLES;
    draw.shader = 2;
    draw.renderTarget = device.GetRTTexture(32, 16);
    REQUIRE(draw.renderTarget >= 0);
    const int retired = device.CreateVertexBufferWO(0, 3, -1);
    REQUIRE(retired >= 0);
    device.DestroyVertexuffer(retired, 0);
    draw.constEnabled[1] = true;
    draw.constEnabled[5] = true;
    for (int i = 0; i < 4; ++i) {
        draw.constants[4 + i] = float(i + 1) * .25f;
        draw.constants[20 + i] = .5f;
    }
    device.BeginFrame();
    draw.Render(0);
    device.PresentFrame();
    SDL_Event event{};
    event.type = SDL_EVENT_WILL_ENTER_BACKGROUND;
    lifecycleWatch(&app, &event);
    if (lose) {
        auto old = app.gl;
        REQUIRE(SDL_GL_MakeCurrent(app.window, nullptr));
        REQUIRE(SDL_GL_DestroyContext(old));
        REQUIRE(createContext(app, es));
        app.gl = old;
    }
    event.type = lose ? SDL_EVENT_RENDER_DEVICE_RESET : SDL_EVENT_DID_ENTER_FOREGROUND;
    lifecycleWatch(&app, &event);
    REQUIRE(app.graphicsDirty);
    REQUIRE(synchronizeGraphics(app));
    setPaused(app, false);
    int w = 0, h = 0;
    device.GetCurrentRtSize(&w, &h);
    REQUIRE(w == 32 && h == 16);
    NeonVertex unused{};
    REQUIRE(device.UpdateBufferFromMem(retired, &unused, 1) == -1);
    draw.constEnabled[1] = false;
    draw.shader = 999;
    for (int i = 0; i < 4; ++i)
        draw.constants[4 + i] = .9f;
    device.BeginFrame();
    draw.Render(0);
    device.PresentFrame();
    GLint program = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    const int location = glGetUniformLocation(unsigned(program), "c1");
    REQUIRE(location >= 0);
    float value[4]{};
    glGetUniformfv(unsigned(program), location, value);
    for (int i = 0; i < 4; ++i)
        REQUIRE(value[i] == float(i + 1) * .25f);
    REQUIRE(glGetError() == GL_NO_ERROR);
    device.Destroy(true);
}

#ifdef MINO_COLLECTION_TITLE
#ifdef MINO_CORE_GOATUP2
std::filesystem::path goatUp2EditedBank(const App &app) {
    const auto *entry = findCore("goatup2");
    REQUIRE(entry && entry->info->saveGameId);
    return std::filesystem::path(app.savesRoot) / entry->info->saveGameId /
           "goatup2-editor-bank-1.dat";
}

std::vector<uint8_t> readGoatUp2EditedBank(const App &app) {
    std::ifstream file(goatUp2EditedBank(app), std::ios::binary);
    REQUIRE(file);
    return {std::istreambuf_iterator<char>(file), {}};
}

std::vector<uint8_t> createGoatUp2EditedBank(App &app, uint32_t terrain = 0x30001) {
    std::vector<uint8_t> original, edited;
    REQUIRE(readBundledAsset("goatup2", "DEFAULT_0", original));
    goatup2::Bank bank;
    std::string error;
    REQUIRE(goatup2::readBank(original, bank, error));
    auto &stage = bank.stages[0];
    const int pickup = int(goatup2::ObjectKind::BonusPickup);
    stage.objects.erase(std::remove_if(stage.objects.begin(), stage.objects.end(),
                                       [pickup](const auto &object) { return object.type == pickup; }),
                        stage.objects.end());
    goatup2::EditorDocument editor;
    editor.open(stage);
    editor.sampled = true;
    editor.sampledTile = terrain;
    REQUIRE(editor.paint(2, 2));
    editor.object = pickup;
    editor.variant = 0;
    REQUIRE(editor.place({.2, .1}));
    neon::DarwinRandom random(1);
    REQUIRE(editor.commit(random, error));
    REQUIRE(goatup2::replaceEditedStage(original, 0, editor.serialized(), edited, error));
    REQUIRE(goatup2::readBank(edited, bank, error));
    REQUIRE(bank.stages[0].cells[2 * 100 + 2] == terrain);
    REQUIRE(std::count_if(bank.stages[0].objects.begin(), bank.stages[0].objects.end(),
                          [pickup](const auto &object) { return object.type == pickup; }) == 1);
    const auto directory = goatUp2EditedBank(app).parent_path();
    std::filesystem::create_directories(directory);
    REQUIRE(goatup2::BankStorage(directory).saveEdited(1, edited, error));
    REQUIRE(readGoatUp2EditedBank(app) == edited);
    return edited;
}
#endif

void advanceSuspendedRun(App &app) {
    PadState pad{};
    pad.connected = true;
    for (int tick = 0; tick < 96; ++tick) {
        pad.lx = tick == 0 || tick >= 70 ? 0.f : tick < 35 ? 0.65f : -0.45f;
        pad.buttons = tick >= 8 && tick < 24 ? PAD_A : 0;
        pad.pressed = tick == 8 ? PAD_A : 0;
        app.core->pads(&pad, 1);
        app.display.beginFrame();
        app.core->frame(1. / 60);
    }
}

void persistentRun(App &app, const std::string &id, const std::string &phase) {
    const SuspendSlots slots(app.savesRoot);
    if (phase == "--write-suspend") {
        REQUIRE(!slots.exists(id));
#ifdef MINO_CORE_GOATUP2
        if (id == "goatup2")
            REQUIRE(slots.save(id + "-bank", createGoatUp2EditedBank(app)));
#endif
        REQUIRE(startGame(app, id));
        toggleGameMenu(app);
        REQUIRE(app.gameMenu.selected() == InGameMenu::Action::Resume);
        app.gameMenu.move(-1);
        REQUIRE(app.gameMenu.selected() == InGameMenu::Action::Exit);
        REQUIRE(app.gameMenu.touch(.5, .292, 1280, 720) == InGameMenu::Action::Resume);
        gameMenuAction(app, app.gameMenu.selected());
        REQUIRE(!inGameMenu(app));

        if (id != "gridrunner-classic") {
            app.display.beginFrame();
            app.core->frame(0);
            SDL_Delay(1020);
            const int titleTicks = id == "gridrunner" ? 75 : id == "minos" ? 55 : 22;
            for (int tick = 0; tick < titleTicks; ++tick) {
                app.display.beginFrame();
                app.core->frame(1. / 60);
            }
        }

        PadState pad{};
        pad.connected = true;
        app.core->pads(&pad, 1);
        pad.buttons = PAD_A;
        pad.pressed = PAD_A;
        app.core->pads(&pad, 1);
        if (id == "superoxwars") {
            app.display.beginFrame();
            app.core->frame(1. / 60);
        }
        if (id == "deflex" || id == "superoxwars") {
            REQUIRE(!app.core->canSuspendRun()); // level selector
            pad.buttons = pad.pressed = 0;
            app.core->pads(&pad, 1);
            pad.buttons = pad.pressed = PAD_A;
            app.core->pads(&pad, 1);
        }
        if (id == "gridrunner") {
            for (int tick = 0; tick < 65; ++tick) {
                app.display.beginFrame();
                app.core->frame(1. / 60);
                pad.buttons = pad.pressed = 0;
                app.core->pads(&pad, 1);
            }
            REQUIRE(!app.core->canSuspendRun());
            pad.buttons = pad.pressed = PAD_A;
            app.core->pads(&pad, 1);
            app.display.beginFrame();
            app.core->frame(1. / 60);
            pad.buttons = pad.pressed = 0;
            app.core->pads(&pad, 1);
        }
        if (id == "minorescue" || id == "minotron") {
            // Advance the title, choose Play, and confirm the start screen.
            for (int page = 0; page < 8 && !app.core->canSuspendRun(); ++page) {
                if (page != 0) {
                    pad.buttons = pad.pressed = PAD_A;
                    app.core->pads(&pad, 1);
                }
                const int settle = id == "minotron" ? 70 : 12;
                for (int tick = 0; tick < settle && !app.core->canSuspendRun(); ++tick) {
                    app.display.beginFrame();
                    app.core->frame(1. / 60);
                    pad.buttons = pad.pressed = 0;
                    app.core->pads(&pad, 1);
                }
            }
            REQUIRE(app.core->canSuspendRun());
        }
        if (id == "minos") {
            // Title -> ship/cavern selection -> cavern announcement -> flight.
            for (int page = 0; page < 3; ++page) {
                if (page != 0) {
                    pad.buttons = pad.pressed = PAD_A;
                    app.core->pads(&pad, 1);
                }
                for (int tick = 0; tick < 10; ++tick) {
                    app.display.beginFrame();
                    app.core->frame(1. / 60);
                    pad.buttons = pad.pressed = 0;
                    app.core->pads(&pad, 1);
                }
                if (app.core->canSuspendRun() != (page == 2))
                    throw std::runtime_error("Minos changed suspend availability at menu step " +
                                             std::to_string(page));
            }
        }
        if (id == "goatup2") {
            // Title -> bank picker -> edited bank preview -> active stage.
            for (int page = 0; page < 3; ++page) {
                if (page == 1) {
                    const auto surface = app.display.surface();
                    const float x = 38.5f / 42 * surface.width;
                    const float y = 20.5f / 46 * surface.height;
                    app.core->touch({neon::input::TouchPhase::Down, 1, x, y});
                    app.core->touch({neon::input::TouchPhase::Up, 1, x, y});
                } else if (page == 2) {
                    pad.buttons = pad.pressed = PAD_A;
                    app.core->pads(&pad, 1);
                }
                for (int tick = 0; tick < 3; ++tick) {
                    app.display.beginFrame();
                    app.core->frame(1. / 60);
                    pad.buttons = pad.pressed = 0;
                    app.core->pads(&pad, 1);
                }
                REQUIRE(app.core->canSuspendRun() == (page == 2));
            }
        }
        const bool shortRun = id == "minos" || id == "minorescue" || id == "minotron";
        const int ticks = shortRun ? 35 : id == "deflex" ? 85 : 155;
        for (int tick = 0; tick < ticks; ++tick) {
            if (id == "goatup") {
                pad.pressed = 0;
                app.core->pads(&pad, 1);
            }
            app.display.beginFrame();
            app.core->frame(1. / 60);
        }
        REQUIRE(app.core->canSuspendRun());
#ifdef MINO_CORE_GOATUP2
        if (id == "goatup2") {
            const auto state = app.core->widgetPresentationState();
            const auto objects = std::get<int64_t>(state.values.at("objectsTotal"));
            if (objects != 1)
                throw std::runtime_error("Edited GoatUp 2 stage expected one pickup, got " +
                                         std::to_string(objects));
        }
#endif
        if (id == "deflex" || id == "fiveaday" || id == "superoxwars" || id == "goatup2" || id == "minos") {
            REQUIRE(app.core->back() && !app.core->canSuspendRun()); // native pause menu
            REQUIRE(app.core->back() && app.core->canSuspendRun());
        }
        toggleGameMenu(app);
        app.gameMenu.move(-1);
        REQUIRE(app.gameMenu.selected() == InGameMenu::Action::Exit);
        app.gameMenu.move(-1);
        REQUIRE(app.gameMenu.selected() == InGameMenu::Action::Suspend);
        int width = 0, height = 0;
        SDL_GetWindowSizeInPixels(app.window, &width, &height);
        app.display.present();
        REQUIRE(app.gameMenu.draw(width, height));
        REQUIRE(glGetError() == GL_NO_ERROR);
        const auto tapRow = [&](int row) {
            const double scale = std::min(width, height) / 1000.;
            const double y = .5 + (row - 2) * 104 * scale / height;
            return app.gameMenu.touch(.5, y, width, height);
        };
        REQUIRE(tapRow(0) == InGameMenu::Action::Resume);
        REQUIRE(tapRow(1) == InGameMenu::Action::Display);
        REQUIRE(tapRow(2) == InGameMenu::Action::Control);
        REQUIRE(tapRow(4) == InGameMenu::Action::Exit);
        REQUIRE(tapRow(3) == InGameMenu::Action::Suspend);

        // A write failure must leave the run and the previous slot usable.
        REQUIRE(slots.save(id, {42}));
        const auto temporary = std::filesystem::path(app.savesRoot) / "suspended-runs" /
                               (id + ".run.tmp");
        REQUIRE(std::filesystem::create_directory(temporary));
        std::ofstream(temporary / "blocker").put('x');
        SuspendSlots::State beforeFailure, afterFailure;
        REQUIRE(app.core->captureSuspendedRun(beforeFailure));
        gameMenuAction(app, app.gameMenu.selected());
        REQUIRE(!app.returnRequested && app.core->captureSuspendedRun(afterFailure));
        REQUIRE(beforeFailure == afterFailure);
        REQUIRE(slots.restore(id, [](const auto &state) {
            REQUIRE(state == SuspendSlots::State{42});
            return false;
        }) == SuspendSlots::RestoreResult::Rejected);
        REQUIRE(std::filesystem::remove(temporary / "blocker"));
        REQUIRE(std::filesystem::remove(temporary));

        gameMenuAction(app, app.gameMenu.selected());
        REQUIRE(app.returnRequested && slots.exists(id));
        REQUIRE(slots.save(id + "-expected", beforeFailure));
        if (id == "goatup2" || id == "minos" || id == "minorescue" || id == "gridrunner" ||
            id == "minotron") {
            advanceSuspendedRun(app);
            SuspendSlots::State continued;
            REQUIRE(app.core->captureSuspendedRun(continued) && continued != beforeFailure);
            REQUIRE(slots.save(id + "-continued", continued));
        }
        showLauncher(app);
    } else {
        REQUIRE(slots.exists(id));
#ifdef MINO_CORE_GOATUP2
        if (id == "goatup2") {
            const auto originalBank = readGoatUp2EditedBank(app);
            const auto newerBank = createGoatUp2EditedBank(app, 0x30002);
            REQUIRE(newerBank != originalBank);
            REQUIRE(!startGame(app, id, false, {}, RunLaunch::Resume));
            REQUIRE(slots.exists(id) && readGoatUp2EditedBank(app) == newerBank);
            std::string error;
            goatup2::BankStorage storage(goatUp2EditedBank(app).parent_path());
            REQUIRE(storage.saveEdited(1, originalBank, error));
        }
#endif
        app.launcher.setSuspendedRunLookup([&](const auto &game) { return slots.exists(game); });
        app.launcher.returnHome(false);
        app.launcher.selectGame(id == "gridrunner-classic" ? "gridrunner" : id);
        app.launcher.key(0, 0, true, false);
        if (id == "gridrunner-classic" || id == "gridrunner") {
            for (int i = 0; i < 90; ++i) {
                app.display.beginFrame();
                app.launcher.frame(1. / 60);
            }
            if (id == "gridrunner-classic")
                app.launcher.key(0, 1, false, false);
            app.launcher.key(0, 0, true, false);
        }
        REQUIRE(app.launcher.takeRequest().action == Launcher::Action::None);
        app.launcher.key(0, 0, true, false);
        const auto request = app.launcher.takeRequest();
        REQUIRE(request.action == Launcher::Action::ResumeRun && request.gameId == id);
        REQUIRE(startGame(app, id, false, {}, RunLaunch::Resume));
        REQUIRE(app.core->canSuspendRun() && !slots.exists(id));
        SuspendSlots::State restored, afterRedraw;
        REQUIRE(app.core->captureSuspendedRun(restored));
        REQUIRE(slots.restore(id + "-expected", [&](const auto &expected) {
            REQUIRE(restored == expected);
            return true;
        }) == SuspendSlots::RestoreResult::Restored);
        app.display.beginFrame();
        app.core->frame(0);
        REQUIRE(app.core->captureSuspendedRun(afterRedraw) && restored == afterRedraw);
        if (id == "goatup2" || id == "minos" || id == "minorescue" || id == "gridrunner" ||
            id == "minotron") {
            advanceSuspendedRun(app);
            REQUIRE(app.core->captureSuspendedRun(afterRedraw) && restored != afterRedraw);
            REQUIRE(slots.restore(id + "-continued", [&](const auto &expected) {
                const auto mismatch = std::mismatch(afterRedraw.begin(), afterRedraw.end(),
                                                    expected.begin(), expected.end());
                if (mismatch.first != afterRedraw.end() || mismatch.second != expected.end())
                    throw std::runtime_error("Resume replay diverged at snapshot byte " +
                                             std::to_string(mismatch.first - afterRedraw.begin()));
                return true;
            }) == SuspendSlots::RestoreResult::Restored);
        } else {
            app.display.beginFrame();
            app.core->frame(1. / 60);
            REQUIRE(app.core->captureSuspendedRun(afterRedraw) && restored != afterRedraw);
        }
        if (id == "gridrunner-classic") {
            showLauncher(app, false);
            REQUIRE(slots.save(id, {42}) && slots.save("gridrunner", {17}));
            REQUIRE(app.launcher.offerSuspendedGame(id));
            app.launcher.key(0, 0, false, true);
            REQUIRE(slots.exists(id) && app.launcher.takeRequest().action == Launcher::Action::None);
            REQUIRE(app.launcher.offerSuspendedGame(id));
            app.display.beginFrame();
            app.launcher.frame(1. / 60);
            const auto surface = app.display.surface();
            const float scale = std::min(surface.width, surface.height) / 1000.f;
            const float centerX = surface.width * .5f;
            const float centerY = surface.height * .5f;
            REQUIRE(InGameMenu::resumeChoiceAt(centerX, centerY - 8 * scale,
                                               surface.width, surface.height) == 0);
            REQUIRE(InGameMenu::resumeChoiceAt(centerX, centerY + 44 * scale,
                                               surface.width, surface.height) == -1);
            const float newGameY = centerY + 96 * scale;
            app.launcher.touch({neon::input::TouchPhase::Down, 83, centerX, newGameY});
            app.launcher.touch({neon::input::TouchPhase::Up, 83, centerX, newGameY});
            const auto startNew = app.launcher.takeRequest();
            REQUIRE(startNew.action == Launcher::Action::StartNewRun && startNew.gameId == id);
            REQUIRE(slots.exists(id));
            REQUIRE(startGame(app, id, false, {}, RunLaunch::StartNew));
            REQUIRE(!app.core->canSuspendRun() && !slots.exists(id));
            REQUIRE(!app.launcher.offerSuspendedGame(id) && slots.exists("gridrunner"));
        }
        app.launcher.setSuspendedRunLookup({});
        stopGame(app);
#ifdef MINO_CORE_GOATUP2
        if (id == "goatup2") {
            const auto bank = readGoatUp2EditedBank(app);
            REQUIRE(slots.restore(id + "-bank", [&](const auto &expected) {
                REQUIRE(bank == expected);
                return true;
            }) == SuspendSlots::RestoreResult::Restored);
        }
#endif
        REQUIRE(!slots.exists(id));
    }
}
#endif

int main(int argc, char **argv) {
    try {
        REQUIRE(argc >= 3);
        const std::string id = argv[1], out = argv[2];
        const bool lose = argc > 3 && std::string(argv[3]) == "--lose-context";
#ifndef MINO_STANDALONE_GAME
        const bool launchLoss = argc > 3 && std::string(argv[3]) == "--launch-loss";
        const bool launchControl = argc > 3 && std::string(argv[3]) == "--launch-control";
#endif
        const std::string neonMode = argc > 6 ? argv[6] : "";
        const bool forcedNeon = neonMode.rfind("--neon", 0) == 0;
        const bool forceHalf = neonMode.find("30") != std::string::npos;
        const bool portraitTest = neonMode.find("portrait") != std::string::npos;
        const double frameElapsed = neonMode.find("slow") != std::string::npos ? 1. / 30 : 1. / 60;
        const bool wideTest = neonMode.find("wide") != std::string::npos;
        const int windowWidth = portraitTest ? 360 : wideTest ? 960 : 640;
        const int windowHeight = portraitTest ? 640 : wideTest ? 540 : 480;
        const bool es = argc > 4 && std::string(argv[4]) == "--gles";
        REQUIRE(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD));
        App app;
        app.host.app = &app;
        app.prefDir = out + "/";
        app.savesRoot = app.prefDir + "saves/";
        std::filesystem::create_directories(app.savesRoot);
        app.host.achievementPath = app.prefDir + "achievements.txt";
#ifndef MINO_STANDALONE_GAME
        app.settings.load(app.prefDir + "settings.ini");
        if (argc > 5) {
            const std::string mode = argv[5];
            if (mode == "--crt" || mode == "--crt2")
                app.settings.set("global", "screen_mode", mode == "--crt2" ? "crt2" : "crt");
        }
#ifdef MINO_LIVE_BEZELS
        if (id == "goatup" || forcedNeon)
            app.settings.set(id, "backdrop", "neon");
        if (forcedNeon)
            app.settings.set(id, "neon_quality", "lq");
#endif
        app.core = &app.launcher;
        app.gameId = "launcher";
#else
        REQUIRE(findCore(id));
        app.core = findCore(id)->create();
        app.gameId = id;
#endif
        app.window = SDL_CreateWindow("Application resume checks", windowWidth, windowHeight,
                                      SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
        REQUIRE(app.window);
        REQUIRE(createContext(app, es));
        REQUIRE(app.display.init(app.glES));
#ifndef MINO_NO_PRESENTATION_FILTERS
        {
            DisplaySettings settings;
            settings.backdrop = Backdrop::Neon;
            settings.backdropColour = 0xff00ff;
            settings.aspect = AspectMode::Original;
            int width = 0, height = 0;
            SDL_GetWindowSizeInPixels(app.window, &width, &height);
            app.display.configure(width, height, {320, 480, 2.f / 3, 2.f / 3}, settings);
            app.display.backgroundPass(
                [](unsigned, int, int, int, int, int, int, int) { return false; });
            app.display.beginFrame();
            glClearColor(0, 0, 1, 1);
            glClear(GL_COLOR_BUFFER_BIT);
            app.display.present();
            unsigned char corner[4];
            glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, corner);
            REQUIRE(corner[0] == 0 && corner[1] == 0 && corner[2] == 0);
            settings.backdrop = Backdrop::Plasma;
            app.display.configure(width, height, {320, 480, 2.f / 3, 2.f / 3}, settings);
            app.display.present();
            std::vector<unsigned char> border(16 * height * 4);
            glReadPixels(0, 0, 16, height, GL_RGBA, GL_UNSIGNED_BYTE, border.data());
            bool lit = false;
            for (size_t n = 0; n < border.size(); n += 4)
                lit |= border[n] || border[n + 1] || border[n + 2];
            REQUIRE(lit);
            app.display.backgroundPass({});
            std::cout << "PASS: Neon unavailable stays black; explicit Plasma remains separate.\n";
        }
#endif

#ifdef MINO_STANDALONE_GAME
        REQUIRE(startGame(app, id));
        SDL_DestroyAudioStream(app.audio);
        app.audio = nullptr;
        SDL_Delay(1010);
#else
        app.launcher.setPaths(app.prefDir);
#ifdef MINO_COLLECTION_TITLE
        app.launcher.setVectorMenu(app.gameMenu);
#endif
        reconfigure(app, false);
        REQUIRE(app.launcher.init(app.host, app.display.surface()));
        app.coreReady = true;
#ifdef MINO_COLLECTION_TITLE
        if (argc > 3 &&
            (std::string(argv[3]) == "--write-suspend" || std::string(argv[3]) == "--restore-suspend")) {
            persistentRun(app, id, argv[3]);
            stopGame(app);
            app.gameMenu.release();
            app.launcher.shutdown();
            app.display.shutdown();
            SDL_GL_DestroyContext(app.gl);
            SDL_DestroyWindow(app.window);
            SDL_Quit();
            return 0;
        }
#endif
        if (id == "renderer") {
            retainedBindings(app, lose, es);
            app.launcher.shutdown();
            app.display.shutdown();
            SDL_GL_DestroyContext(app.gl);
            SDL_DestroyWindow(app.window);
            SDL_Quit();
            std::cout << "Selected target, retained program and disabled shader constants survived "
                         "recovery\n";
            return 0;
        }
#ifdef MINO_COLLECTION_TITLE
        if (id == "title") {
            REQUIRE(startCollectionTitle(app));
#ifdef MINO_LIVE_BEZELS
            if (app.titleSmokeTest) {
                for (int n = 0; n < 140; ++n)
                    observeNeonPerformance(app, {20, 33.3});
                REQUIRE(!app.titleSmokeTest && !app.settings.neonHighQuality("global"));
                app.settings.set("global", "neon_quality", "hq");
                for (int n = 0; n < 140; ++n)
                    observeNeonPerformance(app, {20, 33.3});
                REQUIRE(app.settings.neonHighQuality("global"));
                std::cout << "PASS: first desktop smoke selects LQ; explicit quality remains owned "
                             "by user.\n";
            }
#endif
        } else
#endif
            if (id != "launcher") {
            bool injected = false;
            const auto interrupt = [&](float) {
                if (!(launchLoss || launchControl) || injected)
                    return;
                injected = true;
                SDL_Event event{};
                event.type = SDL_EVENT_WILL_ENTER_BACKGROUND;
                lifecycleWatch(&app, &event);
                SDL_PushEvent(&event);
                if (launchLoss) {
                    auto old = app.gl;
                    REQUIRE(SDL_GL_MakeCurrent(app.window, nullptr));
                    REQUIRE(SDL_GL_DestroyContext(old));
                    REQUIRE(createContext(app, es));
                    app.gl = old;
                }
            };
            REQUIRE(startGame(app, id, launchLoss || launchControl, interrupt));
            if (launchLoss || launchControl)
                REQUIRE(injected);
            REQUIRE(synchronizeGraphics(app));
            setPaused(app, false);
            SDL_DestroyAudioStream(app.audio);
            app.audio = nullptr;
            SDL_Delay(1010);
        }
#endif
        std::ofstream trace(out + "/trace.tsv");
        uint32_t previous = 0;
        for (int frame = 0; frame < 400; ++frame) {
            if (frame == 200 || frame == 280) {
                auto *owner = app.core;
                SDL_Event event{};
                event.type = SDL_EVENT_WILL_ENTER_BACKGROUND;
                lifecycleWatch(&app, &event);
                REQUIRE(app.paused && app.graphicsCheckpointed);
                auto old = app.gl;
                REQUIRE(SDL_GL_MakeCurrent(app.window, nullptr));
                if (lose) {
                    REQUIRE(SDL_GL_DestroyContext(old));
                    REQUIRE(createContext(app, es));
                    app.gl = old;
                } else
                    REQUIRE(SDL_GL_MakeCurrent(app.window, old));
                event.type = lose ? SDL_EVENT_RENDER_DEVICE_RESET : SDL_EVENT_DID_ENTER_FOREGROUND;
                lifecycleWatch(&app, &event);
                REQUIRE(app.graphicsDirty);
                REQUIRE(synchronizeGraphics(app));
                setPaused(app, false);
                REQUIRE(app.core == owner && !app.paused && !app.graphicsCheckpointed && !app.quit);
            }
            uint32_t buttons = 0;
            if (id != "title" && (frame == 10 || frame == 40 || frame == 70))
                buttons = PAD_A;
            if (id == "goatup" && frame >= 71 && frame < 180)
                buttons = PAD_A;
            PadState pad{};
            pad.connected = true;
            pad.buttons = buttons;
            pad.pressed = buttons & ~previous;
            previous = buttons;
            if (frame > 90 && frame < 180) {
                pad.lx = .4f;
                pad.ly = -.3f;
            }
            app.core->pads(&pad, 1);
            app.display.beginFrame();
            app.core->frame(frameElapsed);
            std::array<float, 1470> audio{};
            app.core->mixAudio(audio.data(), 735);
            if (frame >= 190) {
                const auto &surface = app.display.surface();
                std::vector<uint8_t> pixels(size_t(surface.width) * surface.height * 4);
                glBindFramebuffer(GL_FRAMEBUFFER, surface.framebuffer);
                glReadPixels(0, 0, surface.width, surface.height, GL_RGBA, GL_UNSIGNED_BYTE,
                             pixels.data());
                trace << frame << '\t' << std::hex << hashBytes(pixels.data(), pixels.size())
                      << '\t' << hashBytes(audio.data(), sizeof audio);
            }
#ifdef MINO_LIVE_BEZELS
            if (id == "goatup" || forcedNeon) {
                app.bezel.update(id, app.core->presentationState(), frameElapsed, forcedNeon);
                if (forceHalf && frame >= 2 && app.bezel.cadenceDivisor() != 2) {
                    app.bezel.beginCadenceAssessment();
                    for (int n = 0; n < 40; ++n)
                        app.bezel.observeFrame(20, 33.3);
                    app.bezel.finishCadenceAssessment();
                    REQUIRE(app.bezel.cadenceDivisor() == 2);
                }
                REQUIRE(app.bezel.available());
                app.display.backgroundPass(
                    [&](unsigned f, int w, int h, int x, int y, int vw, int vh, int turns) {
                        return app.bezel.draw(f, w, h, x, y, vw, vh, turns, true);
                    });
            }
#endif
            app.display.present();
#ifdef MINO_LIVE_BEZELS
            if (id == "goatup" || forcedNeon)
                REQUIRE(app.bezel.available());
#endif

            REQUIRE(glGetError() == GL_NO_ERROR);
#ifdef MINO_LIVE_BEZELS
            if (id == "goatup" && frame == 210)
                REQUIRE(saveScreenshot(app, (out + "/live-bezel.png").c_str()));
#endif
            REQUIRE(!app.quit);
            if (frame >= 190) {
                std::vector<uint8_t> pixels(size_t(windowWidth) * windowHeight * 4);
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                glReadPixels(0, 0, windowWidth, windowHeight, GL_RGBA, GL_UNSIGNED_BYTE,
                             pixels.data());
                if (forcedNeon) {
                    const auto viewport = app.display.viewport();
                    size_t gameLit = 0, bezelLit = 0;
                    for (int y = 0; y < windowHeight; ++y)
                        for (int x = 0; x < windowWidth; ++x) {
                            size_t n = (size_t(y) * windowWidth + x) * 4;
                            bool lit = pixels[n] || pixels[n + 1] || pixels[n + 2];
                            if (x >= viewport.x && x < viewport.x + viewport.w &&
                                windowHeight - 1 - y >= viewport.y &&
                                windowHeight - 1 - y < viewport.y + viewport.h)
                                gameLit += lit;
                            else
                                bezelLit += lit;
                        }
                    if (gameLit <= 100 || bezelLit <= 100) {
                        std::cerr << "Visibility frame=" << frame << " game=" << gameLit
                                  << " bezel=" << bezelLit
                                  << " requested=" << app.display.liveBackgroundRequested()
                                  << " gameId=" << app.gameId
#ifndef MINO_STANDALONE_GAME
                                  << " backdrop="
                                  << app.settings.get(app.gameId, "backdrop", "missing")
#endif
                                  << " view=" << viewport.x << "," << viewport.y << ","
                                  << viewport.w << "," << viewport.h << "\n";
                        saveScreenshot(app, (out + "/visibility-failure.png").c_str());
                    }
                    REQUIRE(gameLit > 100);
                    const bool recovering =
                        (frame >= 200 && frame < 208) || (frame >= 280 && frame < 288);
                    if (!recovering)
                        REQUIRE(bezelLit > 100);
                    if (frame == 210)
                        REQUIRE(saveScreenshot(app, (out + "/forced-neon30.png").c_str()));
                }
                if (id == "title") {
                    size_t lit = 0;
                    for (size_t i = 0; i < pixels.size(); i += 4)
                        lit += pixels[i] || pixels[i + 1] || pixels[i + 2];
                    REQUIRE(lit > pixels.size() / 400);
                    REQUIRE(!app.returnRequested);
                }
                const auto view = app.display.viewport();
                uint64_t gameHash = 14695981039346656037ull;
                for (int y = view.y; y < view.y + view.h; ++y) {
                    size_t offset = (size_t(windowHeight - 1 - y) * windowWidth + view.x) * 4;
                    gameHash = hashBytes(pixels.data() + offset, size_t(view.w) * 4, gameHash);
                }
                trace << '\t' << hashBytes(pixels.data(), pixels.size()) << '\t' << gameHash
                      << std::dec << '\n';
            }
        }
        if (forcedNeon)
            std::cout
                << "PASS: selected bezel cadence kept game and bezel visible through graphics recovery.\n";
        stopGame(app);
#ifndef MINO_STANDALONE_GAME
        app.launcher.shutdown();
#endif
        app.display.shutdown();
        SDL_GL_DestroyContext(app.gl);
        SDL_DestroyWindow(app.window);
        SDL_Quit();
        std::cout << id << ": repeated "
                  << (lose ? "context replacement" : "context detach/reattach")
                  << " kept core owner and rendered successfully\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
