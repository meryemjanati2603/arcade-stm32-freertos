// SpaceInvaders.hpp : bloc d'ennemis, missiles, 3 vies. Pas de thread : tout est dans tick().
#pragma once
#include "Game.hpp"

class SpaceInvaders : public Game {
public:
    SpaceInvaders() : freeze_(0) {}

    virtual void tick() {
        if (isOver() || paused_) return;
        if (freeze_ > 0) { freeze_--; return; }    // courte pause après une vie perdue
        ticks_++;
        if (ticks_ % 2 == 0) moveEnemies();        // le bloc bouge toutes les 20 ms
        if (ticks_ % 50 == 0) launchEnemyBullets();// tirs ennemis toutes les 500 ms
        moveBullets();
        collisions();
    }
    virtual void moveLeft()  { if (!isOver() && !paused_) { player_.x -= STEP * unit_; if (player_.x < 0) player_.x = 0; } }
    virtual void moveRight() { if (!isOver() && !paused_) { player_.x += STEP * unit_; if (player_.x > width_ - player_.w) player_.x = width_ - player_.w; } }
    virtual void launchPlayerBullet() {
        if (isOver() || paused_ || freeze_ > 0) return;
        addBullet(player_.x + player_.w / 2, player_.y, -3 * unit_, Color::Green);
    }
    virtual void drawEntities(IDisplay& d) {
        d.fillRect(player_.x, player_.y, player_.w, player_.h, player_.color);
        for (int i = 0; i < ROWS * COLS; i++)
            if (enemies_[i].alive) d.fillRect(enemies_[i].x, enemies_[i].y, enemies_[i].w, enemies_[i].h, enemies_[i].color);
        for (int i = 0; i < MAXB; i++)
            if (bullets_[i].e.alive) d.fillRect(bullets_[i].e.x, bullets_[i].e.y, bullets_[i].e.w, bullets_[i].e.h, bullets_[i].e.color);
    }
    int enemiesLeft() const { return aliveCount_; }
    Entity& player() { return player_; }
    Entity& enemy(int i) { return enemies_[i]; }

protected:
    virtual void onStart() { resetWave(); }

private:
    // remet le terrain à zéro (joueur au centre, nouveau bloc d'ennemis, plus de missiles).
    // Le score et les vies ne changent pas : on s'en sert au début de partie et après chaque vie perdue.
    void resetWave() {
        player_.set((width_ - 30 * unit_) / 2, height_ - 40 * unit_, 30 * unit_, 14 * unit_, Color::Green);
        static const uint32_t rowColor[ROWS] = { Color::Red, Color::Yellow, Color::Blue };
        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                enemies_[r * COLS + c].set((20 + c * 36) * unit_, (30 + r * 28) * unit_, 24 * unit_, 16 * unit_, rowColor[r]);
        aliveCount_ = ROWS * COLS;
        for (int i = 0; i < MAXB; i++) bullets_[i].e.kill();
        dir_ = 1; speed_ = 1; ticks_ = 0; rng_ = 2463534242u;
        freeze_ = FREEZE_TICKS;
    }

    // une vie de moins : on repart sur un terrain neuf, ou GAME OVER s'il n'y a plus de vie
    void loseLife() {
        if (--lives_ <= 0) { lives_ = 0; outcome_ = LOST; return; }
        resetWave();
    }

    static const int FREEZE_TICKS = 100;   // 1 seconde (100 ticks de 10 ms)
    int freeze_;
    static const int ROWS = 3, COLS = 6, MAXB = 24;
    static const int STEP = 2;           // pixels par tick quand le joystick est maintenu
    static const int DROP = 16;          // descente du bloc à chaque bord
    static const int MAX_SPEED = 6;
    static const int POINTS_PER_ENEMY = 10;

    struct Bullet { Entity e; int vy; };
    Entity player_, enemies_[ROWS * COLS];
    Bullet bullets_[MAXB];
    int aliveCount_, dir_, speed_;
    unsigned ticks_;
    uint32_t rng_;

    int random(int n) { rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5; return (int)(rng_ % (uint32_t)n); }

    void addBullet(int cx, int y, int vy, uint32_t color) {
        for (int i = 0; i < MAXB; i++) {
            if (!bullets_[i].e.alive) {
                bullets_[i].e.set(cx - unit_, y, 2 * unit_, 8 * unit_, color);
                bullets_[i].vy = vy;
                return;
            }
        }
    }

    // tous les ennemis bougent ensemble ; au bord, le bloc descend, change de sens et accélère
    void moveEnemies() {
        int left = 1 << 30, right = 0, bottom = 0;
        for (int i = 0; i < ROWS * COLS; i++) {
            if (!enemies_[i].alive) continue;
            if (enemies_[i].x < left) left = enemies_[i].x;
            if (enemies_[i].x + enemies_[i].w > right) right = enemies_[i].x + enemies_[i].w;
            if (enemies_[i].y + enemies_[i].h > bottom) bottom = enemies_[i].y + enemies_[i].h;
        }
        int step = speed_ * unit_;
        bool edge = (dir_ > 0 && right + step > width_) || (dir_ < 0 && left - step < 0);
        if (edge) {
            for (int i = 0; i < ROWS * COLS; i++) if (enemies_[i].alive) enemies_[i].y += DROP * unit_;
            dir_ = -dir_;
            if (speed_ < MAX_SPEED) speed_++;
            if (bottom + DROP * unit_ >= player_.y) loseLife();        // le bloc atteint le joueur
        } else {
            for (int i = 0; i < ROWS * COLS; i++) if (enemies_[i].alive) enemies_[i].x += dir_ * step;
        }
    }

    // plus le bloc est proche du joueur, plus la probabilité de tir est forte
    void launchEnemyBullets() {
        int bottom = 0;
        for (int i = 0; i < ROWS * COLS; i++)
            if (enemies_[i].alive && enemies_[i].y + enemies_[i].h > bottom) bottom = enemies_[i].y + enemies_[i].h;
        int progress = bottom * 100 / (player_.y > 0 ? player_.y : 1);  // en %
        if (progress > 100) progress = 100;
        int p = 80 + 240 * progress / 100;                              // sur 10000
        for (int i = 0; i < ROWS * COLS; i++)
            if (enemies_[i].alive && random(10000) < p)
                addBullet(enemies_[i].x + enemies_[i].w / 2, enemies_[i].y + enemies_[i].h, 2 * unit_, Color::Red);
    }

    void moveBullets() {
        for (int i = 0; i < MAXB; i++) {
            if (!bullets_[i].e.alive) continue;
            bullets_[i].e.y += bullets_[i].vy;
            if (bullets_[i].e.y < 0 || bullets_[i].e.y > height_) bullets_[i].e.kill();
        }
    }

    void collisions() {
        for (int i = 0; i < MAXB; i++) {
            Bullet& b = bullets_[i];
            if (!b.e.alive) continue;
            if (b.vy > 0 && b.e.collides(player_)) {         // missile ennemi sur le joueur
                b.e.kill();
                loseLife();
                return;
            } else if (b.vy < 0) {                           // missile du joueur sur un ennemi
                for (int k = 0; k < ROWS * COLS; k++) {
                    if (enemies_[k].alive && b.e.collides(enemies_[k])) {
                        enemies_[k].kill(); b.e.kill();
                        score_ += POINTS_PER_ENEMY;
                        if (--aliveCount_ == 0) { outcome_ = WIN; return; }
                        break;
                    }
                }
            }
        }
    }
};
