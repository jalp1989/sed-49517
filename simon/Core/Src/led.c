#include "main.h"
#include "led.h"

/* Handle del TIM4 creado por CubeMX en main.c */
extern TIM_HandleTypeDef htim4;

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

void LED_Init(void)
{
    uint8_t i;

    brightness = LED_MAX_BRIGHTNESS;
    playing    = false;
    played     = false;

    for (i = 0; i < LED_NUM_COLORS; i++)
    {
        __HAL_TIM_SET_COMPARE(&htim4, colorChannel[i], 0);
        HAL_TIM_PWM_Start(&htim4, colorChannel[i]);
    }
    ledIsOn = false;
}

void LED_AllOff(void)
{
    uint8_t i;

    for (i = 0; i < LED_NUM_COLORS; i++)
    {
        __HAL_TIM_SET_COMPARE(&htim4, colorChannel[i], 0);
    }
    ledIsOn = false;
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