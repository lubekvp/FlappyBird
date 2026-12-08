#include "audio.hpp"
#include "canvas.hpp"
#include "game.hpp"
#include "sdl2_loader.hpp"

#include <cmath>
#include <cstring>
#include <iostream>
#include <string>

namespace {

int runSelfTests() {
    auto expect = [](bool cond, const char* msg) -> bool {
        if (!cond) {
            std::cerr << "[FAIL] " << msg << '\n';
            return false;
        }
        return true;
    };

    bool ok = true;

    // 1. Ready -> Playing on flap
    {
        FlappyGame game(nullptr);
        ok &= expect(game.state() == GameState::Ready, "Initial state should be Ready");
        game.onFlapInput();
        ok &= expect(game.state() == GameState::Playing, "Flap transitions Ready -> Playing");
        ok &= expect(game.birdVelocity() < 0.0f, "Flap sets upward velocity");
        ok &= expect(!game.pipes().empty(), "Playing spawns initial pipes");
    }

    // 2. Gravity accelerates downward and ground collision ends game
    {
        FlappyGame game(nullptr);
        game.onFlapInput();
        float startY = game.birdY();
        game.update(0.05f);
        ok &= expect(game.birdY() < startY, "Bird initially rises after flap");
        for (int i = 0; i < 120 && game.state() == GameState::Playing; ++i) {
            game.update(1.0f / 60.0f);
        }
        ok &= expect(game.state() == GameState::Dying || game.state() == GameState::GameOver,
                     "Falling without flapping hits ground or pipe");
    }

    // 3. Clearing a pipe increments score
    {
        FlappyGame game(nullptr);
        game.onFlapInput();
        int initialScore = game.score();
        // Autopilot: keep bird aimed at center of upcoming pipe gap
        for (int frame = 0; frame < 400 && game.state() == GameState::Playing; ++frame) {
            float targetY = 200.0f;
            for (const auto& p : game.pipes()) {
                if (p.x + FlappyGame::kPipeWidth > FlappyGame::kBirdX - 6.0f) {
                    targetY = p.gapY + FlappyGame::kPipeGap * 0.56f;
                    break;
                }
            }
            if (game.birdY() > targetY && game.birdVelocity() > -20.0f) {
                game.onFlapInput();
            }
            game.update(1.0f / 60.0f);
        }
        ok &= expect(game.score() > initialScore, "Autopilot clears at least one pipe and scores");
        std::cout << "[INFO] Autopilot survived and scored " << game.score() << " point(s)\n";
    }

    // 4. Pause freezes simulation
    {
        FlappyGame game(nullptr);
        game.onFlapInput();
        game.togglePause();
        float yBefore = game.birdY();
        game.update(0.05f);
        ok &= expect(game.isPaused(), "Game enters paused state");
        ok &= expect(std::abs(game.birdY() - yBefore) < 0.001f, "Paused game does not move bird");
    }

    // 5. Render sanity check
    {
        FlappyGame game(nullptr);
        gfx::Canvas canvas(FlappyGame::kWidth, FlappyGame::kHeight);
        game.render(canvas);
        ok &= expect(canvas.pixels.size() == static_cast<size_t>(FlappyGame::kWidth * FlappyGame::kHeight),
                     "Canvas pixel count matches logical resolution");
    }

    if (ok) {
        std::cout << "[PASS] All Flappy Bird self-tests passed!\n";
        return 0;
    }
    return 1;
}

int renderPreviewFrames(const std::string& outDir) {
    gfx::Canvas canvas(FlappyGame::kWidth, FlappyGame::kHeight);
    FlappyGame game(nullptr);

    game.forceStateForPreview(GameState::Ready, 0, 24, false);
    game.render(canvas);
    if (!canvas.savePPM(outDir + "/preview_ready.ppm")) return 1;

    game.forceStateForPreview(GameState::Playing, 12, 24, false);
    game.render(canvas);
    if (!canvas.savePPM(outDir + "/preview_playing_day.ppm")) return 1;

    game.cycleBirdColor();
    game.forceStateForPreview(GameState::Playing, 31, 31, true);
    game.render(canvas);
    if (!canvas.savePPM(outDir + "/preview_playing_night.ppm")) return 1;

    game.cycleBirdColor();
    game.forceStateForPreview(GameState::GameOver, 34, 24, false);
    game.render(canvas);
    if (!canvas.savePPM(outDir + "/preview_gameover.ppm")) return 1;

    std::cout << "Saved 4 preview frames into " << outDir << '\n';
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--test") == 0) {
            return runSelfTests();
        }
        if (std::strcmp(argv[i], "--preview") == 0 && i + 1 < argc) {
            return renderPreviewFrames(argv[i + 1]);
        }
    }

    sdl::Api api;
    std::string err;
    if (!api.load(err)) {
        std::cerr << "Error: " << err << '\n';
        return 1;
    }

    // Nearest-neighbor pixel-art scaling
    api.SetHint("SDL_RENDER_SCALE_QUALITY", "0");

    if (api.Init(sdl::INIT_VIDEO | sdl::INIT_AUDIO | sdl::INIT_EVENTS) != 0) {
        // Fallback to video-only if audio subsystem fails
        if (api.Init(sdl::INIT_VIDEO | sdl::INIT_EVENTS) != 0) {
            std::cerr << "SDL_Init failed: " << api.GetError() << '\n';
            return 1;
        }
    }

    constexpr int kWinW = 432; // 1.5x logical 288
    constexpr int kWinH = 768; // 1.5x logical 512

    sdl::Window* window = api.CreateWindow(
        "Flappy Bird",
        sdl::WINDOWPOS_CENTERED,
        sdl::WINDOWPOS_CENTERED,
        kWinW,
        kWinH,
        sdl::WINDOW_SHOWN | sdl::WINDOW_RESIZABLE
    );
    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << api.GetError() << '\n';
        api.Quit();
        return 1;
    }

    sdl::Renderer* renderer = api.CreateRenderer(
        window, -1, sdl::RENDERER_ACCELERATED | sdl::RENDERER_PRESENTVSYNC);
    if (!renderer) {
        renderer = api.CreateRenderer(window, -1, sdl::RENDERER_ACCELERATED);
    }
    if (!renderer) {
        renderer = api.CreateRenderer(window, -1, sdl::RENDERER_SOFTWARE);
    }
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer failed: " << api.GetError() << '\n';
        api.DestroyWindow(window);
        api.Quit();
        return 1;
    }

    api.RenderSetLogicalSize(renderer, FlappyGame::kWidth, FlappyGame::kHeight);

    sdl::Texture* texture = api.CreateTexture(
        renderer,
        sdl::PIXELFORMAT_ARGB8888,
        sdl::TEXTUREACCESS_STREAMING,
        FlappyGame::kWidth,
        FlappyGame::kHeight
    );
    if (!texture) {
        std::cerr << "SDL_CreateTexture failed: " << api.GetError() << '\n';
        api.DestroyRenderer(renderer);
        api.DestroyWindow(window);
        api.Quit();
        return 1;
    }

    audio::SoundEngine sound;
    sound.init(api); // Non-fatal if audio unavailable

    FlappyGame game(&sound);
    gfx::Canvas canvas(FlappyGame::kWidth, FlappyGame::kHeight);

    const uint64_t perfFreq = api.GetPerformanceFrequency();
    uint64_t lastTicks = api.GetPerformanceCounter();
    bool running = true;

    while (running) {
        sdl::Event ev{};
        while (api.PollEvent(&ev)) {
            if (ev.type == sdl::EVENT_QUIT) {
                running = false;
            } else if (ev.type == sdl::EVENT_KEYDOWN && ev.key.repeat == 0) {
                switch (ev.key.keysym.sym) {
                    case sdl::KEY_ESCAPE:
                        running = false;
                        break;
                    case sdl::KEY_SPACE:
                    case sdl::KEY_UP:
                    case sdl::KEY_W:
                    case sdl::KEY_RETURN:
                        game.onFlapInput();
                        break;
                    case sdl::KEY_R:
                        game.onRestartInput();
                        break;
                    case sdl::KEY_P:
                        game.togglePause();
                        break;
                    case sdl::KEY_T:
                        game.toggleTheme();
                        break;
                    case sdl::KEY_C:
                        game.cycleBirdColor();
                        break;
                    case sdl::KEY_M:
                        game.toggleMute();
                        break;
                    default:
                        break;
                }
            } else if (ev.type == sdl::EVENT_MOUSEBUTTONDOWN) {
                if (ev.button.button == sdl::BUTTON_LEFT) {
                    game.onFlapInput();
                }
            }
        }

        uint64_t now = api.GetPerformanceCounter();
        float dt = static_cast<float>(now - lastTicks) / static_cast<float>(perfFreq);
        lastTicks = now;

        game.update(dt);
        game.render(canvas);

        api.UpdateTexture(texture, nullptr, canvas.pixels.data(), FlappyGame::kWidth * static_cast<int>(sizeof(uint32_t)));
        api.SetRenderDrawColor(renderer, 18, 22, 28, 255);
        api.RenderClear(renderer);
        api.RenderCopy(renderer, texture, nullptr, nullptr);
        api.RenderPresent(renderer);

        // Cap frame rate slightly if VSync is unavailable
        uint64_t frameEnd = api.GetPerformanceCounter();
        double frameMs = static_cast<double>(frameEnd - now) * 1000.0 / static_cast<double>(perfFreq);
        if (frameMs < 15.0) {
            api.Delay(static_cast<uint32_t>(15.0 - frameMs));
        }
    }

    sound.shutdown();
    api.DestroyTexture(texture);
    api.DestroyRenderer(renderer);
    api.DestroyWindow(window);
    api.Quit();
    return 0;
}
