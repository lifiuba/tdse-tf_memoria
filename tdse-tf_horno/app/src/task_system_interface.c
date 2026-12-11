/*
 * task_system_interface.c
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Cola circular de eventos de task_system (basada en el TP3) y funciones
 * de consulta del estado del horno.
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

/********************** macros and definitions *******************************/
#define EMPTY			(255ul)
#define QUEUE_LENGTH	(16ul)

/********************** internal data declaration ****************************/
typedef struct
{
	uint32_t			head;
	uint32_t			tail;
	uint32_t			count;
	task_system_ev_t	queue[QUEUE_LENGTH];
} event_task_system_queue_t;

/********************** internal data definition *****************************/
static event_task_system_queue_t event_task_system_queue;

static const char *const state_name[] = {
	"IDLE", "MENU", "SET_TEMP", "SET_TIME", "SEL_RECIPE",
	"PREHEAT", "COOKING", "PAUSED", "DONE", "FAULT"
};

/********************** external functions definition ************************/
void init_event_task_system(void)
{
	uint32_t i;

	event_task_system_queue.head = 0;
	event_task_system_queue.tail = 0;
	event_task_system_queue.count = 0;

	for (i = 0; i < QUEUE_LENGTH; i++)
		event_task_system_queue.queue[i] = (task_system_ev_t)EMPTY;
}

void put_event_task_system(task_system_ev_t event)
{
	/* Descarta el evento si la cola está llena (no pisa eventos pendientes) */
	if (QUEUE_LENGTH <= event_task_system_queue.count)
		return;

	event_task_system_queue.count++;
	event_task_system_queue.queue[event_task_system_queue.head++] = event;

	if (QUEUE_LENGTH == event_task_system_queue.head)
		event_task_system_queue.head = 0;
}

task_system_ev_t get_event_task_system(void)
{
	task_system_ev_t event;

	event_task_system_queue.count--;
	event = event_task_system_queue.queue[event_task_system_queue.tail];
	event_task_system_queue.queue[event_task_system_queue.tail++] = (task_system_ev_t)EMPTY;

	if (QUEUE_LENGTH == event_task_system_queue.tail)
		event_task_system_queue.tail = 0;

	return event;
}

bool any_event_task_system(void)
{
	return (0 < event_task_system_queue.count);
}

task_system_st_t task_system_get_state(void)
{
	return task_system_dta_list[0].state;
}

const char *task_system_get_state_name(void)
{
	task_system_st_t state = task_system_dta_list[0].state;

	if ((uint32_t)state < (sizeof(state_name) / sizeof(state_name[0])))
		return state_name[state];

	return "?";
}

uint16_t task_system_get_temp_set(void)
{
	return task_system_dta_list[0].temp_set_c;
}

uint32_t task_system_get_time_left(void)
{
	return task_system_dta_list[0].time_left_s;
}

/********************** end of file ******************************************/
