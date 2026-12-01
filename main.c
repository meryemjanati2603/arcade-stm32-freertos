//main.c : jeu d'arcade (Pong / SpaceInvaders) sur STM32H747I-DISCO
#include "stm32h747i_discovery.h"
#include "stm32h747i_discovery_lcd.h"
#include "util_lcd.h"
#include "cmsis_os.h"

void SystemClock_Config(void);
void arcade_start(void);   // défini dans arcade_app.cpp

#if !defined(CORE_CM7) //Core CM4
int main(void){
    for(;;);
}
#endif

#if !defined(CORE_CM4) //Core CM7

int main(void){
    HAL_Init();
    SystemClock_Config();

    BSP_LED_Init(LED_GREEN);
    BSP_LED_On(LED_GREEN);   // la carte démarre

    arcade_start();          // écran, commandes et tâche du jeu

    osKernelStart();

    for(;;);
}

void SysTick_Handler(void){
    HAL_IncTick();
    osSystickHandler();
}
#endif
