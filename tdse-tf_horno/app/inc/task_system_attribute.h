/*
 * task_system_attribute.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Eventos, estados y datos de la máquina de estados principal del horno.
 */

#ifndef TASK_SYSTEM_ATTRIBUTE_H_
#define TASK_SYSTEM_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/
/* Límites de configuración de cocción */
#define SYS_TEMP_MIN_C			(50)	/* Pruebas en protoboard: 15 */
#define SYS_TEMP_MAX_C			(230)
#define SYS_TEMP_STEP_C			(10)
#define SYS_TEMP_DEFAULT_C		(180)

#define SYS_TIME_MIN_MIN		(5)		/* Pruebas en protoboard: 1 */
#define SYS_TIME_MAX_MIN		(180)
#define SYS_TIME_STEP_MIN		(5)
#define SYS_TIME_DEFAULT_MIN	(30)

#define SYS_RECIPE_QTY			(4)

/* Alarma relativa al objetivo: durante la cocción, si la temperatura medida
 * supera "objetivo + margen" durante DELAY ms seguidos -> FALLA.
 * Ej.: objetivo 180 °C y margen 10 °C -> salta a los 190 °C.
 * (Distinta de TEMP_SAFETY_MAX_C, que es un límite absoluto y fijo.) */
#define SYS_OVER_SP_MARGIN_C	(10)	/* Margen sobre el objetivo [°C]. Pruebas en protoboard: 3 */
#define SYS_OVER_SP_DELAY_MS	(3000ul)/* Tiempo seguido por encima para disparar */
#define SYS_OVER_SP_HYST_C		(2)		/* Se libera debajo de objetivo + margen - hyst */

/* Fuente de calor: máscara de bits (la seleccionan los Dip Switches) */
#define HEAT_TOP				(0x01u)
#define HEAT_BOTTOM				(0x02u)
#define HEAT_FAN				(0x04u)
#define HEAT_RESISTORS			(HEAT_TOP | HEAT_BOTTOM)

/********************** typedef **********************************************/
/* Eventos que recibe task_system (cola de eventos) */
typedef enum task_system_ev {
	EV_SYS_IDLE,				/* Sin evento */

	/* Botones (task_sensor) */
	EV_SYS_ENTER,
	EV_SYS_NEXT,
	EV_SYS_ESCAPE,
	EV_SYS_STOP,				/* Botón azul B1: parada local de emergencia */

	/* Dip Switches (task_sensor) */
	EV_SYS_DIP_TOP_ON,
	EV_SYS_DIP_TOP_OFF,
	EV_SYS_DIP_BOTTOM_ON,
	EV_SYS_DIP_BOTTOM_OFF,
	EV_SYS_DIP_FAN_ON,
	EV_SYS_DIP_FAN_OFF,
	EV_SYS_DIP_BLE_ON,
	EV_SYS_DIP_BLE_OFF,

	/* Temperatura (task_adc) */
	EV_SYS_OVERTEMP,
	EV_SYS_SENSOR_FAIL,
	EV_SYS_TEMP_OK,
	EV_SYS_OVER_SP,				/* Temperatura > objetivo + margen (task_system) */

	/* Control remoto (task_ble) */
	EV_SYS_BLE_START,
	EV_SYS_BLE_PAUSE,
	EV_SYS_BLE_STOP,
	EV_SYS_BLE_SET,				/* Parámetros en task_ble_get_params() */
	EV_SYS_BLE_RUN_RECIPE,		/* Receta en task_ble_get_params() */
	EV_SYS_BLE_SAVE_RECIPE,		/* Receta en task_ble_get_params() */

	/* Memoria (task_eeprom) */
	EV_SYS_CFG_LOADED
} task_system_ev_t;

/* Estados de la máquina de estados principal */
typedef enum task_system_st {
	ST_SYS_IDLE,				/* Reposo: bienvenida y temperatura actual */
	ST_SYS_MENU,				/* SET_UP: Manual / Recetas */
	ST_SYS_SET_TEMP,			/* SET_UP: temperatura objetivo */
	ST_SYS_SET_TIME,			/* SET_UP: tiempo de cocción */
	ST_SYS_SEL_RECIPE,			/* SET_UP: selección de receta guardada */
	ST_SYS_PREHEAT,				/* NORMAL: calentando hasta la temperatura objetivo */
	ST_SYS_COOKING,				/* NORMAL: temporizador corriendo */
	ST_SYS_PAUSED,				/* NORMAL: pausa (resistencias apagadas) */
	ST_SYS_DONE,				/* NORMAL: fin de cocción */
	ST_SYS_FAULT				/* FALLA: sobretemperatura o sensor */
} task_system_st_t;

/* Receta / perfil de cocción (también es el formato guardado en EEPROM) */
typedef struct {
	uint16_t	temp_c;
	uint8_t		time_min;
	uint8_t		heat_mode;
} recipe_t;

typedef struct {
	uint32_t			tick;			/* Base de tiempo del temporizador (1 s) */
	uint32_t			tick_refresh;	/* Refresco periódico del LCD */
	uint32_t			tick_msg;		/* Duración de mensajes transitorios */
	task_system_st_t	state;
	task_system_ev_t	event;
	bool				flag;

	/* Configuración actual */
	uint8_t				heat_mode;		/* Máscara HEAT_x (Dip Switches) */
	bool				ble_enabled;	/* Dip Switch 4 */
	uint16_t			temp_set_c;
	uint8_t				time_set_min;
	uint32_t			time_left_s;

	/* Variables de edición del menú */
	uint32_t			menu_idx;
	uint32_t			recipe_idx;
	uint16_t			temp_edit_c;
	uint8_t				time_edit_min;

	/* Estado al que se vuelve al salir de la pausa */
	task_system_st_t	state_before_pause;

	/* Falla activa */
	task_system_ev_t	fault_cause;
	bool				fault_ok;		/* La causa ya desapareció: se puede hacer reset */

	/* Alarma relativa al objetivo */
	bool				over_sp_armed;	/* La temperatura ya estuvo dentro del rango */
	uint32_t			tick_over_sp;	/* Tiempo seguido por encima del límite [ms] */

	/* STOP con ESC en dos pasos */

	bool				stop_armed;
	uint32_t			tick_confirm;
} task_system_dta_t;

/********************** external data declaration ****************************/
extern task_system_dta_t task_system_dta_list[];

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
