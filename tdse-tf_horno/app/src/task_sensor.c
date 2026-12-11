/*
 * task_sensor.c
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Basado en task_sensor del TP3. Lee botones y Dip Switches por polling,
 * aplica antirrebote por software (FSM UP/FALLING/DOWN/RISING) y envía
 * eventos a task_system.
 *
 * Requisitos: 3.1, 3.2, 3.3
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
#include "task_system_interface.h"
#include "task_sensor_attribute.h"

/********************** macros and definitions *******************************/
#define DEL_BTN_MIN		0ul
#define DEL_BTN_MED		25ul
#define DEL_BTN_MAX		50ul

#define SENSOR_CFG_QTY	(sizeof(task_sensor_cfg_list)/sizeof(task_sensor_cfg_t))
#define SENSOR_DTA_QTY	SENSOR_CFG_QTY

/********************** internal data declaration ****************************/
const task_sensor_cfg_t task_sensor_cfg_list[] = {
	/* Botones: sólo generan evento al presionar */
	{ID_BTN_STOP,   BTN_STOP_PORT,   BTN_STOP_PIN,   BTN_STOP_PRESSED, DEL_BTN_MAX,
	 EV_SYS_IDLE,           EV_SYS_STOP},
	{ID_BTN_ENT,    BTN_ENT_PORT,    BTN_ENT_PIN,    BTN_ENT_PRESSED,  DEL_BTN_MAX,
	 EV_SYS_IDLE,           EV_SYS_ENTER},
	{ID_BTN_NEX,    BTN_NEX_PORT,    BTN_NEX_PIN,    BTN_NEX_PRESSED,  DEL_BTN_MAX,
	 EV_SYS_IDLE,           EV_SYS_NEXT},
	{ID_BTN_ESC,    BTN_ESC_PORT,    BTN_ESC_PIN,    BTN_ESC_PRESSED,  DEL_BTN_MAX,
	 EV_SYS_IDLE,           EV_SYS_ESCAPE},

	/* Dip Switches: generan evento en ambos flancos */
	{ID_DIP_TOP,    DIP_TOP_PORT,    DIP_TOP_PIN,    DIP_ON,           DEL_BTN_MAX,
	 EV_SYS_DIP_TOP_OFF,    EV_SYS_DIP_TOP_ON},
	{ID_DIP_BOTTOM, DIP_BOTTOM_PORT, DIP_BOTTOM_PIN, DIP_ON,           DEL_BTN_MAX,
	 EV_SYS_DIP_BOTTOM_OFF, EV_SYS_DIP_BOTTOM_ON},
	{ID_DIP_FAN,    DIP_FAN_PORT,    DIP_FAN_PIN,    DIP_ON,           DEL_BTN_MAX,
	 EV_SYS_DIP_FAN_OFF,    EV_SYS_DIP_FAN_ON},
	{ID_DIP_BLE,    DIP_BLE_PORT,    DIP_BLE_PIN,    DIP_ON,           DEL_BTN_MAX,
	 EV_SYS_DIP_BLE_OFF,    EV_SYS_DIP_BLE_ON}
};

/********************** internal functions declaration ***********************/
static void task_sensor_statechart(uint32_t index);
static void task_sensor_signal(task_system_ev_t event);

/********************** internal data definition *****************************/
const char *p_task_sensor 		= "Task Sensor (Sensor Statechart)";
const char *p_task_sensor_ 		= "Non-Blocking Code";

/********************** external data definition *****************************/
task_sensor_dta_t task_sensor_dta_list[SENSOR_DTA_QTY];

/********************** external functions definition ************************/
void task_sensor_init(void *parameters)
{
	uint32_t index;
	task_sensor_dta_t *p_task_sensor_dta;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_sensor_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_sensor), p_task_sensor);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_sensor), p_task_sensor_);

	for (index = 0; SENSOR_DTA_QTY > index; index++)
	{
		p_task_sensor_dta = &task_sensor_dta_list[index];
		p_task_sensor_dta->tick = DEL_BTN_MIN;
		p_task_sensor_dta->state = ST_BTN_UP;
		p_task_sensor_dta->event = EV_BTN_UP;
	}
}

void task_sensor_update(void *parameters)
{
	uint32_t index;

	for (index = 0; SENSOR_DTA_QTY > index; index++)
	{
		/* Run Task Statechart */
		task_sensor_statechart(index);
	}
}

/********************** internal functions definition ************************/
static void task_sensor_signal(task_system_ev_t event)
{
	if (EV_SYS_IDLE != event)
		put_event_task_system(event);
}

static void task_sensor_statechart(uint32_t index)
{
	const task_sensor_cfg_t *p_task_sensor_cfg = &task_sensor_cfg_list[index];
	task_sensor_dta_t *p_task_sensor_dta = &task_sensor_dta_list[index];

	if (p_task_sensor_cfg->pressed == HAL_GPIO_ReadPin(p_task_sensor_cfg->gpio_port, p_task_sensor_cfg->pin))
		p_task_sensor_dta->event = EV_BTN_DOWN;
	else
		p_task_sensor_dta->event = EV_BTN_UP;

	switch (p_task_sensor_dta->state)
	{
		case ST_BTN_UP:
			if (EV_BTN_DOWN == p_task_sensor_dta->event)
			{
				p_task_sensor_dta->tick = p_task_sensor_cfg->tick_max;
				p_task_sensor_dta->state = ST_BTN_FALLING;
			}
			break;

		case ST_BTN_FALLING:
			if (DEL_BTN_MIN < p_task_sensor_dta->tick)
				p_task_sensor_dta->tick--;

			if (DEL_BTN_MIN == p_task_sensor_dta->tick)
			{
				if (EV_BTN_DOWN == p_task_sensor_dta->event)
				{
					task_sensor_signal(p_task_sensor_cfg->signal_down);
					p_task_sensor_dta->state = ST_BTN_DOWN;
				}
				else
				{
					p_task_sensor_dta->state = ST_BTN_UP;
				}
			}
			break;

		case ST_BTN_DOWN:
			if (EV_BTN_UP == p_task_sensor_dta->event)
			{
				p_task_sensor_dta->tick = p_task_sensor_cfg->tick_max;
				p_task_sensor_dta->state = ST_BTN_RISING;
			}
			break;

		case ST_BTN_RISING:
			if (DEL_BTN_MIN < p_task_sensor_dta->tick)
				p_task_sensor_dta->tick--;

			if (DEL_BTN_MIN == p_task_sensor_dta->tick)
			{
				if (EV_BTN_UP == p_task_sensor_dta->event)
				{
					task_sensor_signal(p_task_sensor_cfg->signal_up);
					p_task_sensor_dta->state = ST_BTN_UP;
				}
				else
				{
					p_task_sensor_dta->state = ST_BTN_DOWN;
				}
			}
			break;

		default:
			p_task_sensor_dta->tick  = DEL_BTN_MIN;
			p_task_sensor_dta->state = ST_BTN_UP;
			p_task_sensor_dta->event = EV_BTN_UP;
			break;
	}
}

/********************** end of file ******************************************/
