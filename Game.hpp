// Game.hpp : ce qui est commun à tous les jeux (comme la classe Game Java).
#pragma once
#include "IDisplay.hpp"
#include "Entity.hpp"

enum TypeGame { PONG, SPACEINVADERS, FLAPPYBIRD, NB_GAMES };

// écrit « prefixe » puis le nombre dans out (sans snprintf : pas de dépendance à la bibliothèque C)
inline void formatNumber(char* out, int cap, const char* prefix, int v) {
    int n = 0;
    while (*prefix && n < cap - 1) out[n++] = *prefix++;
    char digits[12]; int k = 0;
    unsigned u = (v < 0) ? (unsigned)(-v) : (unsigned)v;
    do { digits[k++] = (char)('0' + u % 10); u /= 10; } while (u && k < 11);
    if (v < 0 && n < cap - 1) out[n++] = '-';
    while (k && n < cap - 1) out[n++] = digits[--k];
    out[n] = 0;
}

class Game {
public:
    enum Outcome { NONE, WIN, LOST };
    static const int START_LIVES = 3;

    Game() : score_(0), lives_(START_LIVES), paused_(false), outcome_(NONE), width_(400), height_(240), unit_(1) {}
    virtual ~Game() {}

    // initialise une nouvelle partie pour un écran de la taille donnée
    void start(int w, int h) {
        width_ = w; height_ = h;
        unit_ = (h / 240 > 0) ? h / 240 : 1;   // les tailles s'adaptent à la résolution de l'écran
        score_ = 0; lives_ = START_LIVES; paused_ = false; outcome_ = NONE;
        onStart();
    }

    // appelée toutes les 10 ms (comme les sleep(10) des threads Java)
    virtual void tick() = 0;
    virtual void moveLeft() {}
    virtual void moveRight() {}
    virtual void launchPlayerBullet() {}
    virtual void drawEntities(IDisplay& d) = 0;

    void togglePlayPause() { if (!isOver()) paused_ = !paused_; }
    bool isPause() const { return paused_; }
    bool isOver() const { return outcome_ != NONE; }
    Outcome getOutcome() const { return outcome_; }
    int getScore() const { return score_; }
    int getLives() const { return lives_; }

    // dessin complet : éléments, score, vies, puis messages Pause / Win / Lost
    void draw(IDisplay& d) {
        drawEntities(d);
        char buf[32];
        formatNumber(buf, sizeof buf, "Vies : ", lives_);
        d.drawText(10, 4, buf, Color::White);                       // vies à gauche
        formatNumber(buf, sizeof buf, "Score : ", score_);
        d.drawText(d.width() - d.textWidth(buf) - 10, 4, buf, Color::White);  // score à droite
        if (outcome_ == WIN || outcome_ == LOST) {
            d.drawTextCentered(d.height() / 2 - 40, outcome_ == WIN ? "BRAVO !" : "GAME OVER", Color::Yellow);
            d.drawTextCentered(d.height() / 2, buf, Color::White);
            d.drawTextCentered(d.height() / 2 + 40, "Bouton : rejouer   Joystick : menu", Color::Gray);
        } else if (paused_) {
            d.drawTextCentered(d.height() / 2, "PAUSE", Color::Yellow);
            d.drawTextCentered(d.height() / 2 + 40, "Bouton : reprendre   Joystick : menu", Color::Gray);
        }
    }

protected:
    virtual void onStart() = 0;
    int score_, lives_;
    bool paused_;
    Outcome outcome_;
    int width_, height_, unit_;
};
