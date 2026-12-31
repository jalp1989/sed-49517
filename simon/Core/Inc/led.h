#ifndef LED_H
#define LED_H

#include <stdbool.h>
#include <stdint.h>
#include "project_types.h"

typedef enum
{
    DIFFICULTY_EASY = 0,
    DIFFICULTY_MEDIUM,
    DIFFICULTY_HARD,
    DIFFICULTY_EXTREME
} DifficultyLevel;
/*
 * Módulo LED: controla los 4 LED de la placa con el PWM del TIM4.
 *   PD12 = TIM4_CH1 = verde
 *   PD13 = TIM4_CH2 = naranja (color AMARILLO del juego)
 *   PD14 = TIM4_CH3 = rojo
 *   PD15 = TIM4_CH4 = azul
 *
 * El brillo (0-100 %) se aplica cambiando el ciclo de trabajo del PWM.
 *
 * Reproducir la secuencia no bloquea: LED_PlayColors() solo la arranca,
 * y cada color avanza solo comparando con HAL_GetTick(). Patrón igual
 * que Sound:
 *   - LED_GetPlaying(): true mientras se muestra la secuencia.
 *   - LED_GetPlayed():  true cuando la secuencia ya terminó.
 *   - LED_SetPlayed(false): el Coordinator lo baja al cambiar de estado.
 */

/**
 * @brief Arranca el PWM de los 4 canales del TIM4 con los LED apagados.
 */
void LED_Init(void);

/**
 * @brief Avanza la secuencia que se esté mostrando. Se puede llamar
 *        en cada vuelta del bucle; LED_GetPlaying() también la llama.
 */
void LED_Update(void);

/**
 * @brief Empieza a mostrar una secuencia de colores.
 *
 * @param colors    Array de colores a mostrar.
 * @param length    Número de colores a mostrar.
 * @param onTimeMs  Tiempo que está encendido cada color (ms).
 * @param offTimeMs Tiempo apagado entre un color y el siguiente (ms).
 * @return true si se ha arrancado; false si los parámetros no valen
 *         o ya se estaba mostrando otra secuencia.
 */
bool LED_PlayColors(const SimonColor *colors, uint8_t length,
                    uint32_t onTimeMs, uint32_t offTimeMs);

/**
 * @brief Indica si se está mostrando una secuencia.
 */
bool LED_GetPlaying(void);

/**
 * @brief Indica si la última secuencia ya terminó.
 */
bool LED_GetPlayed(void);

/**
 * @brief Cambia el indicador de "secuencia terminada".
 */
void LED_SetPlayed(bool played);

/**
 * @brief Configura el brillo de los LED.
 *
 * @param brightness Brillo expresado entre 0 y 100.
 */
void LED_SetBrightness(Brightness brightness);

/**
 * @brief Enciende solo el LED del color indicado (con el brillo actual).
 */
void LED_ShowColor(SimonColor color);

/**
 * @brief Apaga todos los LED.
 */
void LED_AllOff(void);

// void Led_TurnOnOneColor(SimonColor Color);

// void Led_TurnOffOneColor(SimonColor Color);

uint16_t LED_GetRawValue_0(void);
DifficultyLevel LED_GetLevel_0(void);
uint32_t LED_GetOnTimeMs_0(void);
uint32_t LED_GetOffTimeMs_0(void);


#endif /* LED_H */
