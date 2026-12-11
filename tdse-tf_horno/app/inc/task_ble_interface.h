/*
 * task_ble_interface.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 */

#ifndef TASK_BLE_INTERFACE_H_
#define TASK_BLE_INTERFACE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdint.h>
#include <stdbool.h>
#include "task_system_attribute.h"	/* recipe_t */

/********************** external functions declaration ***********************/
/* Habilita/deshabilita el control remoto (Dip Switch 4) */
extern void task_ble_set_enabled(bool enabled);

/* Parámetros del último comando SET / REC / RUN recibido */
extern void task_ble_get_params(uint32_t *p_slot, recipe_t *p_recipe);

/* Notificación asincrónica a la App (alarma, cancelación, fin) */
extern void task_ble_notify(const char *msg);

/* Llamadas desde los callbacks de HAL UART (app_it.c) */
extern void task_ble_rx_cplt_isr(void);
extern void task_ble_tx_done_isr(void);
extern void task_ble_error_isr(void);

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_BLE_INTERFACE_H_ */

/********************** end of file ******************************************/
