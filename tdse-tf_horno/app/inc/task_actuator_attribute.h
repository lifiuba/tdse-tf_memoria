/*
 * task_actuator_attribute.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Salidas digitales: LEDs, relés y buzzer. Extiende el actuador del TP3
 * (sólo ON/OFF) con modos BLINK y PULSE.
 */

#ifndef TASK_ACTUATOR_ATTRIBUTE_H_
#define TASK_ACTUATOR_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdint.h>
#include <stdbool.h>

/********************** typedef **********************************************/
typedef enum task_actuator_ev {EV_ACT_OFF,
							   EV_ACT_ON,
							   EV_ACT_BLINK,		/* Titileo periódico (tick_blink) */
							   EV_ACT_PULSE			/* Un pulso de tick_pulse y vuelve a OFF */
							   } task_actuator_ev_t;

typedef enum task_actuator_st {ST_ACT_OFF,
							   ST_ACT_ON,
							   ST_ACT_BLINK_ON,
							   ST_ACT_BLINK_OFF,
							   ST_ACT_PULSE} task_actuator_st_t;

typedef enum task_actuator_id {ID_LED_A,			/* Heartbeat */
							   ID_LED_IDLE,
							   ID_LED_HEAT,
							   ID_LED_SETPOINT,
							   ID_RELAY_TOP,
							   ID_RELAY_BOTTOM,
							   ID_RELAY_FAN,
							   ID_BUZZER} task_actuator_id_t;

typedef struct
{
	task_actuator_id_t	identifier;
	GPIO_TypeDef *		gpio_port;
	uint16_t			pin;
	GPIO_PinState		act_on;
	GPIO_PinState		act_off;
	uint32_t			tick_blink;		/* Semiperíodo de BLINK [ms] */
	uint32_t			tick_pulse;		/* Duración de PULSE [ms] */
} task_actuator_cfg_t;

typedef struct
{
	uint32_t			tick;
	task_actuator_st_t	state;
	task_actuator_ev_t	event;
	bool				flag;
} task_actuator_dta_t;

/********************** external data declaration ****************************/
extern task_actuator_dta_t task_actuator_dta_list[];

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_ACTUATOR_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
