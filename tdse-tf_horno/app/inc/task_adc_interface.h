/*
 * task_adc_interface.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 */

#ifndef TASK_ADC_INTERFACE_H_
#define TASK_ADC_INTERFACE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdint.h>
#include <stdbool.h>

/********************** external functions declaration ***********************/
extern int16_t  task_adc_get_temp_c(void);
extern uint16_t task_adc_get_pot_permil(void);
extern bool     task_adc_temp_is_safe(void);	/* Sensor OK y sin sobretemperatura */

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_ADC_INTERFACE_H_ */

/********************** end of file ******************************************/
