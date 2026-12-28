#ifndef LIGHT_H
#define LIGHT_H

#include <stdint.h>
#include "project_types.h"

/*
 * Módulo Light: lee la LDR (PC1 = ADC1 canal 11) y calcula el brillo
 * que deben tener los LED (0-100 %). Más luz ambiente -> más brillo.
 *
 * El ADC1 se comparte con Difficulty (potenciómetro, canal 10), así
 * que antes de cada lectura se selecciona el canal 11.
 */

/**
 * @brief Inicializa el módulo y hace una primera lectura.
 */
void Light_Init(void);

/**
 * @brief Lee la LDR (como mucho cada LIGHT_PERIOD_MS) y
 *        actualiza el brillo filtrado.
 */
void Light_Update(void);

/**
 * @brief Obtiene el brillo calculado a partir de la LDR.
 *
 * @return Brillo expresado entre 0 y 100.
 */
Brightness Light_GetBrightness(void);

/**
 * @brief Último valor leído del ADC (0-4095), útil para calibrar
 *        con Live Expressions.
 */
uint16_t Light_GetRawValue(void);

#endif /* LIGHT_H */
