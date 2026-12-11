/*
 * task_adc_attribute.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Lectura no bloqueante del ADC (potenciómetro + NTC), basada en el TP4.
 */

#ifndef TASK_ADC_ATTRIBUTE_H_
#define TASK_ADC_ATTRIBUTE_H_

/********************** CPP guard ********************************************/
#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include <stdint.h>
#include <stdbool.h>

/********************** macros ***********************************************/
/* Período de muestreo de cada canal [ms] */
#define ADC_SAMPLE_PERIOD_MS	(10ul)
/* Muestras del promedio móvil (potencia de 2) */
#define ADC_AVG_QTY				(8ul)
#define ADC_FULL_SCALE			(4095ul)

/* NTC 100k B3950 (termistor para alta temperatura) en divisor:
 *   3V3 --- R_FIX --- (PA1) --- NTC --- GND                              */
#define NTC_R_FIX_OHM			(1000.0f)
#define NTC_R0_OHM				(100000.0f)
#define NTC_T0_K				(298.15f)
#define NTC_BETA				(3950.0f)

/* Seguridad */
#define TEMP_SAFETY_MAX_C		(255)	/* Sobretemperatura -> FALLA */
#define TEMP_SAFETY_HYST_C		(30)	/* Vuelve a OK debajo de MAX - HYST */
#define ADC_SENSOR_OPEN_MIN		(4080ul)/* NTC desconectado (ADC saturado) */
#define ADC_SENSOR_SHORT_MAX	(15ul)	/* NTC en cortocircuito */

/* 1: usa el potenciómetro como temperatura simulada (0..300 °C) para
 *    probar la lógica sin NTC ni resistencias conectadas */
#define ADC_SIMULATE_TEMP_WITH_POT	(0)

/********************** typedef **********************************************/
typedef enum task_adc_st {ST_ADC_START_POT,
						  ST_ADC_WAIT_POT,
						  ST_ADC_START_NTC,
						  ST_ADC_WAIT_NTC,
						  ST_ADC_IDLE} task_adc_st_t;

typedef struct
{
	uint32_t		tick;
	task_adc_st_t	state;

	uint16_t		pot_buf[ADC_AVG_QTY];
	uint16_t		ntc_buf[ADC_AVG_QTY];
	uint32_t		avg_idx;
	bool			avg_full;

	uint16_t		pot_raw;		/* Promedio */
	uint16_t		ntc_raw;		/* Promedio */
	uint16_t		pot_permil;		/* 0..1000 */
	int16_t			temp_c;
	bool			sensor_ok;
	bool			overtemp;
} task_adc_dta_t;

/********************** external data declaration ****************************/
extern task_adc_dta_t task_adc_dta;

/********************** End of CPP guard *************************************/
#ifdef __cplusplus
}
#endif

#endif /* TASK_ADC_ATTRIBUTE_H_ */

/********************** end of file ******************************************/
