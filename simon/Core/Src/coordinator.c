#include "coordinator.h"

#include "simon.h"
#include "sequence.h"
#include "buttons.h"
//#include "difficulty.h"
#include "light.h"
#include "led.h"
#include "sound.h"


/* Variables internas del coordinador */
static SimonColor sequence[SEQUENCE_MAX_LENGTH];
static bool sequence_obtained = false;

/* Funciones privadas */
static void processGame(void);

static int8_t compareSequences(const SimonColor *generatedSequence,
                               const SimonColor *playerSequence,
                               uint8_t length);

static bool secuenciaIniciada;

static uint32_t tiempoObjetivoLedEncendido = 0U;
static bool     LedActivoPorBoton   = false;

static bool     error   = false;

#define TIEMPO_LIMITE_MS  5000U        /* 5 segundos para pulsar */
static uint32_t inicioEspera = 0U;     /* cuando empezo la espera */

static uint8_t nivel_actual;

SimonState estado_actual;
/**
 * @brief Inicializa el coordinador y los módulos.
 */
void Coordinator_Init(void)
{
    Simon_Init();
    Sequence_Init();
    buttons_init();
    LED_Init();
    Sound_Init();
    Light_Init();

    //Difficulty_Init(); //lo dejamos para el final xq led controla brillo
    //que viene de un LDR
    secuenciaIniciada=false;
    Sound_Play_Intro();   /* melodia al encender */
}


/**
 * @brief Actualiza el coordinador.
 *
 * Ejecuta las operaciones de coordinación del juego.
 */
static void Coordinator_Restart(void)
{
    LED_Init();
    Sound_Stop();
    Sound_SetPlayed(false);
    buttons_init();
    LedActivoPorBoton = false;
    sequence_obtained = false;
    secuenciaIniciada = false;

    Simon_Init();
    Sequence_StartNewGame();
    Simon_StartGame();
    Simon_StateIncreaser(true);
    Sound_Play_Start();
}

void Coordinator_Update(void)
{
    if ((Simon_GetState() != SIMON_STATE_IDLE) && debouncer(&buttonStart))
    {
        Coordinator_Restart();
    }

    processGame();
    LED_Update();
    Sound_Update();
    Light_Update(); 
    LED_SetBrightness(Light_GetBrightness());
    //Difficulty_Update(); 

}


/**
 * @brief Consulta el estado actual de Simon y gestiona
 * las acciones correspondientes a cada estado.
 */
static void processGame(void)
{

    SimonTiming timing;
    int8_t comparisonResult;

    estado_actual = Simon_GetState();

    switch (estado_actual)
    {
        case SIMON_STATE_IDLE:
            if(!secuenciaIniciada)
            {
                Sequence_StartNewGame();
                //button_init();
                buttons_init();
                Simon_StartGame();
                sequence_obtained = false;
                secuenciaIniciada =true;
            }

            if(	   (debouncer(&buttonStart) ||
            		debouncer(&buttonRojo)  ||
					debouncer(&buttonVerde) ||
					debouncer(&buttonAzul)  ||
					debouncer(&buttonNaranja)
            		)
            		&& secuenciaIniciada)
            {
                Simon_StateIncreaser(true);
                secuenciaIniciada=false;
                Sound_Play_Start();
            }

            break;

        case SIMON_STATE_SHOWING_SEQUENCE:
            if (Sound_GetPlaying())
            {
                break;      /* espera a que acabe la melodia */
            }
            Sound_SetPlayed(false);
            inicioEspera = HAL_GetTick();

        	nivel_actual = Simon_GetLevel();
            if (sequence_obtained == false)
            {
                if (Sequence_GetSequence(sequence,SEQUENCE_MAX_LENGTH) == true)
                {
                    sequence_obtained = true;
                }
            }

            if (sequence_obtained == true)
            {
                if (!LED_GetPlaying() && !LED_GetPlayed())
                {
                    //Difficulty_GetTiming(&timing);
                    //Cuanto tiempo debo poner como on y cuando debo poner como Off
                    //en ms, por ejemplo 500U es equivalente a 500ms
                    //timing.onTimeMs=500U;
                    //timing.offTimeMs=300U;
                    timing.onTimeMs=LED_GetOnTimeMs_0();
                    timing.offTimeMs=LED_GetOffTimeMs_0();
                    LED_PlayColors(sequence, Simon_GetLevel(),timing.onTimeMs,timing.offTimeMs);
                }

                if (!LED_GetPlaying() && LED_GetPlayed())
                {
                    Simon_StateIncreaser(true);
                    LED_SetPlayed(false);
                    sequence_obtained = false;
                }
            }

            break;


        case SIMON_STATE_WAITING_INPUT:
            // uint32_t ahora = HAL_GetTick();
            // uint32_t captura_tiempo_boton_presionado;
            // uint32_t tiempo_led_permanece_encendido=1000U;
        	nivel_actual = Simon_GetLevel();
            uint32_t ahora = HAL_GetTick();
            const uint32_t tiempoLedEncendido = 300U;
            if (debouncer(&buttonRojo) && !LedActivoPorBoton)
            {
                // captura_tiempo_boton_presionado=HAL_GetTick();
                // Led_TurnOnOneColor(SIMON_COLOR_RED);
            	button_register_add(&button_register, SIMON_COLOR_RED);
                LED_ShowColor(SIMON_COLOR_RED);
                tiempoObjetivoLedEncendido = ahora + tiempoLedEncendido;
                LedActivoPorBoton   = true;

            }
            if (debouncer(&buttonVerde) && !LedActivoPorBoton)
            {
                // captura_tiempo_boton_presionado=HAL_GetTick();
                // Led_TurnOnOneColor(SIMON_COLOR_GREEN);
            	button_register_add(&button_register, SIMON_COLOR_GREEN);
                LED_ShowColor(SIMON_COLOR_GREEN);
                tiempoObjetivoLedEncendido = ahora + tiempoLedEncendido;
                LedActivoPorBoton   = true;

            }
            if (debouncer(&buttonAzul) && !LedActivoPorBoton)
            {
                // captura_tiempo_boton_presionado=HAL_GetTick();
                // Led_TurnOnOneColor(SIMON_COLOR_BLUE);
            	button_register_add(&button_register, SIMON_COLOR_BLUE);
                LED_ShowColor(SIMON_COLOR_BLUE);
                tiempoObjetivoLedEncendido = ahora + tiempoLedEncendido;
                LedActivoPorBoton   = true;

            }
            if (debouncer(&buttonNaranja)&& !LedActivoPorBoton)
            {
                // captura_tiempo_boton_presionado=HAL_GetTick();
                // Led_TurnOnOneColor(SIMON_COLOR_YELLOW);
            	button_register_add(&button_register, SIMON_COLOR_YELLOW);
                LED_ShowColor(SIMON_COLOR_YELLOW);
                tiempoObjetivoLedEncendido = ahora + tiempoLedEncendido;
                LedActivoPorBoton   = true;

            }
            if(debouncer(&buttonReset))
            {
                //Simon_reset();
            }

            // if(ahora>=captura_tiempo_boton_presionado+tiempo_led_permanece_encendido)
            // {
            //     Led_TurnOffOneColor(SIMON_COLOR_RED);
            //     Led_TurnOffOneColor(SIMON_COLOR_GREEN);
            //     Led_TurnOffOneColor(SIMON_COLOR_BLUE);
            //     Led_TurnOffOneColor(SIMON_COLOR_YELLOW);
            // }
            if (LedActivoPorBoton && ((int32_t)(ahora - tiempoObjetivoLedEncendido) >= 0))
            {
                LED_AllOff();
                LedActivoPorBoton = false;
            }

            if (LedActivoPorBoton)
            {
                inicioEspera = ahora;      /* ha pulsado: cronometro a cero */
            }
            else if ((ahora - inicioEspera) >= TIEMPO_LIMITE_MS)
            {
                buttons_init();
                Simon_StateUpdater(true, SIMON_STATE_GAME_OVER);
                break;
            }

            if(((button_register.n_pulsaciones >= Simon_GetLevel()) ||
                (compareSequences(sequence, button_register.registro, (uint8_t)button_register.n_pulsaciones) == -1))
                && !LedActivoPorBoton)
            {
            	LED_AllOff();
            	LedActivoPorBoton = false;
            	Simon_StateIncreaser(true);

           }

            break;

        case SIMON_STATE_ROUND_COMPLETED:
        	nivel_actual = Simon_GetLevel();
            comparisonResult = compareSequences(sequence,button_register.registro,Simon_GetLevel());
            if( comparisonResult == 1)
            {
                Simon_SetComparisonResult(comparisonResult);
                buttons_init();
                Simon_StateIncreaser(true);
            } 
            else if (comparisonResult == -1) 
            {
                Simon_SetComparisonResult(comparisonResult);
                buttons_init();
                Simon_StateIncreaser(true);
            }
            else if (comparisonResult == -99) 
            {
            	error=true;

            }

            break;

        case SIMON_STATE_GAME_OVER:
        	nivel_actual = Simon_GetLevel();
        	if (nivel_actual == Simon_GetLevel())
        	{
            if (!Sound_GetPlaying() && !Sound_GetPlayed())
            {
                Sound_Play_GameOver();
            }

            if (!Sound_GetPlaying() && Sound_GetPlayed())
            {
                Simon_StateIncreaser(true);
                Sound_SetPlayed(false);
            }
        	}
            break;

        case SIMON_STATE_GAME_WON:
        	nivel_actual = Simon_GetLevel();
        	if (nivel_actual == Simon_GetLevel())
        	{
            if (!Sound_GetPlaying() && !Sound_GetPlayed())
            {
                Sound_Play_Won(Simon_GetLevel());
            }

            if (!Sound_GetPlaying() && Sound_GetPlayed())
            {
                Simon_StateIncreaser(true);
                Sound_SetPlayed(false);
            }
        	}
            break;

        default:
            break;
    }
}

static int8_t compareSequences(const SimonColor *generatedSequence,
                               const SimonColor *playerSequence,
                               uint8_t length){
    uint8_t i;
    if (generatedSequence == NULL || playerSequence == NULL || length == 0)
    {
        return -99;//error
    }
    for (i = 0; i < length; i++)
    {
        if (generatedSequence[i] != playerSequence[i])
        {
            return -1;//nok
        }
    }

    return 1;//ok
}
