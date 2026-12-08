#pragma once

#include "audio.hpp"
#include "canvas.hpp"
#include "sprites.hpp"
#include <array>
#include <random>
#include <string>
#include <vector>

enum class GameState {
    Ready,
    Playing,
    Dying,
    GameOver
};

struct Pipe {
    float x = 0.0f;
    float gapY = 160.0f; // top of vertical gap
    bool scored = false;
};

struct Particle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float life = 0.0f;
    float maxLife = 0.0f;
    uint32_t color = 0xFFFFFFFFu;
    int size = 2;
};

class FlappyGame {
public:
    static constexpr int kWidth = 288;
    static constexpr int kHeight = 512;
    static constexpr int kGroundY = 400;

    static constexpr float kBirdX = 76.0f;
    static constexpr float kBirdRadius = 9.5f;

    static constexpr float kGravity = 1120.0f;
    static constexpr float kFlapVelocity = -310.0f;
    static constexpr float kMaxFallSpeed = 460.0f;

    static constexpr float kPipeWidth = 52.0f;
    static constexpr float kPipeGap = 102.0f;
    static constexpr float kPipeSpacing = 166.0f;
    static constexpr float kScrollSpeed = 112.0f;

    explicit FlappyGame(audio::SoundEngine* sound = nullptr);

    void onFlapInput();
    void onRestartInput();
    void togglePause();
    void toggleTheme();
    void cycleBirdColor();
    void toggleMute();

    void update(float dt);
    void render(gfx::Canvas& canvas) const;

    // Accessors for testing / inspection
    GameState state() const { return state_; }
    int score() const { return score_; }
    int bestScore() const { return bestScore_; }
    bool isPaused() const { return paused_; }
    float birdY() const { return birdY_; }
    float birdVelocity() const { return birdVel_; }
    const std::vector<Pipe>& pipes() const { return pipes_; }

    // Helpers used for preview generation & unit tests
    void forceStateForPreview(GameState st, int previewScore, int previewBest, bool night);

private:
    audio::SoundEngine* sound_ = nullptr;
    std::mt19937 rng_;

    GameState state_ = GameState::Ready;
    bool paused_ = false;
    bool nightMode_ = false;
    int birdColor_ = 0;
    std::array<gfx::Sprite, 3> birdSprites_;

    float birdY_ = 225.0f;
    float birdVel_ = 0.0f;
    float birdAngle_ = 0.0f;
    float wingTimer_ = 0.0f;
    int wingFrame_ = 1;

    float scrollDist_ = 0.0f;
    float time_ = 0.0f;
    float stateTimer_ = 0.0f;

    float flashAlpha_ = 0.0f;
    float shakeTimer_ = 0.0f;
    float scorePopTimer_ = 0.0f;

    int score_ = 0;
    int bestScore_ = 0;
    bool isNewBest_ = false;
    float displayedScore_ = 0.0f;

    std::vector<Pipe> pipes_;
    std::vector<Particle> particles_;

    void resetRound(bool alternateTheme);
    void spawnPipe(float x);
    void triggerHit(bool hitPipe);
    bool checkCollisions() const;
    void spawnFeatherBurst(int count, bool bigBurst);
    void updateParticles(float dt);

    std::string highScorePath() const;
    void loadHighScore();
    void saveHighScore() const;
};
