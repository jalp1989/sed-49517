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

/* Notas (Hz). La S es sostenido */
#define NOTE_SILENCE  0U
#define NOTE_G4     392U
#define NOTE_A4     440U
#define NOTE_B4     494U
#define NOTE_C5     523U
#define NOTE_D5     587U
#define NOTE_DS5    622U
#define NOTE_E5     659U
#define NOTE_F5     698U
#define NOTE_FS5    740U
#define NOTE_G5     784U
#define NOTE_GS5    831U
#define NOTE_A5     880U
#define NOTE_AS5    932U
#define NOTE_B5     988U
#define NOTE_C6    1047U
#define NOTE_D6    1175U
#define NOTE_E6    1319U
#define NOTE_F6    1397U
#define NOTE_G6    1568U

/* Una nota de una melodía: frecuencia y duración */
typedef struct
{
    uint16_t frequency;   /* Hz, 0 = silencio */
    uint16_t durationMs;  /* ms */
} SoundNote;

/* Al encender la placa: Pac-Man */
static const SoundNote melodyPacman[] =
{
    { NOTE_B4, 110 }, { NOTE_SILENCE, 20 }, { NOTE_B5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_FS5, 110 },
    { NOTE_SILENCE, 20 }, { NOTE_DS5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_B5, 45 },
    { NOTE_SILENCE, 20 }, { NOTE_FS5, 175 }, { NOTE_SILENCE, 20 }, { NOTE_DS5, 240 },
    { NOTE_SILENCE, 20 }, { NOTE_C5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 110 },
    { NOTE_SILENCE, 20 }, { NOTE_G5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_E5, 110 },
    { NOTE_SILENCE, 20 }, { NOTE_C6, 45 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 175 },
    { NOTE_SILENCE, 20 }, { NOTE_E5, 240 }, { NOTE_SILENCE, 20 }, { NOTE_B4, 110 },
    { NOTE_SILENCE, 20 }, { NOTE_B5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_FS5, 110 },
    { NOTE_SILENCE, 20 }, { NOTE_DS5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_B5, 45 },
    { NOTE_SILENCE, 20 }, { NOTE_FS5, 175 }, { NOTE_SILENCE, 20 }, { NOTE_DS5, 240 },
    { NOTE_SILENCE, 20 }, { NOTE_DS5, 45 }, { NOTE_SILENCE, 20 }, { NOTE_E5, 45 },
    { NOTE_SILENCE, 20 }, { NOTE_F5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_F5, 45 },
    { NOTE_SILENCE, 20 }, { NOTE_FS5, 45 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 110 },
    { NOTE_SILENCE, 20 }, { NOTE_G5, 45 }, { NOTE_SILENCE, 20 }, { NOTE_GS5, 45 },
    { NOTE_SILENCE, 20 }, { NOTE_A5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_B5, 240 },
};

/* Al pulsar start: a la carga */
static const SoundNote melodyStart[] =
{
    { NOTE_SILENCE, 300 }, { NOTE_G4, 130 }, { NOTE_SILENCE, 20 }, { NOTE_C5, 130 },
    { NOTE_SILENCE, 20 }, { NOTE_E5, 130 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 280 },
    { NOTE_SILENCE, 20 }, { NOTE_E5, 130 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 580 },
    { NOTE_SILENCE, 500 },
};

/* Nivel 1: moneda de Mario */
static const SoundNote melodyMoneda[] =
{
    { NOTE_SILENCE, 250 }, { NOTE_B5, 60 }, { NOTE_SILENCE, 20 }, { NOTE_E6, 380 },
    { NOTE_SILENCE, 400 },
};

/* Nivel 2: Super Mario Bros */
static const SoundNote melodyMarioBros[] =
{
    { NOTE_SILENCE, 250 }, { NOTE_E5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_E5, 110 },
    { NOTE_SILENCE, 150 }, { NOTE_E5, 110 }, { NOTE_SILENCE, 150 }, { NOTE_C5, 110 },
    { NOTE_SILENCE, 20 }, { NOTE_E5, 110 }, { NOTE_SILENCE, 150 }, { NOTE_G5, 240 },
    { NOTE_SILENCE, 280 }, { NOTE_G4, 370 }, { NOTE_SILENCE, 400 },
};

/* Nivel 3: Tetris */
static const SoundNote melodyTetris[] =
{
    { NOTE_SILENCE, 250 }, { NOTE_E6, 300 }, { NOTE_SILENCE, 20 }, { NOTE_B5, 140 },
    { NOTE_SILENCE, 20 }, { NOTE_C6, 140 }, { NOTE_SILENCE, 20 }, { NOTE_D6, 300 },
    { NOTE_SILENCE, 20 }, { NOTE_C6, 140 }, { NOTE_SILENCE, 20 }, { NOTE_B5, 140 },
    { NOTE_SILENCE, 20 }, { NOTE_A5, 300 }, { NOTE_SILENCE, 20 }, { NOTE_A5, 140 },
    { NOTE_SILENCE, 20 }, { NOTE_C6, 140 }, { NOTE_SILENCE, 20 }, { NOTE_E6, 300 },
    { NOTE_SILENCE, 20 }, { NOTE_D6, 140 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 140 },
    { NOTE_SILENCE, 20 }, { NOTE_B5, 460 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 140 },
    { NOTE_SILENCE, 20 }, { NOTE_D6, 300 }, { NOTE_SILENCE, 20 }, { NOTE_E6, 300 },
    { NOTE_SILENCE, 20 }, { NOTE_C6, 300 }, { NOTE_SILENCE, 20 }, { NOTE_A5, 300 },
    { NOTE_SILENCE, 20 }, { NOTE_A5, 460 }, { NOTE_SILENCE, 400 },
};

/* Nivel 4: Indiana Jones */
static const SoundNote melodyIndiana[] =
{
    { NOTE_SILENCE, 250 }, { NOTE_E5, 235 }, { NOTE_SILENCE, 20 }, { NOTE_F5, 65 },
    { NOTE_SILENCE, 20 }, { NOTE_G5, 150 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 830 },
    { NOTE_SILENCE, 20 }, { NOTE_D5, 235 }, { NOTE_SILENCE, 20 }, { NOTE_E5, 65 },
    { NOTE_SILENCE, 20 }, { NOTE_F5, 1000 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 235 },
    { NOTE_SILENCE, 20 }, { NOTE_A5, 65 }, { NOTE_SILENCE, 20 }, { NOTE_B5, 150 },
    { NOTE_SILENCE, 20 }, { NOTE_F6, 830 }, { NOTE_SILENCE, 20 }, { NOTE_A5, 235 },
    { NOTE_SILENCE, 20 }, { NOTE_B5, 65 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 320 },
    { NOTE_SILENCE, 20 }, { NOTE_D6, 320 }, { NOTE_SILENCE, 20 }, { NOTE_E6, 660 },
    { NOTE_SILENCE, 400 },
};

/* Nivel 5: Misión Imposible */
static const SoundNote melodyMision[] =
{
    { NOTE_SILENCE, 250 }, { NOTE_G5, 310 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 310 },
    { NOTE_SILENCE, 20 }, { NOTE_AS5, 200 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 200 },
    { NOTE_SILENCE, 20 }, { NOTE_G5, 310 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 310 },
    { NOTE_SILENCE, 20 }, { NOTE_F5, 200 }, { NOTE_SILENCE, 20 }, { NOTE_FS5, 200 },
    { NOTE_SILENCE, 20 }, { NOTE_G5, 310 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 310 },
    { NOTE_SILENCE, 20 }, { NOTE_AS5, 200 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 200 },
    { NOTE_SILENCE, 20 }, { NOTE_G5, 310 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 310 },
    { NOTE_SILENCE, 20 }, { NOTE_F5, 200 }, { NOTE_SILENCE, 20 }, { NOTE_FS5, 200 },
    { NOTE_SILENCE, 20 }, { NOTE_G5, 310 }, { NOTE_SILENCE, 400 },
};

/* Nivel 6: Piratas del Caribe */
static const SoundNote melodyPiratas[] =
{
    { NOTE_SILENCE, 250 }, { NOTE_A4, 130 }, { NOTE_SILENCE, 20 }, { NOTE_C5, 130 },
    { NOTE_SILENCE, 20 }, { NOTE_D5, 280 }, { NOTE_SILENCE, 20 }, { NOTE_D5, 280 },
    { NOTE_SILENCE, 20 }, { NOTE_D5, 130 }, { NOTE_SILENCE, 20 }, { NOTE_E5, 130 },
    { NOTE_SILENCE, 20 }, { NOTE_F5, 280 }, { NOTE_SILENCE, 20 }, { NOTE_F5, 280 },
    { NOTE_SILENCE, 20 }, { NOTE_F5, 130 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 130 },
    { NOTE_SILENCE, 20 }, { NOTE_E5, 280 }, { NOTE_SILENCE, 20 }, { NOTE_E5, 280 },
    { NOTE_SILENCE, 20 }, { NOTE_D5, 130 }, { NOTE_SILENCE, 20 }, { NOTE_C5, 130 },
    { NOTE_SILENCE, 20 }, { NOTE_C5, 130 }, { NOTE_SILENCE, 20 }, { NOTE_D5, 580 },
    { NOTE_SILENCE, 400 },
};

/* Nivel 7: Marcha Imperial */
static const SoundNote melodyImperial[] =
{
    { NOTE_SILENCE, 250 }, { NOTE_G5, 445 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 445 },
    { NOTE_SILENCE, 20 }, { NOTE_G5, 445 }, { NOTE_SILENCE, 20 }, { NOTE_DS5, 290 },
    { NOTE_SILENCE, 20 }, { NOTE_AS5, 135 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 445 },
    { NOTE_SILENCE, 20 }, { NOTE_DS5, 290 }, { NOTE_SILENCE, 20 }, { NOTE_AS5, 135 },
    { NOTE_SILENCE, 20 }, { NOTE_G5, 755 }, { NOTE_SILENCE, 400 },
};

/* Nivel 8: Star Wars */
static const SoundNote melodyStarWars[] =
{
    { NOTE_SILENCE, 250 }, { NOTE_D5, 100 }, { NOTE_SILENCE, 20 }, { NOTE_D5, 100 },
    { NOTE_SILENCE, 20 }, { NOTE_D5, 100 }, { NOTE_SILENCE, 20 }, { NOTE_G5, 700 },
    { NOTE_SILENCE, 20 }, { NOTE_D6, 700 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 100 },
    { NOTE_SILENCE, 20 }, { NOTE_B5, 100 }, { NOTE_SILENCE, 20 }, { NOTE_A5, 100 },
    { NOTE_SILENCE, 20 }, { NOTE_G6, 700 }, { NOTE_SILENCE, 20 }, { NOTE_D6, 340 },
    { NOTE_SILENCE, 20 }, { NOTE_C6, 100 }, { NOTE_SILENCE, 20 }, { NOTE_B5, 100 },
    { NOTE_SILENCE, 20 }, { NOTE_A5, 100 }, { NOTE_SILENCE, 20 }, { NOTE_G6, 700 },
    { NOTE_SILENCE, 20 }, { NOTE_D6, 340 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 100 },
    { NOTE_SILENCE, 20 }, { NOTE_B5, 100 }, { NOTE_SILENCE, 20 }, { NOTE_C6, 100 },
    { NOTE_SILENCE, 20 }, { NOTE_A5, 700 }, { NOTE_SILENCE, 400 },
};

/* Fallo: Mario pierde una vida */
static const SoundNote melodyGameOver[] =
{
    { NOTE_SILENCE, 250 }, { NOTE_B4, 110 }, { NOTE_SILENCE, 20 }, { NOTE_F5, 110 },
    { NOTE_SILENCE, 150 }, { NOTE_F5, 110 }, { NOTE_SILENCE, 20 }, { NOTE_F5, 149 },
    { NOTE_SILENCE, 20 }, { NOTE_E5, 149 }, { NOTE_SILENCE, 20 }, { NOTE_D5, 149 },
    { NOTE_SILENCE, 20 }, { NOTE_C5, 240 },
};

#define MELODY_LENGTH(m)  ((uint8_t)(sizeof(m) / sizeof((m)[0])))

/* Lista de canciones de acierto, una por nivel */
typedef struct
{
    const SoundNote *notes;
    uint8_t length;
} Melody;

static const Melody wonMelodies[] =
{
    { melodyMoneda, MELODY_LENGTH(melodyMoneda) },
    { melodyMarioBros, MELODY_LENGTH(melodyMarioBros) },
    { melodyTetris, MELODY_LENGTH(melodyTetris) },
    { melodyIndiana, MELODY_LENGTH(melodyIndiana) },
    { melodyMision, MELODY_LENGTH(melodyMision) },
    { melodyPiratas, MELODY_LENGTH(melodyPiratas) },
    { melodyImperial, MELODY_LENGTH(melodyImperial) },
    { melodyStarWars, MELODY_LENGTH(melodyStarWars) },
};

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

void Sound_Play_Won(uint8_t level)
{
    uint8_t i = level - 1U;              /* nivel 1 -> canción 0 */

    if (i >= MELODY_LENGTH(wonMelodies))
    {
        i = MELODY_LENGTH(wonMelodies) - 1U;   /* si no hay más, la última */
    }
    startMelody(wonMelodies[i].notes, wonMelodies[i].length);
}

void Sound_Play_Start(void)
{
    startMelody(melodyStart, MELODY_LENGTH(melodyStart));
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

/* Nota de cada color, en el orden de SimonColor */
static const uint16_t colorNote[] =
{
    NOTE_C5,   /* rojo    -> Do */
    NOTE_E5,   /* verde   -> Mi */
    NOTE_G5,   /* azul    -> Sol */
    NOTE_C6,   /* naranja -> Do agudo */
};

void Sound_ColorOn(SimonColor color)
{
    setTone(colorNote[color]);
}

void Sound_ColorOff(void)
{
    setTone(NOTE_SILENCE);
}

void Sound_Play_Intro(void)
{
    startMelody(melodyPacman, MELODY_LENGTH(melodyPacman));
}
