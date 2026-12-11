/*
 * task_control_interface.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 */

#ifndef TASK_CONTROL_INTERFACE_H_
#define TASK_CONTROL_INTERFACE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdint.h>
#include <stdbool.h>

/********************** external functions declaration ***********************/
/* enable = false apaga resistencias y ventilador de inmediato */
extern void task_control_set(bool enable, uint16_t setpoint_c, uint8_t heat_mode);
extern void task_control_off(void);
/* true una vez que la temperatura llegó al setpoint (se resetea con set/off) */
extern bool task_control_setpoint_reached(void);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_CONTROL_INTERFACE_H_ */

/********************** end of file ******************************************/
