#ifndef BUTTONS_H
#define BUTTONS_H

#include "main.h"
#include <stdint.h>
#include "sequence.h"
#include "project_types.h"

typedef struct {
  volatile uint8_t flag;
  uint16_t pin;
  GPIO_TypeDef* port;
  volatile uint32_t lastDebounceTime;
  uint8_t counter;
} button;

typedef struct {
  SimonColor registro[SEQUENCE_MAX_LENGTH];
  uint32_t n_pulsaciones;
} ButtonRegister;

/*variables del main*/

extern button buttonRojo;
extern button buttonVerde;
extern button buttonAzul;
extern button buttonNaranja;
extern button buttonStart;
extern button buttonReset;

extern ButtonRegister button_register;

/* Funciones de botones y registro */
void buttons_init(void);
uint8_t debouncer(button* b);
void button_register_init(ButtonRegister* reg);
void button_register_add(ButtonRegister* reg, SimonColor color);
void Buttons_EXTI_Callback(uint16_t GPIO_Pin);

#endif /* BUTTONS_H */
