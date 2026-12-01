// FlappyBird.hpp : un oiseau qui tombe, un saut à chaque appui sur le joystick, des tuyaux à franchir.
// 1 point par tuyau franchi. Toucher un tuyau ou le sol coûte une vie ; GAME OVER à 0 vie.
// Même structure que les autres jeux : un FlappyBird est un Game (héritage), tout se passe dans tick().
#pragma once
#include "Game.hpp"

class FlappyBird : public Game {
public:
    FlappyBird() : started_(false), lw_(400), lh_(240), y256_(0), vy_(0), nPipes_(0), prevGap_(100), rng_(88172645u) {}

    virtual void tick() {
        if (isOver() || paused_ || !started_) return;   // on attend le premier saut

        // l'oiseau : la gravité l'accélère vers le bas (positions en 1/256 de pixel)
        vy_ += GRAVITY;
        if (vy_ > MAX_FALL) vy_ = MAX_FALL;
        y256_ += vy_;
        if (y256_ < 0) { y256_ = 0; vy_ = 0; }          // le plafond arrête l'oiseau

        spawnPipe();
        int bx = birdX(), by = birdY();
        for (int i = 0; i < MAXP; i++) {
            Pipe& p = pipes_[i];
            if (!p.alive) continue;
            p.x -= SPEED;
            if (p.x + PIPE_W < 0) { p.alive = false; continue; }
            if (!p.passed && p.x + PIPE_W < bx) { p.passed = true; score_++; }
            // collision avec le tuyau du haut ou du bas
            if (overlap(bx, by, BIRD_W, BIRD_H, p.x, 0, PIPE_W, p.gapY) ||
                overlap(bx, by, BIRD_W, BIRD_H, p.x, p.gapY + GAP, PIPE_W, lh_)) {
                loseLife();
                return;
            }
        }
        if (by + BIRD_H >= lh_) loseLife();              // le sol
    }

    // le « tir » du joystick sert ici à sauter (le premier saut lance la manche)
    virtual void launchPlayerBullet() {
        if (isOver() || paused_) return;
        started_ = true;
        vy_ = -JUMP;
    }

    virtual void drawEntities(IDisplay& d) {
        for (int i = 0; i < MAXP; i++) {
            const Pipe& p = pipes_[i];
            if (!p.alive) continue;
            d.fillRect(p.x * unit_, 0, PIPE_W * unit_, p.gapY * unit_, Color::Green);
            d.fillRect(p.x * unit_, (p.gapY + GAP) * unit_, PIPE_W * unit_, (lh_ - p.gapY - GAP) * unit_, Color::Green);
        }
        d.fillRect(birdX() * unit_, birdY() * unit_, BIRD_W * unit_, BIRD_H * unit_, Color::Yellow);
        if (!started_ && !isOver() && !paused_)
            d.drawTextCentered(d.height() / 2 + 60, "Joystick : sauter", Color::Gray);
    }

    // pour les tests : position de l'oiseau et centre de l'ouverture du prochain tuyau
    int birdY() const { return y256_ >> 8; }
    int nextGapCenter() const {
        int best = -1, bestX = 1 << 30;
        for (int i = 0; i < MAXP; i++)
            if (pipes_[i].alive && pipes_[i].x + PIPE_W >= birdX() && pipes_[i].x < bestX) { best = i; bestX = pipes_[i].x; }
        return best < 0 ? lh_ / 2 : pipes_[best].gapY + GAP / 2;
    }
    int birdVy() const { return vy_; }

protected:
    virtual void onStart() { resetField(); }

private:
    static const int MAXP = 4;
    static const int PIPE_W = 36, GAP = 84;        // tuyau : largeur et hauteur de l'ouverture
    static const int BIRD_W = 20, BIRD_H = 16;
    static const int SPEED = 1;                    // défilement : pixels par tick
    static const int SPACING = 150;                // distance entre deux tuyaux
    static const int GRAVITY = 30;                 // en 1/256 de pixel par tick
    static const int JUMP = 640;
    static const int MAX_FALL = 900;

    struct Pipe { int x, gapY; bool passed, alive; };

    bool started_;
    int lw_, lh_;                                  // taille du terrain en unités de jeu (avant mise à l'échelle)
    int y256_, vy_;
    Pipe pipes_[MAXP];
    int nPipes_, prevGap_;
    uint32_t rng_;

    int birdX() const { return lw_ / 4; }
    static bool overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
        return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
    }
    int random(int n) { rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5; return (int)(rng_ % (uint32_t)n); }

    // remet l'oiseau au milieu, efface les tuyaux ; le score et les vies ne changent pas
    void resetField() {
        lw_ = width_ / unit_;
        lh_ = height_ / unit_;
        started_ = false;
        vy_ = 0;
        y256_ = (lh_ / 2) << 8;
        for (int i = 0; i < MAXP; i++) { pipes_[i].alive = false; pipes_[i].passed = false; }
        prevGap_ = lh_ / 2 - GAP / 2;
    }

    void loseLife() {
        if (--lives_ <= 0) { lives_ = 0; outcome_ = LOST; return; }
        resetField();
    }

    // un nouveau tuyau arrive à droite quand le dernier a parcouru la distance voulue
    void spawnPipe() {
        int lastX = -1000;
        for (int i = 0; i < MAXP; i++) if (pipes_[i].alive && pipes_[i].x > lastX) lastX = pipes_[i].x;
        if (lastX > lw_ - SPACING) return;
        for (int i = 0; i < MAXP; i++) {
            if (pipes_[i].alive) continue;
            int lo = 30, hi = lh_ - GAP - 30;               // l'ouverture reste dans le terrain
            int g = prevGap_ + random(121) - 60;            // pas plus de 60 d'écart avec le tuyau précédent
            if (g < lo) g = lo;
            if (g > hi) g = hi;
            pipes_[i].x = lw_;
            pipes_[i].gapY = g;
            pipes_[i].passed = false;
            pipes_[i].alive = true;
            prevGap_ = g;
            return;
        }
    }
};
