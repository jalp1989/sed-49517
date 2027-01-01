#include "main.h"
#include "led.h"
#include "sound.h"

/* Handle del TIM4 creado por CubeMX en main.c */
extern TIM_HandleTypeDef htim4;
extern volatile uint16_t adc_dma_buf[];
/* ------------------------------------------------------------------ */
/* Configuración                                                       */
/* ------------------------------------------------------------------ */

#define LED_NUM_COLORS       4U
#define LED_MAX_BRIGHTNESS   100U


//Alumbra leds al pulsar


#define LED_GREEN_PORT          GPIOD
#define LED_GREEN_PIN           GPIO_PIN_12   /* Verde  - Eje X */
#define LED_YELLOW_PORT         GPIOD
#define LED_YELLOW_PIN          GPIO_PIN_13   /* Naranja - Eje Y */
#define LED_RED_PORT            GPIOD
#define LED_RED_PIN             GPIO_PIN_14   /* Rojo   - Eje Z */
#define LED_BLUE_PORT           GPIOD
#define LED_BLUE_PIN            GPIO_PIN_15   /* naranja   - Eje Z */

//POT
#define LED_DMA_INDEX_POT       0U //NO MODIFICAR OK
#define LED_ADC_MAX_POT         4095U   // ADC de 12 bits OK

/* Cada cuánto se lee la LDR (ms) */
#define LED_PERIOD_MS       100U //OK

/* Rango de tiempos de la secuencia (ms):
   - Potenciómetro al mínimo (0)   -> secuencia lenta (más fácil)
   - Potenciómetro al máximo (4095) -> secuencia rápida (más difícil) */
#define DIFF_ON_TIME_MAX_MS   1400U // antes 900U
#define DIFF_ON_TIME_MIN_MS   220U //NEW

#define DIFF_OFF_TIME_MAX_MS  600U  // antes 350U
#define DIFF_OFF_TIME_MIN_MS  90U //NEW


/* Canal del TIM4 de cada color, en el orden de SimonColor:
   RED = 0, GREEN = 1, BLUE = 2, YELLOW = 3 */
static const uint32_t colorChannel[LED_NUM_COLORS] =
{
    TIM_CHANNEL_3,   /* SIMON_COLOR_RED    -> PD14 rojo    */
    TIM_CHANNEL_1,   /* SIMON_COLOR_GREEN  -> PD12 verde   */
    TIM_CHANNEL_4,   /* SIMON_COLOR_BLUE   -> PD15 azul    */
    TIM_CHANNEL_2,   /* SIMON_COLOR_YELLOW -> PD13 naranja */
};

/* Fases de la secuencia */
typedef enum
{
    PHASE_ON = 0,   /* color encendido   */
    PHASE_OFF       /* pausa entre colores */
} LedPhase;

/* ------------------------------------------------------------------ */
/* Variables internas                                                  */
/* ------------------------------------------------------------------ */
static Brightness        brightness   = LED_MAX_BRIGHTNESS;
static bool              ledIsOn      = false;   /* hay un LED encendido */
static SimonColor        litColor     = SIMON_COLOR_RED;

static const SimonColor *playColors   = NULL;
static uint8_t           playLength   = 0;
static uint8_t           playIndex    = 0;
static uint32_t          onTime       = 0;
static uint32_t          offTime      = 0;
static uint32_t          phaseStart   = 0;
static LedPhase          phase        = PHASE_ON;
static bool              playing      = false;
static bool              played       = false;

//POT
static uint32_t        lastReadTick  = 0;
static uint16_t        rawValue_0      = 0;
static uint16_t        filteredValue_0 = 0;
static uint32_t        onTimeMs_0      = DIFF_ON_TIME_MAX_MS;
static uint32_t        offTimeMs_0     = DIFF_OFF_TIME_MAX_MS;
static DifficultyLevel level_0         = DIFFICULTY_EASY;


//prototipos
static uint16_t readPot(void);
static void recalculateFromFiltered(void);

/* ------------------------------------------------------------------ */
/* Funciones privadas                                                  */
/* ------------------------------------------------------------------ */

/* Pulso del PWM que corresponde al brillo actual.
   Se lee el ARR del timer, así vale con cualquier configuración. */
static uint32_t brightnessToPulse(void)
{
    uint32_t arr = __HAL_TIM_GET_AUTORELOAD(&htim4);

    return ((arr + 1U) * brightness) / LED_MAX_BRIGHTNESS;
}

/* Comprueba que el color es uno de los 4 válidos */
static bool isValidColor(SimonColor color)
{
    return ((uint32_t)color < LED_NUM_COLORS);
}

/* ------------------------------------------------------------------ */
/* Funciones públicas                                                  */
/* ------------------------------------------------------------------ */



void LED_AllOff(void)
{
    uint8_t i;

    for (i = 0; i < LED_NUM_COLORS; i++)
    {
        __HAL_TIM_SET_COMPARE(&htim4, colorChannel[i], 0);
    }
    ledIsOn = false;
    Sound_ColorOff();
}

void LED_ShowColor(SimonColor color)
{
    if (!isValidColor(color))
    {
        return;
    }

    LED_AllOff();
    __HAL_TIM_SET_COMPARE(&htim4, colorChannel[color], brightnessToPulse());
    litColor = color;
    ledIsOn  = true;
    Sound_ColorOn(color);
}

void LED_SetBrightness(Brightness newBrightness)
{
    if (newBrightness > LED_MAX_BRIGHTNESS)
    {
        newBrightness = LED_MAX_BRIGHTNESS;
    }
    brightness = newBrightness;

    /* Si hay un LED encendido, se le aplica el brillo nuevo ya */
    if (ledIsOn)
    {
        __HAL_TIM_SET_COMPARE(&htim4, colorChannel[litColor], brightnessToPulse());
    }
}

bool LED_PlayColors(const SimonColor *colors, uint8_t length,
                    uint32_t onTimeMs, uint32_t offTimeMs)
{
    if (playing || colors == NULL || length == 0)
    {
        return false;
    }

    playColors = colors;
    playLength = length;
    playIndex  = 0;
    onTime     = onTimeMs;
    offTime    = offTimeMs;
    playing    = true;
    played     = false;

    /* Primer color encendido */
    phase      = PHASE_ON;
    phaseStart = HAL_GetTick();
    LED_ShowColor(playColors[0]);

    return true;
}

void LED_Update(void)
{
    uint32_t elapsed;

    if ((HAL_GetTick() - lastReadTick) >= LED_PERIOD_MS)
    {
    lastReadTick = HAL_GetTick();
    rawValue_0 = readPot();
    /* Filtro EMA 3/4 + 1/4 como en light.c */
    filteredValue_0 = (uint16_t)((3U * filteredValue_0 + rawValue_0) / 4U);
    recalculateFromFiltered();
    }

    if (!playing)
    {
        return;
    }

    elapsed = HAL_GetTick() - phaseStart;

    if (phase == PHASE_ON)
    {
        if (elapsed >= onTime)
        {
            /* Termina el color: apagar y empezar la pausa */
            LED_AllOff();
            phase      = PHASE_OFF;
            phaseStart = HAL_GetTick();
        }
    }
    else /* PHASE_OFF */
    {
        if (elapsed >= offTime)
        {
            playIndex++;

            if (playIndex >= playLength)
            {
                /* Fin de la secuencia */
                playing = false;
                played  = true;
            }
            else
            {
                /* Siguiente color */
                phase      = PHASE_ON;
                phaseStart = HAL_GetTick();
                LED_ShowColor(playColors[playIndex]);
            }
        }
    }

}

bool LED_GetPlaying(void)
{
    /* Se avanza aquí también para que funcione aunque el
       Coordinator no llame a LED_Update() */
    //LED_Update(); lo comento porque ya lo invoco el update de coordinator
    return playing;
}

bool LED_GetPlayed(void)
{
    return played;
}

void LED_SetPlayed(bool newPlayed)
{
    played = newPlayed;
}

static uint16_t readPot(void)
{
 uint16_t value;

    __disable_irq();
    value = adc_dma_buf[LED_DMA_INDEX_POT];
    __enable_irq();

    return value;
}

static uint32_t rawToTime(uint16_t val, uint32_t maxMs, uint32_t minMs)
{
    uint32_t span = maxMs - minMs;
    return maxMs - (((uint32_t)val * span) / LED_ADC_MAX_POT);
}

static DifficultyLevel computeLevel(uint16_t val)
{
    /* Pequeña histéresis para evitar rebotes entre niveles */
    const uint16_t margin = 80U;

    switch (level_0)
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
    return level_0;
}

static void recalculateFromFiltered(void)
{
    onTimeMs_0  = rawToTime(filteredValue_0, DIFF_ON_TIME_MAX_MS, DIFF_ON_TIME_MIN_MS);
    offTimeMs_0 = rawToTime(filteredValue_0, DIFF_OFF_TIME_MAX_MS, DIFF_OFF_TIME_MIN_MS);
    level_0     = computeLevel(filteredValue_0);
}

//POT
uint16_t LED_GetRawValue_0(void)
{
    return rawValue_0;
}

DifficultyLevel LED_GetLevel_0(void)
{
    return level_0;
}

uint32_t LED_GetOnTimeMs_0(void)
{
    return onTimeMs_0;
}

uint32_t LED_GetOffTimeMs_0(void)
{
    return offTimeMs_0;
}

void LED_Init(void)
{
    uint8_t i;
    lastReadTick = HAL_GetTick();

    brightness = LED_MAX_BRIGHTNESS;
    playing    = false;
    played     = false;

    for (i = 0; i < LED_NUM_COLORS; i++)
    {
        __HAL_TIM_SET_COMPARE(&htim4, colorChannel[i], 0);
        HAL_TIM_PWM_Start(&htim4, colorChannel[i]);
    }
    ledIsOn = false;

    rawValue_0      = readPot();
    filteredValue_0 = rawValue_0;
    recalculateFromFiltered();

}
// void Led_TurnOnOneColor(SimonColor Color)
// {
//     if (Color == SIMON_COLOR_RED)
//     {
//     HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, GPIO_PIN_SET);
//     }
//     if (Color == SIMON_COLOR_GREEN)
//     {
//     HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, GPIO_PIN_SET);
//     }
//     if (Color == SIMON_COLOR_BLUE)
//     {
//     HAL_GPIO_WritePin(LED_BLUE_PORT, LED_BLUE_PIN, GPIO_PIN_SET);
//     }
//     if (Color == SIMON_COLOR_YELLOW)
//     {
//     HAL_GPIO_WritePin(LED_YELLOW_PORT, LED_YELLOW_PIN, GPIO_PIN_SET);
//     }
// }

// void Led_TurnOffOneColor(SimonColor Color)
// {
//     if (Color == SIMON_COLOR_RED)
//     {
//     HAL_GPIO_WritePin(LED_RED_PORT, LED_RED_PIN, GPIO_PIN_RESET);
//     }
//     if (Color == SIMON_COLOR_GREEN)
//     {
//     HAL_GPIO_WritePin(LED_GREEN_PORT, LED_GREEN_PIN, GPIO_PIN_RESET);
//     }
//     if (Color == SIMON_COLOR_BLUE)
//     {
//     HAL_GPIO_WritePin(LED_BLUE_PORT, LED_BLUE_PIN, GPIO_PIN_RESET);
//     }
//     if (Color == SIMON_COLOR_YELLOW)
//     {
//     HAL_GPIO_WritePin(LED_YELLOW_PORT, LED_YELLOW_PIN, GPIO_PIN_RESET);
//     }
// }
