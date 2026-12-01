// arcade_app.cpp : branche le jeu d'arcade sur la carte STM32H747I-DISCO (coeur CM7).
//  - écran : BoardDisplay (BSP LCD + util_lcd)
//  - commandes : joystick (gauche, droite, haut, bas, appui) et bouton utilisateur (WAKEUP)
//  - trois modes de fonctionnement au choix (voir ARCADE_MODE plus bas) :
//      0 = boucle unique dans main, 1 = une tâche FreeRTOS, 2 = 3 tâches FreeRTOS synchronisées
#include <stddef.h>
#include <stdint.h>

extern "C" {
#include "stm32h747i_discovery.h"
#include "cmsis_os.h"
}

#include "BoardDisplay.hpp"
#include "Arcade.hpp"

// --- petit support C++ : on n'utilise pas la bibliothèque C++ (pas de new, pas d'exceptions) ---
extern "C" void __cxa_pure_virtual() { for (;;) {} }
void operator delete(void*) {}
void operator delete(void*, size_t) {}

// --- commandes : une broche + son niveau « repos » (détecté au démarrage, donc indépendant de la polarité) ---
struct InputPin {
    GPIO_TypeDef* port;
    uint16_t pin;
    GPIO_PinState idle;
    bool pressed() const { return HAL_GPIO_ReadPin(port, pin) != idle; }
};

static InputPin pinLeft, pinRight, pinUp, pinDown, pinSel, pinButton;

static void setupPin(InputPin& p, GPIO_TypeDef* port, uint16_t pin) {
    p.port = port;
    p.pin = pin;
    p.idle = HAL_GPIO_ReadPin(port, pin);   // rien n'est appuyé au démarrage
}

static void setupInputs() {
    BSP_JOY_Init(JOY1, JOY_MODE_GPIO, JOY_ALL);
    BSP_PB_Init(BUTTON_WAKEUP, BUTTON_MODE_GPIO);
    HAL_Delay(50);   // laisse les entrées se stabiliser avant de lire le niveau de repos
    setupPin(pinLeft,   JOY1_LEFT_GPIO_PORT,  JOY1_LEFT_PIN);
    setupPin(pinRight,  JOY1_RIGHT_GPIO_PORT, JOY1_RIGHT_PIN);
    setupPin(pinUp,     JOY1_UP_GPIO_PORT,    JOY1_UP_PIN);
    setupPin(pinDown,   JOY1_DOWN_GPIO_PORT,  JOY1_DOWN_PIN);
    setupPin(pinSel,    JOY1_SEL_GPIO_PORT,   JOY1_SEL_PIN);
    setupPin(pinButton, BUTTON_WAKEUP_GPIO_PORT, BUTTON_WAKEUP_PIN);
}

static void readInputs(Inputs& in) {
    in.left   = pinLeft.pressed();
    in.right  = pinRight.pressed();
    in.up     = pinUp.pressed();
    in.down   = pinDown.pressed();
    in.sel    = pinSel.pressed();
    in.button = pinButton.pressed();
}

static Arcade* gArcade = 0;

// ---------------------------------------------------------------------------------------------
// ARCADE_MODE : comment le jeu est organisé
//   0 : boucle unique appelée depuis main() (sans FreeRTOS : osKernelStart n'est jamais atteint)
//   1 : la même boucle, mais dans UNE tâche FreeRTOS
//   2 : TROIS tâches FreeRTOS qui se synchronisent :
//         InputTask   (toutes les 10 ms)  lit joystick et bouton, dépose l'échantillon dans une FILE
//         GameTask    (à chaque échantillon) lit la file, exécute Arcade::tick sous MUTEX
//         DisplayTask (toutes les 30 ms)  exécute Arcade::draw sous MUTEX
// ---------------------------------------------------------------------------------------------
#define ARCADE_MODE 2

// les 6 booléens de Inputs sont rangés dans les 6 bits d'un entier de 32 bits (c'est ce que transporte la file)
static uint32_t packInputs(const Inputs& in) {
    return (in.left ? 1u : 0u) | (in.right ? 2u : 0u) | (in.up ? 4u : 0u)
         | (in.down ? 8u : 0u) | (in.sel ? 16u : 0u) | (in.button ? 32u : 0u);
}

static Inputs unpackInputs(uint32_t v) {
    Inputs in;
    in.left = (v & 1u) != 0;  in.right  = (v & 2u) != 0;  in.up = (v & 4u) != 0;
    in.down = (v & 8u) != 0;  in.sel    = (v & 16u) != 0; in.button = (v & 32u) != 0;
    return in;
}

#if ARCADE_MODE != 2
static void sleepMs(uint32_t ms) {
#if ARCADE_MODE == 1
    osDelay(ms);          // la tâche dort, FreeRTOS donne la main aux autres tâches
#else
    HAL_Delay(ms);        // le processeur attend à vide
#endif
}

// boucle du jeu : tick() toutes les 10 ms (rattrape le retard si le dessin a pris du temps), puis dessin
static void arcadeLoop() {
    uint32_t next = HAL_GetTick();
    uint32_t blink = next;
    for (;;) {
        if ((int32_t)(HAL_GetTick() - blink) >= 500) {   // LED bleue : la boucle du jeu tourne
            BSP_LED_Toggle(LED_BLUE);
            blink += 500;
        }
        uint32_t now = HAL_GetTick();
        int ticks = 0;
        while ((int32_t)(now - next) >= 0 && ticks < 5) {
            Inputs in;
            readInputs(in);
            gArcade->tick(in);
            next += 10;
            ticks++;
        }
        if (ticks == 5) next = now + 10;   // trop de retard : on abandonne le rattrapage
        if (ticks > 0) gArcade->draw();
        sleepMs(2);
    }
}
#endif

#if ARCADE_MODE == 1
static void ArcadeTask(void const* argument) {
    (void)argument;
    arcadeLoop();
}
#endif

#if ARCADE_MODE == 2
static osMutexId   gStateMutex = NULL;   // protège l'état du jeu (Arcade et le jeu en cours)
static osMessageQId gInputQ    = NULL;   // file : InputTask (producteur) vers GameTask (consommateur)

// Tâche 1 : lit les commandes toutes les 10 ms exactement (osDelayUntil garde un rythme fixe)
static void InputTask(void const* argument) {
    (void)argument;
    uint32_t last = osKernelSysTick();
    for (;;) {
        Inputs in;
        readInputs(in);
        osMessagePut(gInputQ, packInputs(in), 0);   // dépose l'échantillon dans la file
        osDelayUntil(&last, 10);
    }
}

// Tâche 2 : un pas de jeu par échantillon reçu. Elle dort dans osMessageGet tant que la file est vide.
static void GameTask(void const* argument) {
    (void)argument;
    for (;;) {
        osEvent e = osMessageGet(gInputQ, osWaitForever);
        if (e.status != osEventMessage) continue;
        Inputs in = unpackInputs(e.value.v);

        osMutexWait(gStateMutex, osWaitForever);    // début de la section critique
        gArcade->tick(in);
        osMutexRelease(gStateMutex);                // fin de la section critique
    }
}

// Tâche 3 : dessine environ 33 fois par seconde. Priorité la plus basse : elle ne retarde jamais le jeu.
static void DisplayTask(void const* argument) {
    (void)argument;
    uint32_t last = osKernelSysTick();
    uint32_t blink = HAL_GetTick();
    for (;;) {
        osMutexWait(gStateMutex, osWaitForever);    // le jeu ne change pas pendant qu'on le lit
        gArcade->draw();
        osMutexRelease(gStateMutex);

        if ((int32_t)(HAL_GetTick() - blink) >= 500) {   // LED bleue : la tâche d'affichage tourne
            BSP_LED_Toggle(LED_BLUE);
            blink += 500;
        }
        osDelayUntil(&last, 30);
    }
}
#endif

// appelée par main() avant osKernelStart()
extern "C" void arcade_start(void) {
    static BoardDisplay board;       // construits au premier appel (pas de constructeurs globaux)
    static Arcade arcade(board);
    gArcade = &arcade;

    // LED orange allumée : écran initialisé sans erreur. LED rouge : erreur à l'initialisation de l'écran.
    BSP_LED_Init(LED_ORANGE);
    BSP_LED_Init(LED_RED);
    BSP_LED_Init(LED_BLUE);
    if (board.init() == 0) BSP_LED_On(LED_ORANGE);
    else BSP_LED_On(LED_RED);

    setupInputs();

#if ARCADE_MODE == 0
    arcadeLoop();                    // ne revient jamais
#elif ARCADE_MODE == 1
    osThreadDef(ThreadArcade, ArcadeTask, osPriorityNormal, 0, 1024);   // pile en MOTS de 4 octets : 4 Ko
    if (osThreadCreate(osThread(ThreadArcade), NULL) == NULL) {
        BSP_LED_On(LED_RED);         // la tâche n'a pas pu être créée (tas FreeRTOS trop petit ?)
        BSP_LED_Off(LED_ORANGE);
    }
#else
    osMutexDef(StateMutex);
    osMessageQDef(InputQ, 8, uint32_t);                                  // 8 échantillons au maximum
    osThreadDef(ThreadInput,   InputTask,   osPriorityNormal,      0, 256);    // 1 Ko
    osThreadDef(ThreadGame,    GameTask,    osPriorityAboveNormal, 0, 512);    // 2 Ko
    osThreadDef(ThreadDisplay, DisplayTask, osPriorityBelowNormal, 0, 1024);   // 4 Ko

    gStateMutex = osMutexCreate(osMutex(StateMutex));
    gInputQ     = osMessageCreate(osMessageQ(InputQ), NULL);
    osThreadId tInput   = osThreadCreate(osThread(ThreadInput),   NULL);
    osThreadId tGame    = osThreadCreate(osThread(ThreadGame),    NULL);
    osThreadId tDisplay = osThreadCreate(osThread(ThreadDisplay), NULL);

    if (gStateMutex == NULL || gInputQ == NULL || tInput == NULL || tGame == NULL || tDisplay == NULL) {
        BSP_LED_On(LED_RED);         // un objet FreeRTOS n'a pas pu être créé (tas trop petit ?)
        BSP_LED_Off(LED_ORANGE);
    }
#endif
}
