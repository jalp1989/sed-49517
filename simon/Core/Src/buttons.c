#include "buttons.h"
#include "main.h"
#include "sequence.h"

/* Definición de botones (pines y puertos según tu main.c) */
//button buttonRojo     = {0U, Boton_rojo_Pin, Boton_rojo_GPIO_Port, 0U, 0U};
//button buttonVerde     = {0U, Boton_verde_Pin, Boton_verde_GPIO_Port, 0U, 0U};
//button buttonAzul = {0U, Boton_azul_Pin, Boton_azul_GPIO_Port, 0U, 0U};
//button buttonNaranja = {0U, Boton_naranja_Pin, Boton_naranja_GPIO_Port, 0U, 0U};
button buttonRojo     = {0U, Boton_rojo_Pin, GPIOB, 0U, 0U};
button buttonVerde     = {0U, Boton_verde_Pin, GPIOB, 0U, 0U};
button buttonAzul = {0U, Boton_azul_Pin, GPIOB, 0U, 0U};
button buttonNaranja = {0U, Boton_naranja_Pin, GPIOB, 0U, 0U};

button buttonStart   = {0U, Boton_start_Pin, Boton_start_GPIO_Port, 0U, 0U};
//button buttonStart   = {0U, reserva_Pin, reserva_GPIO_Port, 0U, 0U};

button buttonReset   = {0U, Boton_reset_Pin, Boton_reset_GPIO_Port, 0U, 0U};

ButtonRegister button_register;

//boole marca1;

void buttons_EXTI_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == buttonRojo.pin) {
    buttonRojo.flag = 1U;
  }
  if (GPIO_Pin == buttonVerde.pin) {
    buttonVerde.flag = 1U;
  }
  if (GPIO_Pin == buttonAzul.pin) {
    buttonAzul.flag = 1U;
  }
  if (GPIO_Pin == buttonNaranja.pin) {
    buttonNaranja.flag = 1U;
  }
  if (GPIO_Pin == buttonStart.pin) {
    buttonStart.flag = 1U;
    //marca1=true;
  }
  if (GPIO_Pin == buttonReset.pin) {
    //buttonReset.flag = 1U;
  }
}

uint8_t debouncer(button* b)
{
  if (b == NULL || !b->flag) {
    return 0U;
  }

  if (HAL_GPIO_ReadPin(b->port, b->pin) == GPIO_PIN_SET)
  {
    uint32_t now = HAL_GetTick();
    if ((now - b->lastDebounceTime) > DEBOUNCE_MS) {
      b->lastDebounceTime = now;
      b->counter++;
      if (b->counter >= DEBOUNCE_COUNTS) {
        b->counter = 0U;
        b->flag = 0U;
        return 1U;
      }
    }
    return 0U;
  }

  b->flag = 0U;
  b->counter = 0U;
  return 0U;
}

void button_register_init(ButtonRegister* reg)
{
  if (reg == NULL) {
    return;
  }
  reg->n_pulsaciones = 0U;
  for (uint32_t i = 0U; i < SEQUENCE_MAX_LENGTH; i++) {
    reg->registro[i] = 8U;
  }
}

void button_register_add(ButtonRegister* reg, SimonColor color)
{
  if (reg == NULL) {
    return;
  }
  if (reg->n_pulsaciones < SEQUENCE_MAX_LENGTH) {
    reg->registro[reg->n_pulsaciones] = color;
    reg->n_pulsaciones++;
  }
}

void buttons_init(void)
{
  button_register_init(&button_register);
}
