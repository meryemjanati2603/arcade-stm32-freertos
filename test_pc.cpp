// test_pc.cpp : test du coeur du jeu sur PC avec un faux écran.
#include <stdio.h>
#include <string.h>
#include "Arcade.hpp"

struct MockDisplay : IDisplay {
    int rects, texts; char last[64];
    MockDisplay() : rects(0), texts(0) { last[0] = 0; }
    int width() const { return 800; }
    int height() const { return 480; }
    void clear(uint32_t) { rects = 0; texts = 0; }
    void fillRect(int, int, int, int, uint32_t) { rects++; }
    void drawText(int, int, const char* t, uint32_t) { texts++; strncpy(last, t, 63); }
    void drawTextCentered(int, const char* t, uint32_t) { texts++; strncpy(last, t, 63); }
};

static int fails = 0;
#define CHECK(c, msg) do { printf("%s : %s\n", (c) ? "OK  " : "ECHEC", msg); if (!(c)) fails++; } while (0)

static void press(Arcade& a, bool btn, bool up = false, bool sel = false) {
    Inputs in; in.button = btn; in.up = up; in.sel = sel; a.tick(in);
    Inputs rel; a.tick(rel);   // relâche
}

int main() {
    MockDisplay d; Arcade a(d);
    a.draw();
    CHECK(a.game() == 0 && d.texts == 3, "menu au demarrage");

    // Pong : on laisse perdre
    press(a, true);
    Pong* p = static_cast<Pong*>(a.game());
    CHECK(p != 0 && p->getLives() == 3, "Play lance Pong avec 3 vies");
    press(a, true);
    CHECK(p->isPause(), "bouton : pause");
    int by = p->ball().y; for (int i = 0; i < 100; i++) { Inputs n; a.tick(n); }
    CHECK(p->ball().y == by, "en pause la balle est immobile");
    press(a, true);
    CHECK(!p->isPause(), "bouton : reprise");
    for (int i = 0; i < 6000 && !p->isOver(); i++) { Inputs n; a.tick(n); }
    CHECK(p->getOutcome() == Game::LOST && p->getLives() == 0, "Pong sans jouer : Lost a 0 vie");
    a.draw(); CHECK(strstr(d.last, "rejouer") != 0, "ecran de fin affiche 'rejouer'");

    // Pong : le paddle suit la balle -> Win a 5 rebonds
    press(a, true);
    p = static_cast<Pong*>(a.game());
    for (int i = 0; i < 20000 && !p->isOver(); i++) {
        Inputs in;
        int cx = p->ball().x + p->ball().w / 2, px = p->paddle().x + p->paddle().w / 2;
        in.left = cx < px - 4; in.right = cx > px + 4;
        a.tick(in);
    }
    CHECK(p->getOutcome() == Game::WIN && p->getScore() >= 5, "Pong avec suivi du paddle : Win a 5 rebonds");

    // changer de jeu depuis l'ecran de fin
    press(a, false, true);
    CHECK(a.game() == 0 && a.selected() == SPACEINVADERS, "joystick bas/haut : jeu suivant, retour au menu");

    // Space Invaders : on ne bouge pas, on se fait toucher ou ecraser
    press(a, true);
    SpaceInvaders* s = static_cast<SpaceInvaders*>(a.game());
    CHECK(s != 0 && s->enemiesLeft() == 18 && s->getLives() == 3, "Play lance SpaceInvaders, 18 ennemis, 3 vies");
    for (int i = 0; i < 40000 && !s->isOver(); i++) { Inputs n; a.tick(n); }
    CHECK(s->getOutcome() == Game::LOST, "SpaceInvaders sans jouer : Lost");
    a.draw(); CHECK(d.rects > 0, "dessin des entites");

    // Space Invaders : le joueur s'aligne sous un ennemi et tire en continu
    press(a, true);
    s = static_cast<SpaceInvaders*>(a.game());
    unsigned long t = 0;
    while (!s->isOver() && t < 200000) {
        Inputs in;
        int tx = -1;
        for (int i = 0; i < 18; i++) if (s->enemy(i).alive) { tx = s->enemy(i).x + s->enemy(i).w / 2; break; }
        int px = s->player().x + s->player().w / 2;
        in.left = tx >= 0 && tx < px - 3; in.right = tx >= 0 && tx > px + 3;
        in.sel = (t / 20) % 2 == 0;      // appuie/relache pour creer des fronts
        a.tick(in); t++;
    }
    printf("SpaceInvaders joueur actif : resultat=%d score=%d vies=%d ennemis=%d\n", s->getOutcome(), s->getScore(), s->getLives(), s->enemiesLeft());
    CHECK(s->getScore() > 0, "des ennemis detruits, score > 0");
    printf(fails ? "\n%d ECHEC(S)\n" : "\nTout est OK\n", fails);
    return fails;
}
