#include "main.h"
#include "sound.h"

/* Handle del TIM1 creado por CubeMX en main.c */
extern TIM_HandleTypeDef htim1;

/* ------------------------------------------------------------------ */
/* Configuración (cambiar aquí si el hardware es distinto)             */
/* ------------------------------------------------------------------ */

/*
 * 1 = buzzer PASIVO: necesita una onda cuadrada y suena a la frecuencia
 *     de esa onda -> cada nota cambia el periodo del PWM.
 * 0 = buzzer ACTIVO: suena solo con darle tensión -> la salida se pone
 *     a nivel alto fijo y todas las notas suenan igual (solo cambia
 *     el ritmo).
 */
#define SOUND_BUZZER_PASSIVE   1

/*
 * El TIM1 cuenta a 1 MHz: 96 MHz / (Prescaler 95 + 1) = 1 MHz.
 * Así, periodo en cuentas = 1.000.000 / frecuencia.
 */
#define SOUND_TIMER_CLOCK_HZ   1000000UL

/* ARR que deja CubeMX (999 -> 1 kHz); se usa en modo buzzer activo */
#define SOUND_DEFAULT_ARR      999U

/* Notas (Hz) */
#define NOTE_SILENCE  0U
#define NOTE_C4     262U
#define NOTE_E4     330U
#define NOTE_G4     392U
#define NOTE_C5     523U
#define NOTE_E5     659U
#define NOTE_G5     784U
#define NOTE_C6    1047U

/* Una nota de una melodía: frecuencia y duración */
typedef struct
{
    uint16_t frequency;   /* Hz, 0 = silencio */
    uint16_t durationMs;  /* ms */
} SoundNote;

/* Melodía de victoria: Do-Mi-Sol-Do agudo, acabando en nota larga */
static const SoundNote melodyWon[] =
{
    { NOTE_C5,  150 }, { NOTE_SILENCE, 30 },
    { NOTE_E5,  150 }, { NOTE_SILENCE, 30 },
    { NOTE_G5,  150 }, { NOTE_SILENCE, 30 },
    { NOTE_C6,  450 },
};

/* Melodía de derrota: Sol-Mi-Do grave, descendente y lenta */
static const SoundNote melodyGameOver[] =
{
    { NOTE_G4,  300 }, { NOTE_SILENCE, 50 },
    { NOTE_E4,  300 }, { NOTE_SILENCE, 50 },
    { NOTE_C4,  700 },
};

#define MELODY_LENGTH(m)  ((uint8_t)(sizeof(m) / sizeof((m)[0])))

/* Nota suelta usada por Sound_Play() */
static SoundNote singleNote;

/* ------------------------------------------------------------------ */
/* Variables internas                                                  */
/* ------------------------------------------------------------------ */
static const SoundNote *currentMelody = NULL;  /* melodía que suena     */
static uint8_t  melodyLength  = 0;             /* nº de notas           */
static uint8_t  noteIndex     = 0;             /* nota actual           */
static uint32_t noteStartTick = 0;             /* cuándo empezó la nota */
static bool     playing       = false;
static bool     played        = false;

/* ------------------------------------------------------------------ */
/* Funciones privadas                                                  */
/* ------------------------------------------------------------------ */

/* Pone la salida del buzzer a la frecuencia indicada (0 = silencio) */
static void setTone(uint16_t frequency)
{
    if (frequency == NOTE_SILENCE)
    {
        /* Pulso 0 -> la salida PWM queda siempre a nivel bajo */
        __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
        return;
    }

#if SOUND_BUZZER_PASSIVE
    /* Periodo en cuentas de 1 us; ciclo de trabajo del 50 % */
    uint32_t period = SOUND_TIMER_CLOCK_HZ / frequency;

    __HAL_TIM_SET_AUTORELOAD(&htim1, period - 1U);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, period / 2U);
    /* Reinicia la cuenta para que el nuevo periodo empiece ya */
    __HAL_TIM_SET_COUNTER(&htim1, 0);
#else
    /* Buzzer activo: salida siempre a nivel alto (pulso > ARR) */
    __HAL_TIM_SET_AUTORELOAD(&htim1, SOUND_DEFAULT_ARR);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, SOUND_DEFAULT_ARR + 1U);
#endif
}

/* Empieza a reproducir una melodía desde su primera nota */
static void startMelody(const SoundNote *melody, uint8_t length)
{
    currentMelody = melody;
    melodyLength  = length;
    noteIndex     = 0;
    noteStartTick = HAL_GetTick();
    playing       = true;
    played        = false;

    setTone(currentMelody[0].frequency);
}

/* ------------------------------------------------------------------ */
/* Funciones públicas                                                  */
/* ------------------------------------------------------------------ */

void Sound_Init(void)
{
    currentMelody = NULL;
    melodyLength  = 0;
    noteIndex     = 0;
    playing       = false;
    played        = false;

    setTone(NOTE_SILENCE);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
}

void Sound_Update(void)
{
    if (!playing)
    {
        return;
    }

    /* ¿Ha terminado la nota actual? */
    if ((HAL_GetTick() - noteStartTick) >= currentMelody[noteIndex].durationMs)
    {
        noteIndex++;

        if (noteIndex >= melodyLength)
        {
            /* Fin de la melodía */
            Sound_Stop();
            played = true;
        }
        else
        {
            noteStartTick = HAL_GetTick();
            setTone(currentMelody[noteIndex].frequency);
        }
    }
}

void Sound_Play(uint16_t frequency, uint32_t duration)
{
    singleNote.frequency  = frequency;
    singleNote.durationMs = (duration > 0xFFFFU) ? 0xFFFFU : (uint16_t)duration;

    startMelody(&singleNote, 1);
}

void Sound_Play_Won(void)
{
    startMelody(melodyWon, MELODY_LENGTH(melodyWon));
}

void Sound_Play_GameOver(void)
{
    startMelody(melodyGameOver, MELODY_LENGTH(melodyGameOver));
}

void Sound_Stop(void)
{
    setTone(NOTE_SILENCE);
    playing = false;
}

bool Sound_GetPlaying(void)
{
    /* Se avanza aquí también para que funcione aunque el
       Coordinator todavía no llame a Sound_Update() */
    Sound_Update();
    return playing;
}

bool Sound_GetPlayed(void)
{
    return played;
}

void Sound_SetPlayed(bool newPlayed)
{
    played = newPlayed;
}
