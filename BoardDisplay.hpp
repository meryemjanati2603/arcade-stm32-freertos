// BoardDisplay.hpp : l'écran de la carte STM32H747I-DISCO (BSP LCD + util_lcd).
// Pour éviter le scintillement, on ne redessine que ce qui a changé depuis l'image précédente :
// pendant l'image on mémorise les rectangles et textes demandés, puis flush() efface ce qui a disparu
// et dessine ce qui est nouveau ou recouvert.
#pragma once
#include <stdint.h>
#include "IDisplay.hpp"

extern "C" {
#include "stm32h747i_discovery_sdram.h"
#include "stm32h747i_discovery_lcd.h"
#include "util_lcd.h"
}

class BoardDisplay : public IDisplay {
public:
    static const int FONT_W = 17;   // police Font24 : 17 x 24 pixels (à adapter si tu changes de police)
    static const int FONT_H = 24;

    BoardDisplay() : w_(800), h_(480), nr_(0), npr_(0), nt_(0), npt_(0) {}

    // initialisation de l'écran (comme au TP précédent). Retourne 0 si tout s'est bien passé.
    int init() {
        int status = 0;
        if (BSP_SDRAM_Init(0) != 0) status |= 1;                       // mémoire vidéo (framebuffer en SDRAM)
        if (BSP_LCD_Init(0, LCD_ORIENTATION_LANDSCAPE) != 0) status |= 2;
        UTIL_LCD_SetFuncDriver(&LCD_Driver);
        UTIL_LCD_SetLayer(0);
        UTIL_LCD_Clear(Color::Black);
        UTIL_LCD_SetFont(&Font24);
        UTIL_LCD_SetBackColor(Color::Black);
        uint32_t x = 800, y = 480;
        BSP_LCD_GetXSize(0, &x);
        BSP_LCD_GetYSize(0, &y);
        w_ = (int)x; h_ = (int)y;
        BSP_LCD_DisplayOn(0);                                          // allume l'écran et le rétroéclairage
        return status;
    }

    virtual int width() const { return w_; }
    virtual int height() const { return h_; }
    virtual int textWidth(const char* t) const { return len(t) * FONT_W; }

    // début d'une image : on repart d'une liste vide
    virtual void clear(uint32_t) { nr_ = 0; nt_ = 0; }

    virtual void fillRect(int x, int y, int w, int h, uint32_t color) {
        if (x < 0) { w += x; x = 0; }
        if (y < 0) { h += y; y = 0; }
        if (x + w > w_) w = w_ - x;
        if (y + h > h_) h = h_ - y;
        if (w <= 0 || h <= 0 || nr_ >= MAXR) return;
        cur_[nr_].x = x; cur_[nr_].y = y; cur_[nr_].w = w; cur_[nr_].h = h; cur_[nr_].c = color;
        nr_++;
    }

    virtual void drawText(int x, int y, const char* text, uint32_t color) {
        if (nt_ >= MAXT) return;
        Txt& t = curT_[nt_++];
        t.x = x; t.y = y; t.c = color;
        int i = 0;
        while (text[i] && i < MAXLEN - 1) { t.s[i] = text[i]; i++; }
        t.s[i] = 0;
    }

    virtual void drawTextCentered(int y, const char* text, uint32_t color) {
        drawText((w_ - textWidth(text)) / 2, y, text, color);
    }

    // fin d'image : met à jour l'écran avec le minimum d'opérations
    virtual void flush() {
        // tableaux de travail en membres (pas sur la pile : la pile d'une tâche FreeRTOS est petite)
        Rect* erased = erased_; int ne = 0;
        Rect* drawn = drawn_;   int nd = 0;

        // 1. on efface ce qui était affiché et n'y est plus
        for (int i = 0; i < npr_; i++) {
            if (!hasRect(cur_, nr_, prev_[i])) {
                fill(prev_[i].x, prev_[i].y, prev_[i].w, prev_[i].h, Color::Black);
                erased[ne++] = prev_[i];
            }
        }
        for (int i = 0; i < npt_; i++) {
            if (!hasTxt(curT_, nt_, prevT_[i])) {
                Rect r = box(prevT_[i]);
                fill(r.x, r.y, r.w, r.h, Color::Black);
                erased[ne++] = r;
            }
        }

        // 2. on dessine ce qui est nouveau, ce qui a été recouvert par un effacement
        //    et ce qui est au-dessus d'un élément qu'on vient de redessiner
        for (int i = 0; i < nr_; i++) {
            bool must = !hasRect(prev_, npr_, cur_[i]) || hitsAny(cur_[i], erased, ne) || hitsAny(cur_[i], drawn, nd);
            if (must) {
                fill(cur_[i].x, cur_[i].y, cur_[i].w, cur_[i].h, cur_[i].c);
                drawn[nd++] = cur_[i];
            }
        }
        for (int i = 0; i < nt_; i++) {
            Rect r = box(curT_[i]);
            bool must = !hasTxt(prevT_, npt_, curT_[i]) || hitsAny(r, erased, ne) || hitsAny(r, drawn, nd);
            if (must) {
                UTIL_LCD_SetTextColor(curT_[i].c);
                UTIL_LCD_SetBackColor(Color::Black);
                UTIL_LCD_DisplayStringAt(curT_[i].x, curT_[i].y, (uint8_t*)curT_[i].s, LEFT_MODE);
                drawn[nd++] = r;
            }
        }

        // 3. cette image devient l'image précédente
        for (int i = 0; i < nr_; i++) prev_[i] = cur_[i];
        npr_ = nr_;
        for (int i = 0; i < nt_; i++) prevT_[i] = curT_[i];
        npt_ = nt_;
    }

private:
    static const int MAXR = 64, MAXT = 8, MAXLEN = 40;
    struct Rect { int x, y, w, h; uint32_t c; };
    struct Txt  { int x, y; uint32_t c; char s[MAXLEN]; };

    int w_, h_;
    Rect cur_[MAXR], prev_[MAXR];  int nr_, npr_;
    Txt  curT_[MAXT], prevT_[MAXT]; int nt_, npt_;
    Rect erased_[MAXR + MAXT], drawn_[MAXR + MAXT];

    static int len(const char* t) { int n = 0; while (t[n]) n++; return n; }
    static Rect box(const Txt& t) { Rect r = { t.x, t.y, len(t.s) * FONT_W, FONT_H, 0 }; return r; }
    static bool inter(const Rect& a, const Rect& b) {
        return !(b.x >= a.x + a.w || a.x >= b.x + b.w || b.y >= a.y + a.h || a.y >= b.y + b.h);
    }
    static bool hitsAny(const Rect& r, const Rect* list, int n) {
        for (int i = 0; i < n; i++) if (inter(r, list[i])) return true;
        return false;
    }
    static bool hasRect(const Rect* list, int n, const Rect& r) {
        for (int i = 0; i < n; i++)
            if (list[i].x == r.x && list[i].y == r.y && list[i].w == r.w && list[i].h == r.h && list[i].c == r.c) return true;
        return false;
    }
    static bool hasTxt(const Txt* list, int n, const Txt& t) {
        for (int i = 0; i < n; i++) {
            if (list[i].x != t.x || list[i].y != t.y || list[i].c != t.c) continue;
            int k = 0; while (list[i].s[k] && list[i].s[k] == t.s[k]) k++;
            if (list[i].s[k] == t.s[k]) return true;
        }
        return false;
    }
    static void fill(int x, int y, int w, int h, uint32_t c) { UTIL_LCD_FillRect(x, y, w, h, c); }
};
