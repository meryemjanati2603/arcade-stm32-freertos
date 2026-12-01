// IDisplay.hpp : ce dont le jeu a besoin pour dessiner.
// Sur la carte, une classe l'implémente avec le BSP LCD ; sur PC, un faux écran sert aux tests.
// C'est le remplaçant de la View Java (l'observateur) : le jeu ne connaît que cette interface.
#pragma once
#include <stdint.h>

class IDisplay {
public:
    virtual ~IDisplay() {}
    virtual int width() const = 0;
    virtual int height() const = 0;
    virtual void clear(uint32_t color) = 0;
    virtual void fillRect(int x, int y, int w, int h, uint32_t color) = 0;
    virtual int textWidth(const char* text) const = 0;   // largeur en pixels (pour aligner le texte)
    virtual void drawText(int x, int y, const char* text, uint32_t color) = 0;
    virtual void drawTextCentered(int y, const char* text, uint32_t color) = 0;
    virtual void flush() {}   // fin d'image (copie ou échange du framebuffer si besoin)
};

// couleurs ARGB8888
namespace Color {
    const uint32_t Black  = 0xFF000000;
    const uint32_t White  = 0xFFFFFFFF;
    const uint32_t Green  = 0xFF30D060;
    const uint32_t Red    = 0xFFE03030;
    const uint32_t Yellow = 0xFFF0D020;
    const uint32_t Blue   = 0xFF3090F0;
    const uint32_t Gray   = 0xFF808080;
}
