// Arcade.hpp : fabrique de jeux + contrôleur (équivalents de GameFactory et Controller Java).
// La couche matérielle remplit une structure Inputs toutes les 10 ms et appelle tick().
#pragma once
#include "Pong.hpp"
#include "SpaceInvaders.hpp"
#include "FlappyBird.hpp"

// état des commandes, lu par le matériel (joystick + bouton) ou par un test
struct Inputs {
    bool left, right, up, down, sel, button;
    Inputs() : left(false), right(false), up(false), down(false), sel(false), button(false) {}
};

class Arcade {
public:
    explicit Arcade(IDisplay& d) : disp_(d), game_(0), selected_(PONG) {}

    // Q11 : la fabrique choisit le bon jeu (pas de new : les deux jeux existent déjà en mémoire)
    Game* createGame(TypeGame t) {
        switch (t) {
            case PONG:          return &pong_;
            case SPACEINVADERS: return &si_;
            default:            return &flappy_;
        }
    }

    // à appeler toutes les 10 ms
    void tick(const Inputs& in) {
        bool btn  = in.button && !prev_.button;   // fronts montants : un appui = une action
        bool fire = in.sel    && !prev_.sel;
        bool up   = in.up     && !prev_.up;
        bool down = in.down   && !prev_.down;
        prev_ = in;

        // joystick haut/bas : choix du jeu (menu, fin de partie ou pause). Bas = suivant, haut = précédent.
        if ((up || down) && (game_ == 0 || game_->isOver() || game_->isPause())) {
            selected_ = (TypeGame)((selected_ + (down ? 1 : NB_GAMES - 1)) % NB_GAMES);
            game_ = 0;                            // changer de jeu arrête la partie
        }

        // appui sur le joystick en pause ou en fin de partie : retour au menu principal
        if (fire && game_ != 0 && (game_->isPause() || game_->isOver())) {
            game_ = 0;
            fire = false;
        }

        // bouton : lancer, mettre en pause, reprendre ou rejouer
        if (btn) {
            if (game_ != 0 && !game_->isOver()) {
                game_->togglePlayPause();
            } else {
                game_ = createGame(selected_);
                game_->start(disp_.width(), disp_.height());
            }
        }

        if (game_ != 0) {
            if (in.left)  game_->moveLeft();
            if (in.right) game_->moveRight();
            if (fire)     game_->launchPlayerBullet();
            game_->tick();
        }
    }

    // à appeler à chaque image (par exemple toutes les 30 ms)
    void draw() {
        disp_.clear(Color::Black);
        if (game_ == 0) {
            disp_.drawTextCentered(disp_.height() / 2 - 50, "ARCADE", Color::Yellow);
            static const char* const names[NB_GAMES] = { "< Pong >", "< SpaceInvaders >", "< FlappyBird >" };
            disp_.drawTextCentered(disp_.height() / 2 - 10, names[selected_], Color::White);
            disp_.drawTextCentered(disp_.height() / 2 + 30, "Haut/Bas : choisir   Bouton : jouer", Color::Gray);
        } else {
            game_->draw(disp_);
        }
        disp_.flush();
    }

    Game* game() { return game_; }
    TypeGame selected() const { return selected_; }

private:
    IDisplay& disp_;
    Pong pong_;
    SpaceInvaders si_;
    FlappyBird flappy_;
    Game* game_;
    TypeGame selected_;
    Inputs prev_;
};
