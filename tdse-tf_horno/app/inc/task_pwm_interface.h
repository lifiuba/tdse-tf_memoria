/*
 * task_pwm_interface.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 */

#ifndef TASK_PWM_INTERFACE_H_
#define TASK_PWM_INTERFACE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdbool.h>

/********************** external functions declaration ***********************/
/* Enciende/apaga la luz interna; la intensidad la fija el potenciómetro */
extern void task_pwm_set_light(bool on);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_PWM_INTERFACE_H_ */

/********************** end of file ******************************************/
