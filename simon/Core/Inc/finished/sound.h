#ifndef SOUND_H
#define SOUND_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Módulo Sound: controla el zumbador (buzzer) conectado a PA8,
 * que es la salida PWM del TIM1 canal 1.
 *
 * Funciona sin bloquear el programa: Sound_Play_...() solo arranca
 * la melodía, y cada nota avanza sola comparando con HAL_GetTick().
 * Se sigue el mismo patrón que el módulo LED:
 *   - Sound_GetPlaying(): true mientras suena la melodía.
 *   - Sound_GetPlayed():  true cuando la melodía ya ha terminado.
 *   - Sound_SetPlayed(false): el Coordinator lo baja al pasar de estado.
 */

/**
 * @brief Inicializa el módulo Sound: arranca el PWM del TIM1
 *        con el zumbador en silencio.
 */
void Sound_Init(void);

/**
 * @brief Avanza la melodía que esté sonando (cambia de nota
 *        cuando se cumple su duración). Se puede llamar en cada
 *        vuelta del bucle principal; Sound_GetPlaying() también
 *        la llama internamente.
 */
void Sound_Update(void);

/**
 * @brief Reproduce un único tono durante un tiempo.
 *
 * @param frequency Frecuencia en Hz (0 = silencio).
 * @param duration  Duración en milisegundos.
 */
void Sound_Play(uint16_t frequency, uint32_t duration);

/**
 * @brief Arranca la melodía de victoria (escala ascendente).
 */
void Sound_Play_Won(void);

/**
 * @brief Arranca la melodía de derrota (notas descendentes y graves).
 */
void Sound_Play_GameOver(void);

/**
 * @brief Detiene el sonido inmediatamente (silencio).
 */
void Sound_Stop(void);

/**
 * @brief Indica si hay una melodía sonando.
 */
bool Sound_GetPlaying(void);

/**
 * @brief Indica si la última melodía ya terminó de sonar.
 */
bool Sound_GetPlayed(void);

/**
 * @brief Cambia el indicador de "melodía terminada".
 *        El Coordinator lo pone a false al cambiar de estado.
 */
void Sound_SetPlayed(bool played);

#endif /* SOUND_H */
