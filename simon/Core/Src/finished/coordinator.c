#include "coordinator.h"

#include "simon.h"
#include "sequence.h"
<<<<<<< HEAD:simon/Core/Src/finished/coordinator.c
#include "button_register.h"
//#include "buttons.h"
=======
#include "buttons.h"
>>>>>>> dani/buttons:simon/Core/Src/imcomplete/coordinator.c
#include "difficulty.h"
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


/**
 * @brief Inicializa el coordinador y los módulos.
 */
void Coordinator_Init(void)
{
    Simon_Init();
    Sequence_Init();
<<<<<<< HEAD:simon/Core/Src/finished/coordinator.c
    ButtonRegister_Init();
    //Buttons_Init(); //esta es inicializada por ButtonRegister
=======
    buttons_init();
>>>>>>> dani/buttons:simon/Core/Src/imcomplete/coordinator.c
    Difficulty_Init();
    Light_Init();
    LED_Init();
    Sound_Init();
}


/**
 * @brief Actualiza el coordinador.
 *
 * Ejecuta las operaciones de coordinación del juego.
 */
void Coordinator_Update(void)
{
    LED_Update();
    processGame();

}


/**
 * @brief Consulta el estado actual de Simon y gestiona
 * las acciones correspondientes a cada estado.
 */
static void processGame(void)
{
    SimonState currentState;
    SimonTiming timing;
    int8_t comparisonResult;

    currentState = Simon_GetState();

    switch (currentState)
    {
        case SIMON_STATE_IDLE:

            Sequence_StartNewGame();
            button_init();
            Simon_StartGame();
            sequence_obtained = false;

            if(debouncer(&buttonStart)){
                Simon_StateIncreaser(true);
            }

            break;

        case SIMON_STATE_SHOWING_SEQUENCE:
            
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
                    Difficulty_GetTiming(&timing);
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
            if (debouncer(&buttonRojo)) {
                button_register_add(&button_register, SIMON_COLOR_ROJO);
            }
            if (debouncer(&buttonVerde)) {
                button_register_add(&button_register, SIMON_COLOR_VERDE);
            }
            if (debouncer(&buttonAzul)) {
                button_register_add(&button_register, SIMON_COLOR_AZUL);
            }
            if (debouncer(&buttonNaranja)) {
                button_register_add(&button_register, SIMON_COLOR_NARANJA);
            }

<<<<<<< HEAD:simon/Core/Src/finished/coordinator.c
            if (!ButtonRegister_GetTakingData() &&
                ButtonRegister_GetDataTaken())
            {
                playerSequence = ButtonRegister_GetData();
               
=======
            if(debouncer(&buttonReset)){
                //Simon_reset();
            }
            
            if(button_register.n_pulsaciones >= Sequence_GetLength()){
>>>>>>> dani/buttons:simon/Core/Src/imcomplete/coordinator.c
                Simon_StateIncreaser(true);
                
            }
            break;

        case SIMON_STATE_ROUND_COMPLETED:
<<<<<<< HEAD:simon/Core/Src/finished/coordinator.c
            
            comparisonResult = compareSequences(sequence,playerSequence,Simon_GetLevel());

            if (comparisonResult == -1 || comparisonResult == 1)
            {
                Simon_SetComparisonResult(comparisonResult);
                Simon_StateIncreaser(true);
            }   

=======
            if( resultadoComprarcion = compareSequences(sequence, button_register.registro, Simon_GetLevel()) <= 0){
                Simon_StateIncreaser(true);
            } else {
                Simon_StateIncreaser(true);
            }
>>>>>>> dani/buttons:simon/Core/Src/imcomplete/coordinator.c
            break;

        case SIMON_STATE_GAME_OVER:

        if (!Sound_GetPlaying() && !Sound_GetPlayed())
        {
            Sound_Play_GameOver();
        }

        if (!Sound_GetPlaying() && Sound_GetPlayed())
        {
            Simon_StateIncreaser(true);
            Sound_SetPlayed(false);
        }

            break;

        case SIMON_STATE_GAME_WON:
 
        if (!Sound_GetPlaying() && !Sound_GetPlayed())
        {
            Sound_Play_Won();
        }

        if (!Sound_GetPlaying() && Sound_GetPlayed())
        {
            Simon_StateIncreaser(true);
            Sound_SetPlayed(false);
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