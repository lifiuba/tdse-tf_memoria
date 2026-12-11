/*
 * task_sensor_attribute.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Entradas digitales con antirrebote: botones y Dip Switches (TP3 + TF).
 */

#ifndef TASK_SENSOR_ATTRIBUTE_H_
#define TASK_SENSOR_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include "task_system_attribute.h"

/********************** typedef **********************************************/
typedef enum task_sensor_ev {EV_BTN_UP,
							 EV_BTN_DOWN} task_sensor_ev_t;

typedef enum task_sensor_st {ST_BTN_UP,
							 ST_BTN_FALLING,
							 ST_BTN_DOWN,
							 ST_BTN_RISING} task_sensor_st_t;

typedef enum task_sensor_id {ID_BTN_STOP,
							 ID_BTN_ENT,
							 ID_BTN_NEX,
							 ID_BTN_ESC,
							 ID_DIP_TOP,
							 ID_DIP_BOTTOM,
							 ID_DIP_FAN,
							 ID_DIP_BLE} task_sensor_id_t;

typedef struct
{
	task_sensor_id_t	identifier;
	GPIO_TypeDef *		gpio_port;
	uint16_t			pin;
	GPIO_PinState		pressed;		/* Nivel "activo" (botón presionado / dip ON) */
	uint32_t			tick_max;		/* Tiempo de antirrebote [ms] */
	task_system_ev_t	signal_up;		/* Evento al liberar (EV_SYS_IDLE = ninguno) */
	task_system_ev_t	signal_down;	/* Evento al presionar */
} task_sensor_cfg_t;

typedef struct
{
	uint32_t			tick;
	task_sensor_st_t	state;
	task_sensor_ev_t	event;
} task_sensor_dta_t;

/********************** external data declaration ****************************/
extern task_sensor_dta_t task_sensor_dta_list[];

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SENSOR_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
