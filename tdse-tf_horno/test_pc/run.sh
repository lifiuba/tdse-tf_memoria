#!/bin/sh
# Simulación en PC de la lógica del horno (sin placa).
# Compila las tareas de app/src contra un HAL simulado (mock/) y corre
# los escenarios de los casos de uso y de las alarmas. Uso: sh test_pc/run.sh
cd "$(dirname "$0")"
A=../app
gcc -Wall -g -fsanitize=address,undefined -Imock -I$A/inc -o sim sim.c \
  $A/src/task_sensor.c $A/src/task_system.c $A/src/task_system_interface.c \
  $A/src/task_actuator.c $A/src/task_actuator_interface.c $A/src/task_adc.c \
  $A/src/task_pwm.c $A/src/task_control.c $A/src/task_ble.c $A/src/task_eeprom.c -lm \
  && ./sim
