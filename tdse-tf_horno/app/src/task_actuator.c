/*
 * task_actuator.c
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Basado en task_actuator del TP3. Cada salida (LED, relé o buzzer) tiene su
 * propia FSM con los modos OFF, ON, BLINK y PULSE:
 *  - LEDs indicadores IDLE / HEATING / SETPOINT OK y titileo en FALLA (4.1-4.4)
 *  - Relés de resistencias superior / inferior y ventilador (5.1)
 *  - Buzzer: PULSE = confirmación, BLINK = fin de cocción, ON = falla (6.1-6.3)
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
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"

/********************** macros and definitions *******************************/
#define DEL_ACT_MIN			0ul
#define DEL_LED_BLINK		250ul
#define DEL_LED_PULSE		100ul
#define DEL_HB_BLINK		500ul
#define DEL_BUZ_BLINK		300ul
#define DEL_BUZ_PULSE		150ul

#define ACTUATOR_CFG_QTY	(sizeof(task_actuator_cfg_list)/sizeof(task_actuator_cfg_t))
#define ACTUATOR_DTA_QTY	ACTUATOR_CFG_QTY

/********************** internal data declaration ****************************/
/* El orden debe coincidir con task_actuator_id_t */
const task_actuator_cfg_t task_actuator_cfg_list[] = {
	{ID_LED_A,        LED_A_PORT,        LED_A_PIN,        LED_ON,    LED_OFF,    DEL_HB_BLINK,  DEL_LED_PULSE},
	{ID_LED_IDLE,     LED_IDLE_PORT,     LED_IDLE_PIN,     LED_ON,    LED_OFF,    DEL_LED_BLINK, DEL_LED_PULSE},
	{ID_LED_HEAT,     LED_HEAT_PORT,     LED_HEAT_PIN,     LED_ON,    LED_OFF,    DEL_LED_BLINK, DEL_LED_PULSE},
	{ID_LED_SETPOINT, LED_SETPOINT_PORT, LED_SETPOINT_PIN, LED_ON,    LED_OFF,    DEL_LED_BLINK, DEL_LED_PULSE},
	{ID_RELAY_TOP,    RELAY_TOP_PORT,    RELAY_TOP_PIN,    RELAY_ON,  RELAY_OFF,  DEL_LED_BLINK, DEL_LED_PULSE},
	{ID_RELAY_BOTTOM, RELAY_BOTTOM_PORT, RELAY_BOTTOM_PIN, RELAY_ON,  RELAY_OFF,  DEL_LED_BLINK, DEL_LED_PULSE},
	{ID_RELAY_FAN,    RELAY_FAN_PORT,    RELAY_FAN_PIN,    RELAY_ON,  RELAY_OFF,  DEL_LED_BLINK, DEL_LED_PULSE},
	{ID_BUZZER,       BUZZER_PORT,       BUZZER_PIN,       BUZZER_ON, BUZZER_OFF, DEL_BUZ_BLINK, DEL_BUZ_PULSE}
};

/********************** internal functions declaration ***********************/
static void task_actuator_statechart(uint32_t index);
static void task_actuator_apply_event(const task_actuator_cfg_t *p_cfg, task_actuator_dta_t *p_dta);

/********************** internal data definition *****************************/
const char *p_task_actuator 		= "Task Actuator (Actuator Statechart)";
const char *p_task_actuator_ 		= "Non-Blocking Code";

/********************** external data definition *****************************/
task_actuator_dta_t task_actuator_dta_list[ACTUATOR_DTA_QTY];

/********************** external functions definition ************************/
void task_actuator_init(void *parameters)
{
	uint32_t index;
	const task_actuator_cfg_t *p_task_actuator_cfg;
	task_actuator_dta_t *p_task_actuator_dta;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_actuator_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator), p_task_actuator);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_actuator), p_task_actuator_);

	for (index = 0; ACTUATOR_DTA_QTY > index; index++)
	{
		p_task_actuator_cfg = &task_actuator_cfg_list[index];
		p_task_actuator_dta = &task_actuator_dta_list[index];

		p_task_actuator_dta->tick = DEL_ACT_MIN;
		p_task_actuator_dta->state = ST_ACT_OFF;
		/* event y flag NO se reinician: las tareas que se inicializan antes
		 * (task_system) ya pueden haber pedido encender una salida, p. ej.
		 * el LED IDLE. Al arrancar valen 0 (EV_ACT_OFF / false) igual. */

		/* Arranque seguro: todas las salidas apagadas */
		HAL_GPIO_WritePin(p_task_actuator_cfg->gpio_port, p_task_actuator_cfg->pin, p_task_actuator_cfg->act_off);
	}

	/* Heartbeat: indica que el super-loop está corriendo */
	put_event_task_actuator(EV_ACT_BLINK, ID_LED_A);
}

void task_actuator_update(void *parameters)
{
	uint32_t index;

	for (index = 0; ACTUATOR_DTA_QTY > index; index++)
	{
		/* Run Task Statechart */
		task_actuator_statechart(index);
	}
}

/********************** internal functions definition ************************/
/* Transición común a todos los estados ante un evento nuevo */
static void task_actuator_apply_event(const task_actuator_cfg_t *p_cfg, task_actuator_dta_t *p_dta)
{
	p_dta->flag = false;

	switch (p_dta->event)
	{
		case EV_ACT_ON:
			HAL_GPIO_WritePin(p_cfg->gpio_port, p_cfg->pin, p_cfg->act_on);
			p_dta->state = ST_ACT_ON;
			break;

		case EV_ACT_BLINK:
			/* Si ya está titilando no se reinicia la fase */
			if ((ST_ACT_BLINK_ON != p_dta->state) && (ST_ACT_BLINK_OFF != p_dta->state))
			{
				HAL_GPIO_WritePin(p_cfg->gpio_port, p_cfg->pin, p_cfg->act_on);
				p_dta->tick = p_cfg->tick_blink;
				p_dta->state = ST_ACT_BLINK_ON;
			}
			break;

		case EV_ACT_PULSE:
			HAL_GPIO_WritePin(p_cfg->gpio_port, p_cfg->pin, p_cfg->act_on);
			p_dta->tick = p_cfg->tick_pulse;
			p_dta->state = ST_ACT_PULSE;
			break;

		case EV_ACT_OFF:
		default:
			HAL_GPIO_WritePin(p_cfg->gpio_port, p_cfg->pin, p_cfg->act_off);
			p_dta->state = ST_ACT_OFF;
			break;
	}
}

static void task_actuator_statechart(uint32_t index)
{
	const task_actuator_cfg_t *p_cfg = &task_actuator_cfg_list[index];
	task_actuator_dta_t *p_dta = &task_actuator_dta_list[index];

	if (true == p_dta->flag)
	{
		task_actuator_apply_event(p_cfg, p_dta);
		return;
	}

	switch (p_dta->state)
	{
		case ST_ACT_OFF:
		case ST_ACT_ON:
			/* Sin acciones temporizadas */
			break;

		case ST_ACT_BLINK_ON:
			if (DEL_ACT_MIN < p_dta->tick)
				p_dta->tick--;
			if (DEL_ACT_MIN == p_dta->tick)
			{
				HAL_GPIO_WritePin(p_cfg->gpio_port, p_cfg->pin, p_cfg->act_off);
				p_dta->tick = p_cfg->tick_blink;
				p_dta->state = ST_ACT_BLINK_OFF;
			}
			break;

		case ST_ACT_BLINK_OFF:
			if (DEL_ACT_MIN < p_dta->tick)
				p_dta->tick--;
			if (DEL_ACT_MIN == p_dta->tick)
			{
				HAL_GPIO_WritePin(p_cfg->gpio_port, p_cfg->pin, p_cfg->act_on);
				p_dta->tick = p_cfg->tick_blink;
				p_dta->state = ST_ACT_BLINK_ON;
			}
			break;

		case ST_ACT_PULSE:
			if (DEL_ACT_MIN < p_dta->tick)
				p_dta->tick--;
			if (DEL_ACT_MIN == p_dta->tick)
			{
				HAL_GPIO_WritePin(p_cfg->gpio_port, p_cfg->pin, p_cfg->act_off);
				p_dta->state = ST_ACT_OFF;
			}
			break;

		default:
			HAL_GPIO_WritePin(p_cfg->gpio_port, p_cfg->pin, p_cfg->act_off);
			p_dta->tick  = DEL_ACT_MIN;
			p_dta->state = ST_ACT_OFF;
			p_dta->event = EV_ACT_OFF;
			p_dta->flag = false;
			break;
	}
}

/********************** end of file ******************************************/
