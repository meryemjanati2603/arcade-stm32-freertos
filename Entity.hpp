// Entity.hpp : un élément du jeu (balle, paddle, vaisseau, ennemi, missile).
// Pas de Observable ici : le jeu se redessine entièrement à chaque image (voir Game::draw).
#pragma once
#include <stdint.h>

struct Entity {
    int x, y, w, h;
    bool alive;
    uint32_t color;

    Entity() : x(0), y(0), w(0), h(0), alive(false), color(0) {}
    void set(int px, int py, int pw, int ph, uint32_t c) { x = px; y = py; w = pw; h = ph; color = c; alive = true; }
    void kill() { alive = false; }

    // même test de collision que la version Java
    bool collides(const Entity& e) const {
        return !(e.x > x + w || x > e.x + e.w || e.y > y + h || y > e.y + e.h);
    }
};
