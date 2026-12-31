#include "main.h"
#include "light.h"
//#include "led.h"

/* Handle del ADC1 creado por CubeMX en main.c */
//extern ADC_HandleTypeDef hadc1;

extern volatile uint16_t adc_dma_buf[];

/* ------------------------------------------------------------------ */
/* Configuración (cambiar aquí si el hardware es distinto)             */
/* ------------------------------------------------------------------ */

/*
 * Montaje de la LDR en el divisor de tensión:
 * 1 = LDR entre 3,3 V y PC1, resistencia fija a GND
 *     -> más luz = menos resistencia = MÁS tensión = ADC más alto.
 * 0 = LDR entre PC1 y GND, resistencia fija a 3,3 V
 *     -> más luz = MENOS tensión = ADC más bajo.
 */
#define LIGHT_LDR_TO_VCC      1

//#define LIGHT_ADC_CHANNEL     ADC_CHANNEL_11

/* Índice dentro de adc_dma_buf correspondiente a PC1 (IN11):
 * - 1U si Rank 1 = IN10 (PC0) y Rank 2 = IN11 (PC1)
 * - 0U si pruebas temporalmente con 1 sola conversión (solo PC1) */


#define LIGHT_DMA_INDEX_LDR       1U //NO MODIFICAR OK


#define LIGHT_ADC_MAX         4095U   /* ADC de 12 bits OK
             */

/* Rango de brillo de salida (%). Mínimo > 0 para que los LED
   se sigan viendo aunque esté oscuro. */
#define LIGHT_MIN_BRIGHTNESS  10U
#define LIGHT_MAX_BRIGHTNESS  100U

/* Cada cuánto se lee la LDR (ms) */
#define LIGHT_PERIOD_MS       100U //OK

/* Márgenes reales medidos con la resistencia de 5,1 kΩ */
#define LIGHT_RAW_MIN         1900U   /* sombra / lectura mínima real */
#define LIGHT_RAW_MAX         2800U   /* luz ambiente / lectura máxima real */



/* ------------------------------------------------------------------ */
/* Variables internas                                                  */
/* ------------------------------------------------------------------ */

//LDR
static uint16_t   rawValue_1      = 0;   /* última lectura del ADC       */
static uint16_t   filteredLight_1 = 0;   /* luz filtrada (0-4095)        */
static Brightness brightness_1    = LIGHT_MAX_BRIGHTNESS;
static uint32_t   lastReadTick  = 0;

/* ------------------------------------------------------------------ */
/* Funciones privadas                                                  */
/* ------------------------------------------------------------------ */

/* Selecciona el canal de la LDR, hace una conversión y la devuelve */
static uint16_t readLdr(void)
{
    // ADC_ChannelConfTypeDef config = {0};
    // uint16_t value = rawValue;   /* si falla, se mantiene la anterior */

    // config.Channel      = LIGHT_ADC_CHANNEL;
    // config.Rank         = 1;
    // config.SamplingTime = ADC_SAMPLETIME_84CYCLES;
    // HAL_ADC_ConfigChannel(&hadc1, &config);

    // HAL_ADC_Start(&hadc1);
    // if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
    // {
    //     value = (uint16_t)HAL_ADC_GetValue(&hadc1);
    // }
    // HAL_ADC_Stop(&hadc1);

    // return value;

    uint16_t value;

    __disable_irq();
    value = adc_dma_buf[LIGHT_DMA_INDEX_LDR];
    __enable_irq();

    return value;

}

/* Pasa la lectura a "cantidad de luz" (0 = oscuro, 4095 = mucha luz) */
static uint16_t rawToLight(uint16_t raw)
{
#if LIGHT_LDR_TO_VCC
    return raw;
#else
    return (uint16_t)(LIGHT_ADC_MAX - raw);
#endif
}


/* Convierte luz (0-4095) a brillo (MIN-MAX %) de forma lineal */
static Brightness lightToBrightness(uint16_t light)
{
    uint32_t range = LIGHT_MAX_BRIGHTNESS - LIGHT_MIN_BRIGHTNESS;

    // return (Brightness)(LIGHT_MIN_BRIGHTNESS +
    //                     ((uint32_t)light * range) / LIGHT_ADC_MAX);

    if (light <= LIGHT_RAW_MIN)
        {
            return (Brightness)LIGHT_MIN_BRIGHTNESS;
        }
    
    if (light >= LIGHT_RAW_MAX)
    {
        return (Brightness)LIGHT_MAX_BRIGHTNESS;
    }

    uint32_t span = LIGHT_RAW_MAX - LIGHT_RAW_MIN;
    
return (Brightness)(LIGHT_MIN_BRIGHTNESS +
                        (((uint32_t)(light - LIGHT_RAW_MIN) * range) / span));


}

/* ------------------------------------------------------------------ */
/* Funciones públicas                                                  */
/* ------------------------------------------------------------------ */

void Light_Init(void)
{
    rawValue_1      = readLdr();
    filteredLight_1 = rawToLight(rawValue_1);
    brightness_1    = lightToBrightness(filteredLight_1);
    lastReadTick  = HAL_GetTick();

}

void Light_Update(void)
{
    if ((HAL_GetTick() - lastReadTick) < LIGHT_PERIOD_MS)
    {
        return;
    }
    lastReadTick = HAL_GetTick();

    rawValue_1 = readLdr();

    /* Filtro de media móvil exponencial: 3/4 valor anterior +
       1/4 valor nuevo. Evita que el brillo parpadee por ruido. */
    filteredLight_1 = (uint16_t)((3U * filteredLight_1 + rawToLight(rawValue_1)) / 4U);
    
    brightness_1 = lightToBrightness(filteredLight_1);

    //LED_SetBrightness(brightness);

}

Brightness Light_GetBrightness(void)
{
    return brightness_1;
}

uint16_t Light_GetRawValue(void)
{
    return rawValue_1;
}

