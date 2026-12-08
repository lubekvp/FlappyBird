#include "game.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>

namespace {

constexpr float kPi = 3.14159265358979323846f;

bool circleIntersectsRect(float cx, float cy, float r, float rx, float ry, float rw, float rh) {
    float closestX = std::clamp(cx, rx, rx + rw);
    float closestY = std::clamp(cy, ry, ry + rh);
    float dx = cx - closestX;
    float dy = cy - closestY;
    return (dx * dx + dy * dy) < (r * r);
}

int medalTierForScore(int score) {
    if (score >= 40) return 4; // Platinum
    if (score >= 30) return 3; // Gold
    if (score >= 20) return 2; // Silver
    if (score >= 10) return 1; // Bronze
    return 0;
}

} // namespace

FlappyGame::FlappyGame(audio::SoundEngine* sound)
    : sound_(sound),
      rng_(std::random_device{}()),
      birdSprites_(sprites::buildBirdSprites(birdColor_)) {
    loadHighScore();
    resetRound(false);
}

void FlappyGame::resetRound(bool alternateTheme) {
    if (alternateTheme) {
        // Subtle 35% chance to toggle day/night on new run, like the original
        std::uniform_int_distribution<int> d(0, 99);
        if (d(rng_) < 35) {
            nightMode_ = !nightMode_;
        }
    }
    state_ = GameState::Ready;
    paused_ = false;
    birdY_ = 228.0f;
    birdVel_ = 0.0f;
    birdAngle_ = 0.0f;
    wingTimer_ = 0.0f;
    wingFrame_ = 1;
    stateTimer_ = 0.0f;
    flashAlpha_ = 0.0f;
    shakeTimer_ = 0.0f;
    scorePopTimer_ = 0.0f;
    score_ = 0;
    displayedScore_ = 0.0f;
    isNewBest_ = false;
    pipes_.clear();
    particles_.clear();
}

void FlappyGame::spawnPipe(float x) {
    // Keep gap comfortably within sky bounds [62 .. kGroundY - 62 - kPipeGap]
    constexpr float kMinGapY = 62.0f;
    constexpr float kMaxGapY = static_cast<float>(kGroundY) - 62.0f - kPipeGap;
    std::uniform_real_distribution<float> dist(kMinGapY, kMaxGapY);

    float gapY = dist(rng_);
    // Avoid jarring extreme jumps from previous pipe
    if (!pipes_.empty()) {
        float prevY = pipes_.back().gapY;
        float maxDelta = 128.0f;
        gapY = std::clamp(gapY, std::max(kMinGapY, prevY - maxDelta), std::min(kMaxGapY, prevY + maxDelta));
    }
    pipes_.push_back(Pipe{x, gapY, false});
}

void FlappyGame::onFlapInput() {
    if (paused_) {
        paused_ = false;
        return;
    }

    if (state_ == GameState::Ready) {
        state_ = GameState::Playing;
        stateTimer_ = 0.0f;
        birdVel_ = kFlapVelocity;
        birdAngle_ = -25.0f;
        wingFrame_ = 2;
        wingTimer_ = 0.0f;
        spawnPipe(static_cast<float>(kWidth) + 90.0f);
        spawnPipe(static_cast<float>(kWidth) + 90.0f + kPipeSpacing);
        spawnPipe(static_cast<float>(kWidth) + 90.0f + kPipeSpacing * 2.0f);
        spawnFeatherBurst(4, false);
        if (sound_) sound_->play(audio::Sfx::Flap);
    } else if (state_ == GameState::Playing) {
        birdVel_ = kFlapVelocity;
        birdAngle_ = -25.0f;
        wingFrame_ = 2;
        wingTimer_ = 0.0f;
        spawnFeatherBurst(3, false);
        if (sound_) sound_->play(audio::Sfx::Flap);
    } else if (state_ == GameState::GameOver && stateTimer_ > 0.45f) {
        if (sound_) sound_->play(audio::Sfx::Swoosh);
        resetRound(true);
    }
}

void FlappyGame::onRestartInput() {
    if (state_ == GameState::GameOver || state_ == GameState::Dying || state_ == GameState::Playing) {
        if (sound_) sound_->play(audio::Sfx::Swoosh);
        resetRound(true);
    }
}

void FlappyGame::togglePause() {
    if (state_ == GameState::Playing) {
        paused_ = !paused_;
    }
}

void FlappyGame::toggleTheme() {
    nightMode_ = !nightMode_;
}

void FlappyGame::cycleBirdColor() {
    birdColor_ = (birdColor_ + 1) % 3;
    birdSprites_ = sprites::buildBirdSprites(birdColor_);
}

void FlappyGame::toggleMute() {
    if (sound_) sound_->toggleMute();
}

void FlappyGame::triggerHit(bool hitPipe) {
    state_ = GameState::Dying;
    stateTimer_ = 0.0f;
    flashAlpha_ = 0.85f;
    shakeTimer_ = 0.22f;
    birdVel_ = hitPipe ? -140.0f : 0.0f;
    spawnFeatherBurst(14, true);

    if (score_ > bestScore_) {
        bestScore_ = score_;
        isNewBest_ = true;
        saveHighScore();
    }

    if (sound_) {
        sound_->play(audio::Sfx::Hit);
        if (hitPipe) {
            sound_->play(audio::Sfx::Die);
        }
    }
}

bool FlappyGame::checkCollisions() const {
    // Ground collision
    if (birdY_ + kBirdRadius >= static_cast<float>(kGroundY)) {
        return true;
    }

    // Pipe collisions (body + cap overhang)
    for (const auto& pipe : pipes_) {
        float topPipeBottom = pipe.gapY;
        float botPipeTop = pipe.gapY + kPipeGap;

        // Extend top pipe infinitely upward so player cannot fly over it
        if (circleIntersectsRect(kBirdX, birdY_, kBirdRadius,
                                 pipe.x - 1.0f, -1000.0f, kPipeWidth + 2.0f, topPipeBottom + 1000.0f)) {
            return true;
        }
        // Lower pipe down to ground
        if (circleIntersectsRect(kBirdX, birdY_, kBirdRadius,
                                 pipe.x - 1.0f, botPipeTop, kPipeWidth + 2.0f,
                                 static_cast<float>(kGroundY) - botPipeTop)) {
            return true;
        }
    }
    return false;
}

void FlappyGame::spawnFeatherBurst(int count, bool bigBurst) {
    const auto pal = sprites::getBirdPalette(birdColor_);
    std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * kPi);
    std::uniform_real_distribution<float> speedDist(bigBurst ? 45.0f : 18.0f, bigBurst ? 165.0f : 65.0f);
    std::uniform_real_distribution<float> lifeDist(0.28f, bigBurst ? 0.65f : 0.42f);

    for (int i = 0; i < count; ++i) {
        float ang = bigBurst ? angleDist(rng_) : (kPi * 0.7f + (angleDist(rng_) - kPi) * 0.35f);
        float spd = speedDist(rng_);
        Particle p;
        p.x = kBirdX - (bigBurst ? 0.0f : 8.0f);
        p.y = birdY_ + (bigBurst ? 0.0f : 2.0f);
        p.vx = std::cos(ang) * spd - (bigBurst ? 0.0f : 25.0f);
        p.vy = std::sin(ang) * spd - (bigBurst ? 45.0f : 0.0f);
        p.maxLife = lifeDist(rng_);
        p.life = p.maxLife;
        p.color = (i % 3 == 0) ? pal.wingLight : ((i % 3 == 1) ? pal.body : pal.highlight);
        p.size = bigBurst ? ((i % 2 == 0) ? 3 : 2) : 2;
        particles_.push_back(p);
    }
}

void FlappyGame::updateParticles(float dt) {
    for (auto& p : particles_) {
        p.life -= dt;
        p.vy += 260.0f * dt;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
    }
    particles_.erase(
        std::remove_if(particles_.begin(), particles_.end(), [](const Particle& p) { return p.life <= 0.0f; }),
        particles_.end());
}

void FlappyGame::update(float dt) {
    dt = std::clamp(dt, 0.0f, 0.05f);
    if (paused_) return;

    time_ += dt;
    stateTimer_ += dt;
    if (flashAlpha_ > 0.0f) {
        flashAlpha_ = std::max(0.0f, flashAlpha_ - dt * 3.8f);
    }
    if (shakeTimer_ > 0.0f) {
        shakeTimer_ = std::max(0.0f, shakeTimer_ - dt);
    }
    if (scorePopTimer_ > 0.0f) {
        scorePopTimer_ = std::max(0.0f, scorePopTimer_ - dt);
    }

    updateParticles(dt);

    if (state_ == GameState::Ready) {
        scrollDist_ += kScrollSpeed * dt;
        birdY_ = 228.0f + std::sin(time_ * 6.0f) * 7.5f;
        birdAngle_ = 0.0f;
        wingTimer_ += dt;
        if (wingTimer_ >= 0.12f) {
            wingTimer_ = 0.0f;
            wingFrame_ = (wingFrame_ + 1) % 3;
        }
        return;
    }

    if (state_ == GameState::Playing) {
        scrollDist_ += kScrollSpeed * dt;

        // Wing animation: rapid while rising/gliding, fixed mid when nose-diving
        if (birdAngle_ < 55.0f) {
            wingTimer_ += dt;
            float interval = (birdVel_ < 0.0f) ? 0.075f : 0.12f;
            if (wingTimer_ >= interval) {
                wingTimer_ = 0.0f;
                wingFrame_ = (wingFrame_ + 1) % 3;
            }
        } else {
            wingFrame_ = 1;
        }

        // Bird physics
        birdVel_ = std::min(kMaxFallSpeed, birdVel_ + kGravity * dt);
        birdY_ += birdVel_ * dt;
        if (birdY_ < 12.0f) {
            birdY_ = 12.0f;
            if (birdVel_ < 0.0f) birdVel_ = 0.0f;
        }

        // Authentic Flappy Bird pitch curve: stays pitched up while rising, then noses down cleanly
        if (birdVel_ < 90.0f) {
            birdAngle_ = std::max(-25.0f, birdAngle_ - 280.0f * dt);
        } else {
            float target = std::clamp((birdVel_ - 90.0f) * 0.36f, -25.0f, 90.0f);
            birdAngle_ += (target - birdAngle_) * std::min(1.0f, dt * 11.0f);
        }

        // Move pipes & check scoring
        for (auto& pipe : pipes_) {
            pipe.x -= kScrollSpeed * dt;
            if (!pipe.scored && (pipe.x + kPipeWidth * 0.5f) < kBirdX) {
                pipe.scored = true;
                score_ += 1;
                scorePopTimer_ = 0.16f;
                if (sound_) sound_->play(audio::Sfx::Point);
            }
        }

        // Recycle off-screen pipes
        while (!pipes_.empty() && pipes_.front().x + kPipeWidth + 10.0f < 0.0f) {
            pipes_.erase(pipes_.begin());
        }
        if (pipes_.empty() || pipes_.back().x < static_cast<float>(kWidth) + 20.0f) {
            float nextX = pipes_.empty() ? (static_cast<float>(kWidth) + 80.0f) : (pipes_.back().x + kPipeSpacing);
            spawnPipe(nextX);
        }

        // Check collisions
        if (checkCollisions()) {
            bool hitGroundOnly = (birdY_ + kBirdRadius >= static_cast<float>(kGroundY));
            triggerHit(!hitGroundOnly);
            if (hitGroundOnly) {
                birdY_ = static_cast<float>(kGroundY) - kBirdRadius;
                state_ = GameState::GameOver;
                stateTimer_ = 0.0f;
            }
        }
        return;
    }

    if (state_ == GameState::Dying) {
        birdVel_ = std::min(kMaxFallSpeed * 1.25f, birdVel_ + kGravity * 1.15f * dt);
        birdY_ += birdVel_ * dt;
        birdAngle_ = std::min(90.0f, birdAngle_ + 460.0f * dt);
        wingFrame_ = 1;

        if (birdY_ + kBirdRadius >= static_cast<float>(kGroundY)) {
            birdY_ = static_cast<float>(kGroundY) - kBirdRadius;
            birdAngle_ = 90.0f;
            state_ = GameState::GameOver;
            stateTimer_ = 0.0f;
        }
        return;
    }

    if (state_ == GameState::GameOver) {
        // Count up displayed score smoothly on scoreboard
        if (displayedScore_ < static_cast<float>(score_)) {
            float rate = std::max(16.0f, static_cast<float>(score_) * 2.4f);
            displayedScore_ = std::min(static_cast<float>(score_), displayedScore_ + rate * dt);
        }
    }
}

void FlappyGame::render(gfx::Canvas& canvas) const {
    int shakeX = 0;
    int shakeY = 0;
    if (shakeTimer_ > 0.0f) {
        float intensity = (shakeTimer_ / 0.22f) * 5.0f;
        shakeX = static_cast<int>(std::sin(time_ * 95.0f) * intensity);
        shakeY = static_cast<int>(std::cos(time_ * 110.0f) * intensity);
    }

    // 1. Background
    sprites::drawBackground(canvas, scrollDist_, nightMode_, kGroundY);

    // 2. Pipes
    for (const auto& pipe : pipes_) {
        sprites::drawPipe(canvas,
                          static_cast<int>(std::round(pipe.x)) + shakeX,
                          static_cast<int>(std::round(pipe.gapY)) + shakeY,
                          static_cast<int>(kPipeGap),
                          kGroundY);
    }

    // 3. Scrolling Ground (drawn over pipe bottoms for crisp seam)
    sprites::drawGround(canvas, scrollDist_, kGroundY + shakeY);

    // 4. Feather particles
    for (const auto& p : particles_) {
        uint8_t a = static_cast<uint8_t>(std::clamp(p.life / p.maxLife, 0.0f, 1.0f) * 255.0f);
        uint32_t col = (p.color & 0x00FFFFFFu) | (static_cast<uint32_t>(a) << 24);
        canvas.fillRect(static_cast<int>(p.x) + shakeX, static_cast<int>(p.y) + shakeY, p.size, p.size, col);
    }

    // 5. Bird (2x pixel art = 34x24)
    canvas.drawSpriteRotated(birdSprites_[static_cast<size_t>(wingFrame_)],
                             kBirdX + static_cast<float>(shakeX),
                             birdY_ + static_cast<float>(shakeY),
                             birdAngle_,
                             2.0f);

    // 6. State-specific UI overlays
    const uint32_t kOutline = gfx::rgb(52, 42, 38);
    const uint32_t kWhite   = gfx::rgb(255, 255, 255);

    if (state_ == GameState::Ready) {
        // Title Banner: "FLAPPY BIRD"
        int bob = static_cast<int>(std::round(std::sin(time_ * 4.0f) * 3.0f));
        canvas.drawTextCenteredOutlined("FLAPPY", kWidth / 2, 54 + bob, 4, gfx::rgb(255, 242, 92), kOutline, 2);
        canvas.drawTextCenteredOutlined("BIRD", kWidth / 2, 90 + bob, 4, gfx::rgb(138, 224, 72), kOutline, 2);

        // "GET READY!"
        canvas.drawTextCenteredOutlined("GET READY!", kWidth / 2, 152, 2, gfx::rgb(255, 255, 255), kOutline, 1);

        // Tap / Spacebar prompt pill
        int pillW = 148;
        int pillH = 26;
        int pillX = (kWidth - pillW) / 2;
        int pillY = 278;
        canvas.fillRoundedRect(pillX, pillY + 2, pillW, pillH, 6, gfx::rgba(40, 32, 28, 160));
        canvas.fillRoundedRect(pillX, pillY, pillW, pillH, 6, gfx::rgb(246, 134, 48));
        canvas.drawRect(pillX + 1, pillY + 1, pillW - 2, pillH - 2, gfx::rgb(255, 206, 128), 1);
        canvas.drawTextCenteredOutlined("SPACE OR CLICK", kWidth / 2, pillY + 9, 1, kWhite, kOutline, 1);

        // Best score hint if > 0
        if (bestScore_ > 0) {
            canvas.drawTextCenteredOutlined("BEST: " + std::to_string(bestScore_), kWidth / 2, 316, 2, gfx::rgb(255, 236, 148), kOutline, 1);
        }

        // Footer controls on dirt area
        canvas.drawTextCenteredOutlined("[C] BIRD  [T] SKY  [M] MUTE", kWidth / 2, 444, 1, gfx::rgb(255, 250, 232), kOutline, 1);
        canvas.drawTextCenteredOutlined("[P] PAUSE  [ESC] QUIT", kWidth / 2, 462, 1, gfx::rgb(255, 250, 232), kOutline, 1);
    } else if (state_ == GameState::Playing || state_ == GameState::Dying) {
        // Large centered arcade score at top
        std::string s = std::to_string(score_);
        int scoreY = 34 - static_cast<int>(scorePopTimer_ * 26.0f);
        canvas.drawTextCenteredOutlined(s, kWidth / 2, scoreY, 4, kWhite, kOutline, 2);

        if (paused_) {
            canvas.fillRect(0, 0, kWidth, kHeight, gfx::rgba(16, 22, 32, 135));
            canvas.drawTextCenteredOutlined("PAUSED", kWidth / 2, 196, 4, gfx::rgb(255, 232, 92), kOutline, 2);
            canvas.drawTextCenteredOutlined("PRESS P OR SPACE", kWidth / 2, 246, 2, kWhite, kOutline, 1);
        }
    } else if (state_ == GameState::GameOver) {
        // Slide-in animation
        float t = std::min(1.0f, stateTimer_ / 0.28f);
        float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
        int slideOffset = static_cast<int>((1.0f - ease) * 140.0f);

        // "GAME OVER" header
        canvas.drawTextCenteredOutlined("GAME OVER", kWidth / 2, 92 + slideOffset / 2, 3,
                                        gfx::rgb(252, 132, 56), kOutline, 2);

        // Classic tan scoreboard card
        int cardW = 228;
        int cardH = 118;
        int cardX = (kWidth - cardW) / 2;
        int cardY = 148 + slideOffset;

        // Drop shadow
        canvas.fillRoundedRect(cardX + 3, cardY + 5, cardW, cardH, 8, gfx::rgba(42, 32, 24, 150));
        // Outer dark border
        canvas.fillRoundedRect(cardX, cardY, cardW, cardH, 8, kOutline);
        // Inner cream board
        canvas.fillRoundedRect(cardX + 3, cardY + 3, cardW - 6, cardH - 6, 6, gfx::rgb(222, 214, 148));
        // Top highlight & bottom bevel
        canvas.fillRect(cardX + 8, cardY + 5, cardW - 16, 2, gfx::rgb(244, 238, 192));
        canvas.fillRect(cardX + 8, cardY + cardH - 7, cardW - 16, 2, gfx::rgb(194, 182, 118));

        // Left side: MEDAL label & medal disc
        const uint32_t kCardLabel = gfx::rgb(212, 98, 48);
        int medalLabelW = canvas.measureText("MEDAL", 1);
        canvas.drawTextRaw("MEDAL", cardX + 54 - medalLabelW / 2, cardY + 18, 1, kCardLabel);
        int tier = medalTierForScore(score_);
        sprites::drawMedal(canvas, cardX + 54, cardY + 62, tier, time_);
        if (tier > 0) {
            const char* tierNames[] = {"", "BRONZE", "SILVER", "GOLD", "PLATINUM"};
            int tnW = canvas.measureText(tierNames[tier], 1);
            canvas.drawTextRaw(tierNames[tier], cardX + 54 - tnW / 2, cardY + 93, 1, gfx::rgb(112, 86, 48));
        }

        // Right side: SCORE & BEST
        int rightX = cardX + cardW - 18;
        auto drawRightAligned = [&](const std::string& txt, int y, int scale, uint32_t fill, uint32_t outCol) {
            int w = canvas.measureText(txt, scale);
            canvas.drawTextOutlined(txt, rightX - w, y, scale, fill, outCol, 1);
        };

        int scoreLblW = canvas.measureText("SCORE", 1);
        canvas.drawTextRaw("SCORE", rightX - scoreLblW, cardY + 18, 1, kCardLabel);
        drawRightAligned(std::to_string(static_cast<int>(std::round(displayedScore_))), cardY + 32, 3, kWhite, kOutline);

        int bestLblW = canvas.measureText("BEST", 1);
        canvas.drawTextRaw("BEST", rightX - bestLblW, cardY + 66, 1, kCardLabel);
        if (isNewBest_) {
            int badgeX = rightX - bestLblW - 33;
            int badgeY = cardY + 64;
            canvas.fillRect(badgeX, badgeY, 27, 11, gfx::rgb(228, 52, 42));
            canvas.drawTextRaw("NEW", badgeX + 5, badgeY + 2, 1, kWhite);
        }
        drawRightAligned(std::to_string(bestScore_), cardY + 80, 3, kWhite, kOutline);

        // Play Again button
        if (stateTimer_ > 0.35f) {
            int btnW = 144;
            int btnH = 34;
            int btnX = (kWidth - btnW) / 2;
            int btnY = cardY + cardH + 22;
            canvas.fillRoundedRect(btnX, btnY + 3, btnW, btnH, 6, kOutline);
            canvas.fillRoundedRect(btnX, btnY, btnW, btnH, 6, gfx::rgb(115, 202, 54));
            canvas.drawRect(btnX + 2, btnY + 2, btnW - 4, btnH - 4, gfx::rgb(186, 244, 120), 2);
            canvas.drawTextCenteredOutlined("PLAY AGAIN", kWidth / 2, btnY + 11, 2, kWhite, kOutline, 1);
        }

        // Footer hint
        canvas.drawTextCenteredOutlined("[SPACE/CLICK] RETRY  [C] BIRD", kWidth / 2, 448, 1, gfx::rgb(255, 250, 232), kOutline, 1);
    }

    // Mute indicator badge
    if (sound_ && sound_->isMuted()) {
        canvas.fillRoundedRect(kWidth - 54, 10, 44, 15, 4, gfx::rgba(40, 32, 28, 165));
        canvas.drawTextRaw("MUTED", kWidth - 47, 14, 1, gfx::rgb(255, 210, 140));
    }

    // White impact flash overlay
    if (flashAlpha_ > 0.01f) {
        uint8_t a = static_cast<uint8_t>(std::clamp(flashAlpha_, 0.0f, 1.0f) * 255.0f);
        canvas.fillRect(0, 0, kWidth, kHeight, gfx::rgba(255, 255, 255, a));
    }
}

std::string FlappyGame::highScorePath() const {
    if (const char* home = std::getenv("HOME"); home && home[0] != '\0') {
        return std::string(home) + "/.flappy_bird_highscore";
    }
    return ".flappy_bird_highscore";
}

void FlappyGame::loadHighScore() {
    std::ifstream in(highScorePath());
    int val = 0;
    if (in >> val && val >= 0) {
        bestScore_ = val;
    }
}

void FlappyGame::saveHighScore() const {
    std::ofstream out(highScorePath());
    if (out) {
        out << bestScore_ << '\n';
    }
}

void FlappyGame::forceStateForPreview(GameState st, int previewScore, int previewBest, bool night) {
    nightMode_ = night;
    state_ = st;
    paused_ = false;
    score_ = previewScore;
    bestScore_ = std::max(previewBest, previewScore);
    displayedScore_ = static_cast<float>(previewScore);
    isNewBest_ = (previewScore > previewBest);
    stateTimer_ = 1.0f;
    flashAlpha_ = 0.0f;
    shakeTimer_ = 0.0f;
    pipes_.clear();
    if (st == GameState::Playing || st == GameState::GameOver) {
        pipes_.push_back(Pipe{132.0f, 142.0f, false});
        pipes_.push_back(Pipe{298.0f, 198.0f, false});
        birdY_ = (st == GameState::GameOver) ? (static_cast<float>(kGroundY) - kBirdRadius) : 186.0f;
        birdAngle_ = (st == GameState::GameOver) ? 90.0f : -16.0f;
        wingFrame_ = (st == GameState::GameOver) ? 1 : 2;
    } else {
        birdY_ = 228.0f;
        birdAngle_ = 0.0f;
        wingFrame_ = 1;
    }
}
