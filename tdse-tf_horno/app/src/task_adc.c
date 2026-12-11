/*
 * task_adc.c
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Basado en task_adc del TP4 (tdse-tp4-led_ldr), pero con dos canales y sin
 * esperas: la FSM arranca una conversión y en la vuelta siguiente del
 * super-loop consulta el flag EOC, así ninguna vuelta bloquea.
 *
 *  - Canal POT (PA0): ajuste de intensidad de la luz interna (1.2)
 *  - Canal NTC (PA1): temperatura interna del horno (1.1)
 *  - Detección de sobretemperatura y falla de sensor -> eventos a task_system
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"
#include <math.h>

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_adc_attribute.h"
#include "task_adc_interface.h"

/********************** macros and definitions *******************************/
#define KELVIN_OFFSET	(273.15f)

/********************** internal functions declaration ***********************/
static void adc_start(uint32_t channel);
static bool adc_read(uint16_t *value);
static uint16_t adc_average(const uint16_t *buf);
static int16_t ntc_to_celsius(uint16_t raw);
static void adc_process(task_adc_dta_t *p);

/********************** internal data definition *****************************/
const char *p_task_adc 		= "Task ADC (POT & NTC)";
const char *p_task_adc_		= "Non-Blocking Code";

/********************** external data definition *****************************/
extern ADC_HandleTypeDef hadc1;

task_adc_dta_t task_adc_dta;

/********************** external functions definition ************************/
void task_adc_init(void *parameters)
{
	task_adc_dta_t *p = &task_adc_dta;
	uint32_t i;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_adc_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_adc), p_task_adc);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_adc), p_task_adc_);

	p->tick = 0;
	p->state = ST_ADC_START_POT;
	p->avg_idx = 0;
	p->avg_full = false;
	for (i = 0; i < ADC_AVG_QTY; i++)
	{
		p->pot_buf[i] = 0;
		p->ntc_buf[i] = 0;
	}
	p->pot_raw = 0;
	p->ntc_raw = 0;
	p->pot_permil = 0;
	p->temp_c = 0;
	/* Hasta llenar el promedio no se reportan fallas */
	p->sensor_ok = true;
	p->overtemp = false;
}

void task_adc_update(void *parameters)
{
	task_adc_dta_t *p = &task_adc_dta;
	uint16_t value;

	switch (p->state)
	{
		case ST_ADC_START_POT:
			adc_start(ADC_CHANNEL_POT);
			p->state = ST_ADC_WAIT_POT;
			break;

		case ST_ADC_WAIT_POT:
			if (adc_read(&value))
			{
				p->pot_buf[p->avg_idx] = value;
				p->state = ST_ADC_START_NTC;
			}
			break;

		case ST_ADC_START_NTC:
			adc_start(ADC_CHANNEL_NTC);
			p->state = ST_ADC_WAIT_NTC;
			break;

		case ST_ADC_WAIT_NTC:
			if (adc_read(&value))
			{
				p->ntc_buf[p->avg_idx] = value;
				p->avg_idx++;
				if (ADC_AVG_QTY <= p->avg_idx)
				{
					p->avg_idx = 0;
					p->avg_full = true;
				}
				adc_process(p);
				p->tick = ADC_SAMPLE_PERIOD_MS;
				p->state = ST_ADC_IDLE;
			}
			break;

		case ST_ADC_IDLE:
			if (0 < p->tick)
				p->tick--;
			if (0 == p->tick)
				p->state = ST_ADC_START_POT;
			break;

		default:
			p->state = ST_ADC_START_POT;
			break;
	}
}

int16_t task_adc_get_temp_c(void)
{
	return task_adc_dta.temp_c;
}

uint16_t task_adc_get_pot_permil(void)
{
	return task_adc_dta.pot_permil;
}

bool task_adc_temp_is_safe(void)
{
	return (task_adc_dta.sensor_ok && !task_adc_dta.overtemp);
}

/********************** internal functions definition ************************/
static void adc_start(uint32_t channel)
{
	ADC_ChannelConfTypeDef sConfig = {0};

	sConfig.Channel = channel;
	sConfig.Rank = ADC_REGULAR_RANK_1;
	sConfig.SamplingTime = ADC_SAMPLETIME_71CYCLES_5;
	HAL_ADC_ConfigChannel(&hadc1, &sConfig);
	HAL_ADC_Start(&hadc1);
}

/* No bloqueante: devuelve true sólo si la conversión ya terminó */
static bool adc_read(uint16_t *value)
{
	if (__HAL_ADC_GET_FLAG(&hadc1, ADC_FLAG_EOC))
	{
		*value = (uint16_t)HAL_ADC_GetValue(&hadc1);	/* Limpia EOC */
		return true;
	}
	return false;
}

static uint16_t adc_average(const uint16_t *buf)
{
	uint32_t i, sum = 0;

	for (i = 0; i < ADC_AVG_QTY; i++)
		sum += buf[i];

	return (uint16_t)(sum / ADC_AVG_QTY);
}

static int16_t ntc_to_celsius(uint16_t raw)
{
	float r_ntc, inv_t;

	if ((0 == raw) || (ADC_FULL_SCALE <= raw))
		return 0;

	/* Divisor: Vout = 3V3 * Rntc / (Rfix + Rntc) */
	r_ntc = NTC_R_FIX_OHM * (float)raw / (float)(ADC_FULL_SCALE - raw);
	/* Ecuación Beta */
	inv_t = (1.0f / NTC_T0_K) + (logf(r_ntc / NTC_R0_OHM) / NTC_BETA);

	return (int16_t)((1.0f / inv_t) - KELVIN_OFFSET);
}

static void adc_process(task_adc_dta_t *p)
{
	bool sensor_ok;

	p->pot_raw = adc_average(p->pot_buf);
	p->ntc_raw = adc_average(p->ntc_buf);
	p->pot_permil = (uint16_t)((uint32_t)p->pot_raw * 1000ul / ADC_FULL_SCALE);

	if (!p->avg_full)
		return;

#if (1 == ADC_SIMULATE_TEMP_WITH_POT)
	p->temp_c = (int16_t)((uint32_t)p->pot_raw * 300ul / ADC_FULL_SCALE);
	sensor_ok = true;
#else
	p->temp_c = ntc_to_celsius(p->ntc_raw);
	sensor_ok = (ADC_SENSOR_SHORT_MAX < p->ntc_raw) && (ADC_SENSOR_OPEN_MIN > p->ntc_raw);
#endif

	/* Falla de sensor (se informa una vez por flanco) */
	if (p->sensor_ok && !sensor_ok)
	{
		p->sensor_ok = false;
		put_event_task_system(EV_SYS_SENSOR_FAIL);
	}
	else if (!p->sensor_ok && sensor_ok)
	{
		p->sensor_ok = true;
		if (!p->overtemp)
			put_event_task_system(EV_SYS_TEMP_OK);
	}

	/* Sobretemperatura con histéresis */
	if (!p->overtemp && (TEMP_SAFETY_MAX_C <= p->temp_c))
	{
		p->overtemp = true;
		put_event_task_system(EV_SYS_OVERTEMP);
	}
	else if (p->overtemp && ((TEMP_SAFETY_MAX_C - TEMP_SAFETY_HYST_C) > p->temp_c))
	{
		p->overtemp = false;
		if (p->sensor_ok)
			put_event_task_system(EV_SYS_TEMP_OK);
	}
}

/********************** end of file ******************************************/
