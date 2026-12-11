/*
 * task_system.c
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Máquina de estados principal del horno. Toma la estructura del menú del
 * TP3 (ENTER / NEXT / ESCAPE con variable temporal de edición) y la adapta
 * al proceso de cocción.
 *
 * Modos de operación:
 *   SET_UP : ST_SYS_MENU, ST_SYS_SET_TEMP, ST_SYS_SET_TIME, ST_SYS_SEL_RECIPE
 *   NORMAL : ST_SYS_IDLE, ST_SYS_PREHEAT, ST_SYS_COOKING, ST_SYS_PAUSED, ST_SYS_DONE
 *   FALLA  : ST_SYS_FAULT
 *
 * Eventos: botones y Dip Switches (task_sensor), temperatura (task_adc),
 * comandos remotos (task_ble) y carga de configuración (task_eeprom).
 *
 * STOP / cancelación de la cocción:
 *   - ESC en dos pasos: el 1er ESC pide confirmación ("Cancelar coccion /
 *     ESC=Si ENTER=No") y el 2do ESC dentro de 5 s cancela. ENTER o el
 *     vencimiento de los 5 s descartan el pedido. La cocción no se frena
 *     mientras se espera la confirmación.
 *   - Botón B1 de la placa y comando STOP de la App: cancelan al instante.
 *
 * Requisitos: 2.2-2.5, 4.1, 4.4, 6.1-6.3, 7.3-7.5, 8.2, 9.3
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"
#include <stdio.h>

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_actuator_attribute.h"
#include "task_actuator_interface.h"
#include "task_display_attribute.h"
#include "task_display_interface.h"
#include "task_adc_interface.h"
#include "task_control_interface.h"
#include "task_pwm_interface.h"
#include "task_ble_interface.h"
#include "task_eeprom_interface.h"

/********************** macros and definitions *******************************/
#define SYSTEM_DTA_QTY			(1)

#define DEL_SYS_1S				(1000ul)
#define DEL_SYS_REFRESH			(500ul)		/* Refresco del LCD en estados dinámicos */
#define DEL_SYS_MSG				(2000ul)	/* Mensajes transitorios */
#define DEL_SYS_DONE_BUZZER		(30000ul)	/* Duración máxima de la alarma de fin */
#define DEL_SYS_STOP_CONFIRM	(5000ul)	/* Ventana para confirmar STOP con ESC */

#define MENU_QTY				(2ul)
#define MENU_MANUAL				(0ul)
#define MENU_RECIPES			(1ul)

/********************** internal functions declaration ***********************/
static void task_system_statechart(void);
static void sys_handle_common_event(task_system_dta_t *p);

static void sys_enter_idle(task_system_dta_t *p);
static void sys_enter_fault(task_system_dta_t *p, task_system_ev_t cause);
static void sys_cancel(task_system_dta_t *p);
static bool sys_start(task_system_dta_t *p);
static void sys_load_recipe(task_system_dta_t *p, const recipe_t *p_recipe);
static void sys_outputs_off(void);
static bool sys_stop_requested(task_system_dta_t *p);
static void sys_stop_arm(task_system_dta_t *p);
static void sys_stop_disarm(task_system_dta_t *p);
static void sys_show_stop_confirm(void);
static void sys_check_over_setpoint(task_system_dta_t *p);
static bool sys_fault_cleared(task_system_dta_t *p);

static void sys_lcd(const char *row0, const char *row1);
static void sys_show_idle(task_system_dta_t *p);
static void sys_show_menu(task_system_dta_t *p);
static void sys_show_set_temp(task_system_dta_t *p);
static void sys_show_set_time(task_system_dta_t *p);
static void sys_show_recipe(task_system_dta_t *p);
static void sys_show_running(task_system_dta_t *p);
static const char *sys_mode_str(uint8_t heat_mode);

/********************** internal data definition *****************************/
const char *p_task_system 		= "Task System (Oven Statechart)";
const char *p_task_system_ 		= "Non-Blocking Code";

/********************** external data definition *****************************/
task_system_dta_t task_system_dta_list[SYSTEM_DTA_QTY];

/********************** external functions definition ************************/
void task_system_init(void *parameters)
{
	task_system_dta_t *p = &task_system_dta_list[0];

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_system_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_system), p_task_system);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_system), p_task_system_);

	init_event_task_system();

	p->tick = 0;
	p->tick_refresh = 0;
	p->tick_msg = 0;
	p->state = ST_SYS_IDLE;
	p->event = EV_SYS_IDLE;
	p->flag = false;

	p->heat_mode = 0;
	p->ble_enabled = false;
	p->temp_set_c = SYS_TEMP_DEFAULT_C;
	p->time_set_min = SYS_TIME_DEFAULT_MIN;
	p->time_left_s = 0;

	p->menu_idx = MENU_MANUAL;
	p->recipe_idx = 0;
	p->temp_edit_c = p->temp_set_c;
	p->time_edit_min = p->time_set_min;
	p->state_before_pause = ST_SYS_COOKING;
	p->fault_cause = EV_SYS_IDLE;
	p->fault_ok = false;
	p->over_sp_armed = false;
	p->tick_over_sp = 0;
	p->stop_armed = false;
	p->tick_confirm = 0;

	/* Pantalla de bienvenida (2.2) */
	sys_lcd("Horno Inteligent", "TdSE - Grupo 02 ");
	p->tick_msg = DEL_SYS_MSG;

	put_event_task_actuator(EV_ACT_ON, ID_LED_IDLE);
}

void task_system_update(void *parameters)
{
	task_system_statechart();
}

/********************** internal functions definition ************************/
static void task_system_statechart(void)
{
	task_system_dta_t *p = &task_system_dta_list[0];

	/* Bases de tiempo */
	if (0 < p->tick_msg)
		p->tick_msg--;
	if (0 < p->tick_refresh)
		p->tick_refresh--;

	/* Ventana para confirmar el STOP con un segundo ESC */
	if (p->stop_armed)
	{
		if (0 < p->tick_confirm)
			p->tick_confirm--;
		if (0 == p->tick_confirm)
			sys_stop_disarm(p);
	}

	/* Polling de eventos */
	if (true == any_event_task_system())
	{
		p->flag = true;
		p->event = get_event_task_system();
	}

	/* Eventos que se atienden igual en todos los estados */
	if (p->flag)
		sys_handle_common_event(p);

	switch (p->state)
	{
		/* ------------------------------------------------ NORMAL: reposo */
		case ST_SYS_IDLE:
			if (p->flag)
			{
				p->flag = false;
				if (EV_SYS_ENTER == p->event)
				{
					p->menu_idx = MENU_MANUAL;
					p->state = ST_SYS_MENU;
					sys_show_menu(p);
				}
				else if (EV_SYS_BLE_START == p->event)
				{
					sys_start(p);
				}
				else if (EV_SYS_BLE_SET == p->event)
				{
					uint32_t slot;
					recipe_t r;
					task_ble_get_params(&slot, &r);
					p->temp_set_c = r.temp_c;
					p->time_set_min = r.time_min;
					p->tick_refresh = 0;
				}
				else if (EV_SYS_BLE_RUN_RECIPE == p->event)
				{
					uint32_t slot;
					recipe_t r;
					task_ble_get_params(&slot, &r);
					if (task_eeprom_get_recipe(slot, &r))
					{
						sys_load_recipe(p, &r);
						sys_start(p);
					}
				}
			}
			/* Refresco periódico: temperatura actual (2.2) */
			if ((ST_SYS_IDLE == p->state) && (0 == p->tick_msg) && (0 == p->tick_refresh))
			{
				p->tick_refresh = DEL_SYS_REFRESH;
				sys_show_idle(p);
			}
			break;

		/* ------------------------------------------------ SET_UP: menú */
		case ST_SYS_MENU:
			if (p->flag)
			{
				p->flag = false;
				if (EV_SYS_NEXT == p->event)
				{
					p->menu_idx = (p->menu_idx + 1) % MENU_QTY;
					sys_show_menu(p);
				}
				else if (EV_SYS_ESCAPE == p->event)
				{
					sys_enter_idle(p);
				}
				else if (EV_SYS_ENTER == p->event)
				{
					if (MENU_MANUAL == p->menu_idx)
					{
						p->temp_edit_c = p->temp_set_c;
						p->state = ST_SYS_SET_TEMP;
						sys_show_set_temp(p);
					}
					else
					{
						p->recipe_idx = 0;
						p->state = ST_SYS_SEL_RECIPE;
						sys_show_recipe(p);
					}
				}
			}
			break;

		case ST_SYS_SET_TEMP:
			if (p->flag)
			{
				p->flag = false;
				if (EV_SYS_NEXT == p->event)
				{
					p->temp_edit_c += SYS_TEMP_STEP_C;
					if (SYS_TEMP_MAX_C < p->temp_edit_c)
						p->temp_edit_c = SYS_TEMP_MIN_C;
					sys_show_set_temp(p);
				}
				else if (EV_SYS_ESCAPE == p->event)
				{
					/* Volver sin guardar */
					p->state = ST_SYS_MENU;
					sys_show_menu(p);
				}
				else if (EV_SYS_ENTER == p->event)
				{
					p->time_edit_min = p->time_set_min;
					p->state = ST_SYS_SET_TIME;
					sys_show_set_time(p);
				}
			}
			break;

		case ST_SYS_SET_TIME:
			if (p->flag)
			{
				p->flag = false;
				if (EV_SYS_NEXT == p->event)
				{
					p->time_edit_min += SYS_TIME_STEP_MIN;
					if (SYS_TIME_MAX_MIN < p->time_edit_min)
						p->time_edit_min = SYS_TIME_MIN_MIN;
					sys_show_set_time(p);
				}
				else if (EV_SYS_ESCAPE == p->event)
				{
					p->state = ST_SYS_SET_TEMP;
					sys_show_set_temp(p);
				}
				else if (EV_SYS_ENTER == p->event)
				{
					/* Guardar valores editados e iniciar (CU 1) */
					p->temp_set_c = p->temp_edit_c;
					p->time_set_min = p->time_edit_min;
					sys_start(p);
				}
			}
			break;

		case ST_SYS_SEL_RECIPE:
			if (p->flag)
			{
				p->flag = false;
				if (EV_SYS_NEXT == p->event)
				{
					p->recipe_idx = (p->recipe_idx + 1) % SYS_RECIPE_QTY;
					sys_show_recipe(p);
				}
				else if (EV_SYS_ESCAPE == p->event)
				{
					p->state = ST_SYS_MENU;
					sys_show_menu(p);
				}
				else if (EV_SYS_ENTER == p->event)
				{
					recipe_t r;
					if (task_eeprom_get_recipe(p->recipe_idx, &r))
					{
						sys_load_recipe(p, &r);
						sys_start(p);
					}
				}
			}
			break;

		/* ------------------------------------------------ NORMAL: cocción */
		case ST_SYS_PREHEAT:
			if (p->flag)
			{
				p->flag = false;
				/* STOP: B1 y App cortan al instante; ESC pide confirmación */
				if (sys_stop_requested(p))
				{
					sys_cancel(p);
					break;
				}
				else if (EV_SYS_ESCAPE == p->event)
				{
					sys_stop_arm(p);
				}
				else if (p->stop_armed && (EV_SYS_ENTER == p->event))
				{
					sys_stop_disarm(p);		/* ENTER = "No, seguir cocinando" */
				}
				else if ((EV_SYS_NEXT == p->event) || (EV_SYS_BLE_PAUSE == p->event))
				{
					sys_stop_disarm(p);
					p->state_before_pause = ST_SYS_PREHEAT;
					task_control_off();
					p->state = ST_SYS_PAUSED;
					p->tick_refresh = 0;
					break;
				}
			}
			if (task_control_setpoint_reached())
			{
				/* Llegó a temperatura: arranca el temporizador */
				put_event_task_actuator(EV_ACT_PULSE, ID_BUZZER);
				task_ble_notify("INFO:PREHEAT_DONE");
				p->tick = DEL_SYS_1S;
				p->state = ST_SYS_COOKING;
				p->tick_refresh = 0;
			}
			else if (0 == p->tick_refresh)
			{
				p->tick_refresh = DEL_SYS_REFRESH;
				sys_show_running(p);
			}
			break;

		case ST_SYS_COOKING:
			if (p->flag)
			{
				p->flag = false;
				/* STOP: B1 y App cortan al instante; ESC pide confirmación */
				if (sys_stop_requested(p))
				{
					sys_cancel(p);
					break;
				}
				else if (EV_SYS_ESCAPE == p->event)
				{
					sys_stop_arm(p);
				}
				else if (p->stop_armed && (EV_SYS_ENTER == p->event))
				{
					sys_stop_disarm(p);		/* ENTER = "No, seguir cocinando" */
				}
				else if ((EV_SYS_NEXT == p->event) || (EV_SYS_BLE_PAUSE == p->event))
				{
					sys_stop_disarm(p);
					p->state_before_pause = ST_SYS_COOKING;
					task_control_off();
					p->state = ST_SYS_PAUSED;
					p->tick_refresh = 0;
					break;
				}
			}
			/* Temporizador de cocción (2.4) */
			if (0 < p->tick)
				p->tick--;
			if (0 == p->tick)
			{
				p->tick = DEL_SYS_1S;
				if (0 < p->time_left_s)
					p->time_left_s--;

				if (0 == p->time_left_s)
				{
					/* Fin de cocción (6.2) */
					task_control_off();
					put_event_task_actuator(EV_ACT_BLINK, ID_BUZZER);
					task_ble_notify("INFO:DONE");
					sys_lcd("COCCION TERMINAD", "ENTER p/ salir  ");
					p->tick = DEL_SYS_DONE_BUZZER;
					p->state = ST_SYS_DONE;
					break;
				}
			}
			if (0 == p->tick_refresh)
			{
				p->tick_refresh = DEL_SYS_REFRESH;
				sys_show_running(p);
			}
			break;

		case ST_SYS_PAUSED:
			if (p->flag)
			{
				p->flag = false;
				if (sys_stop_requested(p))
				{
					sys_cancel(p);
					break;
				}
				else if (EV_SYS_ESCAPE == p->event)
				{
					sys_stop_arm(p);
				}
				else if (p->stop_armed && (EV_SYS_ENTER == p->event))
				{
					sys_stop_disarm(p);		/* ENTER = "No": sigue en pausa */
				}
				else if ((EV_SYS_ENTER == p->event) || (EV_SYS_BLE_START == p->event))
				{
					sys_stop_disarm(p);
					task_control_set(true, p->temp_set_c, p->heat_mode);
					p->state = p->state_before_pause;
					p->tick_refresh = 0;
					break;
				}
			}
			if (0 == p->tick_refresh)
			{
				char row1[COLUMNS + 1];
				p->tick_refresh = DEL_SYS_REFRESH;
				if (p->stop_armed)
				{
					sys_show_stop_confirm();
				}
				else
				{
					snprintf(row1, sizeof(row1), "Resta %02u:%02u ENT",
							 (unsigned)((p->time_left_s / 60ul) % 1000ul), (unsigned)(p->time_left_s % 60ul));
					sys_lcd("PAUSA  ESC=Cancl", row1);
				}
			}
			break;

		case ST_SYS_DONE:
			if (0 < p->tick)
			{
				p->tick--;
				if (0 == p->tick)
					put_event_task_actuator(EV_ACT_OFF, ID_BUZZER);
			}
			if (p->flag)
			{
				p->flag = false;
				if ((EV_SYS_ENTER == p->event) || (EV_SYS_ESCAPE == p->event) ||
					(EV_SYS_STOP == p->event) || (EV_SYS_BLE_STOP == p->event))
				{
					put_event_task_actuator(EV_ACT_OFF, ID_BUZZER);
					sys_enter_idle(p);
				}
			}
			break;

		/* ------------------------------------------------ FALLA */
		case ST_SYS_FAULT:
			/* ¿Desapareció la causa? Se silencia y se espera el reset manual */
			if (!p->fault_ok && sys_fault_cleared(p))
			{
				p->fault_ok = true;
				put_event_task_actuator(EV_ACT_OFF, ID_BUZZER);
				sys_lcd("FALLA superada  ", "ESC p/ reset    ");
			}
			else if (p->fault_ok && !sys_fault_cleared(p))
			{
				/* La condición volvió antes del reset: se rearma la alarma */
				sys_enter_fault(p, p->fault_cause);
			}

			if (p->flag)
			{
				p->flag = false;
				/* Sólo se sale con reset manual (ESC o B1) y la causa superada */
				if (((EV_SYS_ESCAPE == p->event) || (EV_SYS_STOP == p->event)) &&
					p->fault_ok)
				{
					put_event_task_actuator(EV_ACT_OFF, ID_BUZZER);
					sys_enter_idle(p);
				}
			}
			break;

		default:
			sys_outputs_off();
			sys_enter_idle(p);
			break;
	}

	/* Alarma relativa al objetivo (sólo durante la cocción) */
	sys_check_over_setpoint(p);

	/* Evento no consumido por ningún estado */
	p->flag = false;
}

/* Eventos independientes del estado: Dip Switches, falla, EEPROM, recetas */
static void sys_handle_common_event(task_system_dta_t *p)
{
	bool consumed = true;

	switch (p->event)
	{
		case EV_SYS_DIP_TOP_ON:		p->heat_mode |= HEAT_TOP;		break;
		case EV_SYS_DIP_TOP_OFF:	p->heat_mode &= ~HEAT_TOP;		break;
		case EV_SYS_DIP_BOTTOM_ON:	p->heat_mode |= HEAT_BOTTOM;	break;
		case EV_SYS_DIP_BOTTOM_OFF:	p->heat_mode &= ~HEAT_BOTTOM;	break;
		case EV_SYS_DIP_FAN_ON:		p->heat_mode |= HEAT_FAN;		break;
		case EV_SYS_DIP_FAN_OFF:	p->heat_mode &= ~HEAT_FAN;		break;

		case EV_SYS_DIP_BLE_ON:
			p->ble_enabled = true;
			task_ble_set_enabled(true);
			break;

		case EV_SYS_DIP_BLE_OFF:
			p->ble_enabled = false;
			task_ble_set_enabled(false);
			break;

		case EV_SYS_OVERTEMP:
		case EV_SYS_SENSOR_FAIL:
			/* La falla absoluta reemplaza a la relativa (es más grave) */
			if ((ST_SYS_FAULT != p->state) || (EV_SYS_OVER_SP == p->fault_cause))
				sys_enter_fault(p, p->event);
			break;

		case EV_SYS_CFG_LOADED:
		{
			/* Recupera la última configuración válida (8.2) */
			recipe_t r;
			task_eeprom_get_last(&r);
			if ((SYS_TEMP_MIN_C <= r.temp_c) && (SYS_TEMP_MAX_C >= r.temp_c) &&
				(SYS_TIME_MIN_MIN <= r.time_min) && (SYS_TIME_MAX_MIN >= r.time_min))
			{
				p->temp_set_c = r.temp_c;
				p->time_set_min = r.time_min;
			}
			break;
		}

		case EV_SYS_BLE_SAVE_RECIPE:
		{
			uint32_t slot;
			recipe_t r;
			task_ble_get_params(&slot, &r);
			task_eeprom_set_recipe(slot, &r);
			break;
		}

		default:
			consumed = false;
			break;
	}

	/* Cambio de fuente de calor con el horno funcionando (3.3) */
	if (consumed && ((ST_SYS_PREHEAT == p->state) || (ST_SYS_COOKING == p->state)))
		task_control_set(true, p->temp_set_c, p->heat_mode);

	if (consumed)
		p->flag = false;
}

static void sys_enter_idle(task_system_dta_t *p)
{
	sys_outputs_off();
	put_event_task_actuator(EV_ACT_OFF, ID_LED_HEAT);
	put_event_task_actuator(EV_ACT_OFF, ID_LED_SETPOINT);
	put_event_task_actuator(EV_ACT_ON, ID_LED_IDLE);
	p->time_left_s = 0;
	p->state = ST_SYS_IDLE;
	p->tick_refresh = 0;
}

static void sys_enter_fault(task_system_dta_t *p, task_system_ev_t cause)
{
	sys_outputs_off();
	p->fault_cause = cause;
	p->fault_ok = false;
	p->tick_over_sp = 0;
	p->state = ST_SYS_FAULT;

	/* Alarma: buzzer continuo (6.3) y LEDs titilando (4.4) */
	put_event_task_actuator(EV_ACT_ON, ID_BUZZER);
	put_event_task_actuator(EV_ACT_BLINK, ID_LED_IDLE);
	put_event_task_actuator(EV_ACT_BLINK, ID_LED_HEAT);
	put_event_task_actuator(EV_ACT_BLINK, ID_LED_SETPOINT);

	/* Mensaje en el LCD (2.5) y aviso a la App (7.5) */
	if (EV_SYS_OVERTEMP == cause)
	{
		sys_lcd("!!   FALLA    !!", "SOBRETEMPERATURA");
		task_ble_notify("ALARM:OVERTEMP");
	}
	else if (EV_SYS_OVER_SP == cause)
	{
		sys_lcd("!!   FALLA    !!", "TEMP > OBJETIVO ");
		task_ble_notify("ALARM:OVER_SP");
	}
	else
	{
		sys_lcd("!!   FALLA    !!", "SENSOR DE TEMP. ");
		task_ble_notify("ALARM:SENSOR");
	}

}

/* STOP inmediato: B1, App, o segundo ESC dentro de la ventana */
static bool sys_stop_requested(task_system_dta_t *p)
{
	return ((EV_SYS_STOP == p->event) || (EV_SYS_BLE_STOP == p->event) ||
			((EV_SYS_ESCAPE == p->event) && p->stop_armed));
}

/* Primer ESC: pide confirmación (la cocción sigue mientras tanto) */
static void sys_stop_arm(task_system_dta_t *p)
{
	p->stop_armed = true;
	p->tick_confirm = DEL_SYS_STOP_CONFIRM;
	put_event_task_actuator(EV_ACT_PULSE, ID_BUZZER);
	p->tick_refresh = 0;
}

static void sys_stop_disarm(task_system_dta_t *p)
{
	if (p->stop_armed)
	{
		p->stop_armed = false;
		p->tick_confirm = 0;
		p->tick_refresh = 0;	/* Redibuja la pantalla normal */
	}
}

/* Alarma relativa: durante la cocción, temperatura > objetivo + margen
 * durante SYS_OVER_SP_DELAY_MS seguidos -> FALLA.
 * Sólo se vigila después de que la temperatura estuvo al menos una vez
 * dentro del rango: así, iniciar una receta de 100 °C con el horno todavía
 * a 200 °C (por la cocción anterior) no dispara una falsa alarma. */
static void sys_check_over_setpoint(task_system_dta_t *p)
{
	int16_t temp = task_adc_get_temp_c();
	int16_t limit = (int16_t)p->temp_set_c + SYS_OVER_SP_MARGIN_C;

	if ((ST_SYS_PREHEAT != p->state) && (ST_SYS_COOKING != p->state) &&
		(ST_SYS_PAUSED != p->state))
	{
		p->tick_over_sp = 0;
		return;
	}

	if (temp < limit)
	{
		p->over_sp_armed = true;
		p->tick_over_sp = 0;
		return;
	}

	if (!p->over_sp_armed)
		return;

	if (SYS_OVER_SP_DELAY_MS > p->tick_over_sp)
		p->tick_over_sp++;

	if (SYS_OVER_SP_DELAY_MS <= p->tick_over_sp)
		sys_enter_fault(p, EV_SYS_OVER_SP);
}

/* ¿Ya no está la condición que causó la falla? */
static bool sys_fault_cleared(task_system_dta_t *p)
{
	if (!task_adc_temp_is_safe())
		return false;

	if (EV_SYS_OVER_SP == p->fault_cause)
		return (task_adc_get_temp_c() <=
				((int16_t)p->temp_set_c + SYS_OVER_SP_MARGIN_C - SYS_OVER_SP_HYST_C));

	return true;
}

static void sys_show_stop_confirm(void)
{
	sys_lcd("Cancelar coccion", "ESC=Si ENTER=No ");
}

static void sys_cancel(task_system_dta_t *p)
{
	sys_stop_disarm(p);
	sys_outputs_off();
	put_event_task_actuator(EV_ACT_PULSE, ID_BUZZER);
	task_ble_notify("ALARM:CANCELLED");
	sys_enter_idle(p);
	/* Mensaje de cancelación (CU 3) antes de volver al reposo */
	sys_lcd("COCCION         ", "CANCELADA       ");
	p->tick_msg = DEL_SYS_MSG;
}

/* Valida la configuración y arranca el precalentamiento */
static bool sys_start(task_system_dta_t *p)
{
	recipe_t last;

	if (0 == (HEAT_RESISTORS & p->heat_mode))
	{
		put_event_task_actuator(EV_ACT_PULSE, ID_BUZZER);
		sys_lcd("Sin resistencia ", "Active DIP 1 o 2");
		p->tick_msg = DEL_SYS_MSG;	/* El reposo no pisa el mensaje */
		task_ble_notify("ERR:NO_HEAT_SOURCE");
		if (ST_SYS_IDLE != p->state)
			sys_enter_idle(p);
		return false;
	}

	if (!task_adc_temp_is_safe())
	{
		sys_enter_fault(p, EV_SYS_SENSOR_FAIL);
		return false;
	}

	/* Guarda la última configuración usada (8.2) */
	last.temp_c = p->temp_set_c;
	last.time_min = p->time_set_min;
	last.heat_mode = p->heat_mode;
	task_eeprom_set_last(&last);

	p->time_left_s = (uint32_t)p->time_set_min * 60ul;

	/* La alarma relativa se arma recién cuando la temperatura entra en rango */
	p->over_sp_armed = false;
	p->tick_over_sp = 0;

	/* Confirmación sonora (6.1) e indicadores */
	put_event_task_actuator(EV_ACT_PULSE, ID_BUZZER);
	put_event_task_actuator(EV_ACT_OFF, ID_LED_IDLE);
	task_control_set(true, p->temp_set_c, p->heat_mode);
	task_pwm_set_light(true);
	task_ble_notify("INFO:START");

	p->state = ST_SYS_PREHEAT;
	p->tick_refresh = 0;
	return true;
}

static void sys_load_recipe(task_system_dta_t *p, const recipe_t *p_recipe)
{
	p->temp_set_c = p_recipe->temp_c;
	p->time_set_min = p_recipe->time_min;
	/* La fuente de calor la siguen mandando los Dip Switches */
}

static void sys_outputs_off(void)
{
	task_control_off();
	task_pwm_set_light(false);
}

/* ------------------------------------------------------------ Pantallas */
static void sys_lcd(const char *row0, const char *row1)
{
	char line[COLUMNS + 1];

	snprintf(line, sizeof(line), "%-16.16s", row0);
	put_event_task_display(0, 0, line);
	snprintf(line, sizeof(line), "%-16.16s", row1);
	put_event_task_display(0, 1, line);
}

static const char *sys_mode_str(uint8_t heat_mode)
{
	static char str[4];

	str[0] = (HEAT_TOP & heat_mode) ? 'S' : '-';
	str[1] = (HEAT_BOTTOM & heat_mode) ? 'I' : '-';
	str[2] = (HEAT_FAN & heat_mode) ? 'V' : '-';
	str[3] = '\0';
	return str;
}

static void sys_show_idle(task_system_dta_t *p)
{
	char row1[COLUMNS + 1];

	snprintf(row1, sizeof(row1), "T:%3dC %s %s", (int)task_adc_get_temp_c(),
			 sys_mode_str(p->heat_mode), p->ble_enabled ? "BT" : "  ");
	sys_lcd("HORNO   ENT=Menu", row1);
}

static void sys_show_menu(task_system_dta_t *p)
{
	sys_lcd("Menu principal",
			(MENU_MANUAL == p->menu_idx) ? "> Coccion manual" : "> Recetas");
}

static void sys_show_set_temp(task_system_dta_t *p)
{
	char row1[COLUMNS + 1];

	snprintf(row1, sizeof(row1), "> %3u C", (unsigned)p->temp_edit_c);
	sys_lcd("Temp. objetivo", row1);
}

static void sys_show_set_time(task_system_dta_t *p)
{
	char row1[COLUMNS + 1];

	snprintf(row1, sizeof(row1), "> %3u min", (unsigned)p->time_edit_min);
	sys_lcd("Tiempo coccion", row1);
}

static void sys_show_recipe(task_system_dta_t *p)
{
	char row0[COLUMNS + 1];
	char row1[COLUMNS + 1];
	recipe_t r;

	task_eeprom_get_recipe(p->recipe_idx, &r);
	snprintf(row0, sizeof(row0), "Receta %u/%u", (unsigned)((p->recipe_idx + 1) % 10u), (unsigned)SYS_RECIPE_QTY);
	snprintf(row1, sizeof(row1), "%3uC %3umin %s", (unsigned)r.temp_c, (unsigned)r.time_min,
			 sys_mode_str(r.heat_mode));
	sys_lcd(row0, row1);
}

/* Temperatura actual / objetivo (2.3) y tiempo restante (2.4) */
static void sys_show_running(task_system_dta_t *p)
{
	char row0[COLUMNS + 1];
	char row1[COLUMNS + 1];

	if (p->stop_armed)
	{
		sys_show_stop_confirm();
		return;
	}

	snprintf(row0, sizeof(row0), "T:%3d/%3uC %s", (int)task_adc_get_temp_c(),
			 (unsigned)p->temp_set_c, sys_mode_str(p->heat_mode));

	if (ST_SYS_PREHEAT == p->state)
		snprintf(row1, sizeof(row1), "Precalentando...");
	else
		snprintf(row1, sizeof(row1), "Resta %02u:%02u", (unsigned)((p->time_left_s / 60ul) % 1000ul),
				 (unsigned)(p->time_left_s % 60ul));

	sys_lcd(row0, row1);
}

/********************** end of file ******************************************/
