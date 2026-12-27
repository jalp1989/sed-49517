#include "main.h"
#include "difficulty.h"

/* Handle del ADC creado por CubeMX en main.c.
   Si compartes hadc1 con light.c, asegúrate de usar canales distintos
   y no llamar a ambos a la vez desde interrupciones. */
extern ADC_HandleTypeDef hadc1;

/* ------------------------------------------------------------------ */
/* Configuración                                                       */
/* ------------------------------------------------------------------ */

/* Cambia este canal al pin donde conectes el cursor del potenciómetro */
#define DIFF_ADC_CHANNEL      ADC_CHANNEL_12
#define DIFF_ADC_MAX          4095U   /* ADC de 12 bits */

/* Intervalo de muestreo del potenciómetro (ms) */
#define DIFF_PERIOD_MS        100U

/* Rango de tiempos de la secuencia (ms):
   - Potenciómetro al mínimo (0)   -> secuencia lenta (más fácil)
   - Potenciómetro al máximo (4095) -> secuencia rápida (más difícil) */
#define DIFF_ON_TIME_MAX_MS   900U
#define DIFF_ON_TIME_MIN_MS   220U

#define DIFF_OFF_TIME_MAX_MS  350U
#define DIFF_OFF_TIME_MIN_MS  90U

/* ------------------------------------------------------------------ */
/* Variables internas                                                  */
/* ------------------------------------------------------------------ */
static uint16_t        rawValue      = 0;
static uint16_t        filteredValue = 0;
static uint32_t        lastReadTick  = 0;
static uint32_t        onTimeMs      = DIFF_ON_TIME_MAX_MS;
static uint32_t        offTimeMs     = DIFF_OFF_TIME_MAX_MS;
static DifficultyLevel level         = DIFFICULTY_EASY;

/* ------------------------------------------------------------------ */
/* Funciones privadas                                                  */
/* ------------------------------------------------------------------ */

static uint16_t readPot(void)
{
    ADC_ChannelConfTypeDef config = {0};
    uint16_t value = rawValue;

    config.Channel      = DIFF_ADC_CHANNEL;
    config.Rank         = 1;
    config.SamplingTime = ADC_SAMPLETIME_84CYCLES;

    if (HAL_ADC_ConfigChannel(&hadc1, &config) != HAL_OK)
    {
        return value;
    }

    if (HAL_ADC_Start(&hadc1) != HAL_OK)
    {
        return value;
    }

    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
    {
        value = (uint16_t)HAL_ADC_GetValue(&hadc1);
    }

    HAL_ADC_Stop(&hadc1);
    return value;
}

static uint32_t mapRangeDesc(uint16_t val, uint32_t maxMs, uint32_t minMs)
{
    uint32_t span = maxMs - minMs;
    return maxMs - (((uint32_t)val * span) / DIFF_ADC_MAX);
}

static DifficultyLevel computeLevel(uint16_t val)
{
    /* Pequeña histéresis para evitar rebotes entre niveles */
    const uint16_t margin = 80U;

    switch (level)
    {
        case DIFFICULTY_EASY:
            if (val >= (1024U + margin)) return DIFFICULTY_MEDIUM;
            break;
        case DIFFICULTY_MEDIUM:
            if (val <  (1024U - margin)) return DIFFICULTY_EASY;
            if (val >= (2048U + margin)) return DIFFICULTY_HARD;
            break;
        case DIFFICULTY_HARD:
            if (val <  (2048U - margin)) return DIFFICULTY_MEDIUM;
            if (val >= (3072U + margin)) return DIFFICULTY_EXTREME;
            break;
        case DIFFICULTY_EXTREME:
            if (val <  (3072U - margin)) return DIFFICULTY_HARD;
            break;
        default:
            break;
    }
    return level;
}

static void recalculateFromFiltered(void)
{
    onTimeMs  = mapRangeDesc(filteredValue, DIFF_ON_TIME_MAX_MS, DIFF_ON_TIME_MIN_MS);
    offTimeMs = mapRangeDesc(filteredValue, DIFF_OFF_TIME_MAX_MS, DIFF_OFF_TIME_MIN_MS);
    level     = computeLevel(filteredValue);
}

/* ------------------------------------------------------------------ */
/* Funciones públicas                                                  */
/* ------------------------------------------------------------------ */

void Difficulty_Init(void)
{
    rawValue      = readPot();
    filteredValue = rawValue;
    lastReadTick  = HAL_GetTick();
    recalculateFromFiltered();
}

void Difficulty_Update(void)
{
    if ((HAL_GetTick() - lastReadTick) < DIFF_PERIOD_MS)
    {
        return;
    }
    lastReadTick = HAL_GetTick();

    rawValue = readPot();

    /* Filtro EMA 3/4 + 1/4 como en light.c */
    filteredValue = (uint16_t)((3U * filteredValue + rawValue) / 4U);

    recalculateFromFiltered();
}

uint16_t Difficulty_GetRawValue(void)
{
    return rawValue;
}

DifficultyLevel Difficulty_GetLevel(void)
{
    return level;
}

uint32_t Difficulty_GetOnTimeMs(void)
{
    return onTimeMs;
}

uint32_t Difficulty_GetOffTimeMs(void)
{
    return offTimeMs;
}