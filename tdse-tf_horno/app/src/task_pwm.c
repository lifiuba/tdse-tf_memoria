/*
 * task_pwm.c
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Basado en task_pwm del TP4. Dimerización de la luz interna con TIM3_CH3
 * (1 kHz, 1000 pasos). El ciclo de trabajo sigue al potenciómetro.
 *
 * Cambio respecto del TP4: en lugar de reinicializar el timer en cada
 * actualización (setPWM), sólo se escribe el registro CCR con
 * __HAL_TIM_SET_COMPARE, que es inmediato y no genera glitches.
 *
 * Requisitos: 1.2, 5.2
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
#include "task_adc_interface.h"
#include "task_pwm_interface.h"

/********************** macros and definitions *******************************/
#define PWM_UPDATE_PERIOD_MS	(20ul)
#define PWM_MIN_PERMIL			(50ul)		/* Brillo mínimo con la luz encendida */

/********************** internal data declaration ****************************/
typedef struct
{
	uint32_t	tick;
	bool		light_on;
	uint32_t	compare;
} task_pwm_dta_t;

/********************** internal data definition *****************************/
const char *p_task_pwm 		= "Task PWM (Light dimmer)";
const char *p_task_pwm_		= "Non-Blocking Code";

static task_pwm_dta_t task_pwm_dta;

/********************** external data definition *****************************/
extern TIM_HandleTypeDef htim3;

/********************** external functions definition ************************/
void task_pwm_init(void *parameters)
{
	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_pwm_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_pwm), p_task_pwm);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_pwm), p_task_pwm_);

	task_pwm_dta.tick = 0;
	task_pwm_dta.light_on = false;
	task_pwm_dta.compare = 0;

	__HAL_TIM_SET_COMPARE(&htim3, PWM_LIGHT_CHANNEL, 0);
	HAL_TIM_PWM_Start(&htim3, PWM_LIGHT_CHANNEL);
}

void task_pwm_update(void *parameters)
{
	task_pwm_dta_t *p = &task_pwm_dta;
	uint32_t permil, compare, period;

	if (0 < p->tick)
	{
		p->tick--;
		return;
	}
	p->tick = PWM_UPDATE_PERIOD_MS;

	if (p->light_on)
	{
		permil = task_adc_get_pot_permil();
		if (PWM_MIN_PERMIL > permil)
			permil = PWM_MIN_PERMIL;
	}
	else
	{
		permil = 0;
	}

	period = __HAL_TIM_GET_AUTORELOAD(&htim3) + 1ul;
	compare = permil * period / 1000ul;

	if (compare != p->compare)
	{
		p->compare = compare;
		__HAL_TIM_SET_COMPARE(&htim3, PWM_LIGHT_CHANNEL, compare);
	}
}

void task_pwm_set_light(bool on)
{
	task_pwm_dta.light_on = on;
	task_pwm_dta.tick = 0;	/* Aplicar en la próxima vuelta */
}

/********************** end of file ******************************************/
