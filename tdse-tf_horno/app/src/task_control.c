/*
 * task_control.c
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Control térmico ON/OFF con histéresis sobre los relés de las resistencias.
 * task_system fija habilitación, setpoint y fuente de calor; esta tarea
 * decide cuándo encender/apagar y maneja los LEDs HEATING y SETPOINT OK.
 *
 * Para proteger los relés se respeta un tiempo mínimo entre conmutaciones.
 *
 * Requisitos: 4.2, 4.3, 5.1
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "task_system_attribute.h"
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"
#include "task_adc_interface.h"
#include "task_control_interface.h"

/********************** macros and definitions *******************************/
#define CTRL_HYST_C				(3)		/* Banda de histéresis [°C] */
#define CTRL_SETPOINT_BAND_C	(5)		/* "Llegó a temperatura" si |T - SP| <= banda */
#define CTRL_MIN_SWITCH_MS		(2000ul)/* Tiempo mínimo entre conmutaciones */

/********************** internal data declaration ****************************/
typedef enum {ST_CTRL_OFF,		/* Control deshabilitado: todo apagado */
			  ST_CTRL_HEATING,	/* Resistencias encendidas */
			  ST_CTRL_HOLD		/* Resistencias apagadas, esperando que baje T */
			  } task_control_st_t;

typedef struct
{
	uint32_t			tick;		/* Tiempo restante para poder conmutar */
	task_control_st_t	state;
	bool				enable;
	bool				changed;	/* Nueva configuración pendiente */
	uint16_t			setpoint_c;
	uint8_t				heat_mode;
	bool				reached;
} task_control_dta_t;

/********************** internal functions declaration ***********************/
static void control_heaters(bool on, uint8_t heat_mode);
static void control_all_off(void);

/********************** internal data definition *****************************/
const char *p_task_control 	= "Task Control (ON/OFF + hysteresis)";
const char *p_task_control_	= "Non-Blocking Code";

static task_control_dta_t task_control_dta;

/********************** external functions definition ************************/
void task_control_init(void *parameters)
{
	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_control_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_control), p_task_control);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_control), p_task_control_);

	task_control_dta.tick = 0;
	task_control_dta.state = ST_CTRL_OFF;
	task_control_dta.enable = false;
	task_control_dta.changed = false;
	task_control_dta.setpoint_c = 0;
	task_control_dta.heat_mode = 0;
	task_control_dta.reached = false;
}

void task_control_update(void *parameters)
{
	task_control_dta_t *p = &task_control_dta;
	int16_t temp = task_adc_get_temp_c();
	int16_t sp = (int16_t)p->setpoint_c;

	if (0 < p->tick)
		p->tick--;

	/* Seguridad: sensor en falla o sobretemperatura -> todo apagado */
	if (!task_adc_temp_is_safe() && (ST_CTRL_OFF != p->state))
	{
		control_all_off();
		p->state = ST_CTRL_OFF;
		return;
	}

	switch (p->state)
	{
		case ST_CTRL_OFF:
			if (p->enable && task_adc_temp_is_safe())
			{
				p->changed = false;
				/* Ventilador (convección) acompaña al ciclo completo */
				put_event_task_actuator((HEAT_FAN & p->heat_mode) ? EV_ACT_ON : EV_ACT_OFF, ID_RELAY_FAN);
				p->tick = 0;
				p->state = ST_CTRL_HOLD;
			}
			break;

		case ST_CTRL_HEATING:
			if (!p->enable)
			{
				control_all_off();
				p->state = ST_CTRL_OFF;
			}
			else if (p->changed)
			{
				/* Cambió la fuente de calor con el horno encendido */
				p->changed = false;
				control_heaters(true, p->heat_mode);
				put_event_task_actuator((HEAT_FAN & p->heat_mode) ? EV_ACT_ON : EV_ACT_OFF, ID_RELAY_FAN);
			}
			else if ((0 == p->tick) && (temp >= (sp + CTRL_HYST_C)))
			{
				control_heaters(false, p->heat_mode);
				p->tick = CTRL_MIN_SWITCH_MS;
				p->state = ST_CTRL_HOLD;
			}
			break;

		case ST_CTRL_HOLD:
			if (!p->enable)
			{
				control_all_off();
				p->state = ST_CTRL_OFF;
			}
			else
			{
				if (p->changed)
				{
					p->changed = false;
					put_event_task_actuator((HEAT_FAN & p->heat_mode) ? EV_ACT_ON : EV_ACT_OFF, ID_RELAY_FAN);
				}
				if ((0 == p->tick) && (temp <= (sp - CTRL_HYST_C)) && (HEAT_RESISTORS & p->heat_mode))
				{
					control_heaters(true, p->heat_mode);
					p->tick = CTRL_MIN_SWITCH_MS;
					p->state = ST_CTRL_HEATING;
				}
			}
			break;

		default:
			control_all_off();
			p->state = ST_CTRL_OFF;
			break;
	}

	/* LED SETPOINT OK: se enciende al alcanzar la temperatura objetivo */
	if ((ST_CTRL_OFF != p->state) && !p->reached &&
		(temp >= (sp - CTRL_SETPOINT_BAND_C)))
	{
		p->reached = true;
		put_event_task_actuator(EV_ACT_ON, ID_LED_SETPOINT);
	}
}

void task_control_set(bool enable, uint16_t setpoint_c, uint8_t heat_mode)
{
	task_control_dta_t *p = &task_control_dta;

	if (p->setpoint_c != setpoint_c)
	{
		p->reached = false;
		put_event_task_actuator(EV_ACT_OFF, ID_LED_SETPOINT);
	}

	p->changed = (p->heat_mode != heat_mode) || (p->setpoint_c != setpoint_c);
	p->enable = enable;
	p->setpoint_c = setpoint_c;
	p->heat_mode = heat_mode;
}

void task_control_off(void)
{
	task_control_dta.enable = false;
	task_control_dta.reached = false;
	control_all_off();
	task_control_dta.state = ST_CTRL_OFF;
}

bool task_control_setpoint_reached(void)
{
	return task_control_dta.reached;
}

/********************** internal functions definition ************************/
static void control_heaters(bool on, uint8_t heat_mode)
{
	put_event_task_actuator((on && (HEAT_TOP & heat_mode)) ? EV_ACT_ON : EV_ACT_OFF, ID_RELAY_TOP);
	put_event_task_actuator((on && (HEAT_BOTTOM & heat_mode)) ? EV_ACT_ON : EV_ACT_OFF, ID_RELAY_BOTTOM);
	put_event_task_actuator((on && (HEAT_RESISTORS & heat_mode)) ? EV_ACT_ON : EV_ACT_OFF, ID_LED_HEAT);
}

static void control_all_off(void)
{
	put_event_task_actuator(EV_ACT_OFF, ID_RELAY_TOP);
	put_event_task_actuator(EV_ACT_OFF, ID_RELAY_BOTTOM);
	put_event_task_actuator(EV_ACT_OFF, ID_RELAY_FAN);
	put_event_task_actuator(EV_ACT_OFF, ID_LED_HEAT);
	put_event_task_actuator(EV_ACT_OFF, ID_LED_SETPOINT);
}

/********************** end of file ******************************************/
