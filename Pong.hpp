// Pong.hpp : la balle rebondit ; 3 vies ; chaque rebond sur le paddle rapporte 1 point ; fin quand il n'y a plus de vie.
#pragma once
#include "Game.hpp"

class Pong : public Game {
public:
    virtual void tick() {
        if (isOver() || paused_) return;
        moveBall();
        if (ball_.y > paddle_.y) {               // balle passée sous le paddle : une vie en moins
            lives_--;
            if (lives_ <= 0) { outcome_ = LOST; return; }
            resetBall();
        }                                        // pas de victoire : on continue tant qu'il reste des vies
    }
    virtual void moveLeft()  { if (!isOver() && !paused_) { paddle_.x -= STEP * unit_; if (paddle_.x < 0) paddle_.x = 0; } }
    virtual void moveRight() { if (!isOver() && !paused_) { paddle_.x += STEP * unit_; if (paddle_.x > width_ - paddle_.w) paddle_.x = width_ - paddle_.w; } }
    virtual void drawEntities(IDisplay& d) {
        d.fillRect(paddle_.x, paddle_.y, paddle_.w, paddle_.h, paddle_.color);
        d.fillRect(ball_.x, ball_.y, ball_.w, ball_.h, ball_.color);
    }
    const Entity& ball() const { return ball_; }
    const Entity& paddle() const { return paddle_; }

protected:
    virtual void onStart() {
        paddle_.set((width_ - 60 * unit_) / 2, height_ - 30 * unit_, 60 * unit_, 8 * unit_, Color::Blue);
        resetBall();
    }

private:
    static const int STEP = 2;       // pixels par tick quand le joystick est maintenu
    Entity ball_, paddle_;
    int speedX_, speedY_;

    int top() const { return 25 * unit_; }
    void resetBall() {
        ball_.set(0, top() + 5, 8 * unit_, 8 * unit_, Color::White);
        speedX_ = unit_; speedY_ = unit_;
    }
    void moveBall() {
        if (ball_.x > width_ - ball_.w) speedX_ = -unit_;
        if (ball_.x < 0) speedX_ = unit_;
        if (ball_.y < top()) speedY_ = unit_;
        // le rebond ne compte que lorsque la balle descend vers le paddle
        if (ball_.collides(paddle_) && speedY_ > 0) { speedY_ = -unit_; score_++; }
        ball_.x += speedX_;
        ball_.y += speedY_;
    }
};
