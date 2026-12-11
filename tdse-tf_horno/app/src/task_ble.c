/*
 * task_ble.c
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Grupo 02 - 2026 2doC - Curso 01
 *
 * Comunicación con la App vía módulo HM-10 (BLE) sobre USART3 (PC10/PC11,
 * 9600 bps). Recepción por interrupción byte a byte en un buffer circular;
 * la tarea arma líneas, interpreta comandos y genera eventos a task_system.
 * La transmisión también es por interrupción (HAL_UART_Transmit_IT).
 *
 * Protocolo (texto, una orden por línea, terminada en '\n' o '\r'):
 *   START              Inicia / reanuda la cocción con la config. actual
 *   PAUSE              Pausa la cocción
 *   STOP               Parada de emergencia
 *   STATUS             Pide el estado inmediato
 *   SET:<temp>,<min>   Fija temperatura [°C] y tiempo [min]
 *   REC:<n>,<temp>,<min>[,<modo>]  Guarda la receta n (1..4) en EEPROM
 *   RUN:<n>            Carga e inicia la receta n
 * Respuestas: "OK:<cmd>" o "ERR:<motivo>".
 * Estado periódico (1 s): "ST:<estado>,T:<temp>,SP:<setpoint>,R:<mm:ss>"
 * Alarmas: "ALARM:<motivo>"
 *
 * Requisitos: 7.1 a 7.5
 */

/********************** inclusions *******************************************/
/* Project includes */
#include "main.h"
#include <stdio.h>
#include <string.h>

/* Demo includes */
#include "logger.h"
#include "dwt.h"

/* Application & Tasks includes */
#include "board.h"
#include "app.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_adc_interface.h"
#include "task_ble_interface.h"

/********************** macros and definitions *******************************/
#define BLE_RX_RING_LEN		(64ul)
#define BLE_LINE_LEN		(32ul)
#define BLE_TX_QUEUE_LEN	(4ul)
#define BLE_TX_MSG_LEN		(48ul)
#define BLE_STATUS_PERIOD_MS (1000ul)
#define BLE_ERR_MIN_PERIOD_MS (1000ul)	/* Como mucho un ERR:CMD por segundo */

/* MODO DE PRUEBA DEL ENLACE (poner en 1 sólo para diagnosticar el cableado):
 *  - Todo byte que llega por PC11 se devuelve por PC10 (eco).
 *  - Cada 1 s se envía "PING <n> rx=<bytes recibidos>", sin importar el DIP4.
 *  - No se interpretan comandos.
 * En la app: si llegan los PING, funciona placa -> HM-10 -> celular.
 * Si lo que escriben vuelve como eco y rx= aumenta, funciona celular -> placa. */
#define BLE_TEST_ECHO		(0)

/********************** internal data declaration ****************************/
typedef struct
{
	uint32_t			tick;
	bool				enabled;

	/* Recepción (ISR -> tarea) */
	uint8_t				rx_byte;
	uint8_t				rx_ring[BLE_RX_RING_LEN];
	volatile uint32_t	rx_head;	/* Escribe la ISR */
	uint32_t			rx_tail;	/* Lee la tarea */
	char				line[BLE_LINE_LEN];
	uint32_t			line_len;
	bool				line_bad;	/* La línea trajo bytes no imprimibles (ruido) */

	/* Transmisión (tarea -> ISR) */
	char				tx_queue[BLE_TX_QUEUE_LEN][BLE_TX_MSG_LEN];
	uint32_t			tx_head;
	uint32_t			tx_tail;
	uint32_t			tx_count;
	char				tx_buf[BLE_TX_MSG_LEN];
	volatile bool		tx_busy;

	/* Diagnóstico */
	uint32_t			rx_count;	/* Bytes recibidos desde el arranque */
	uint32_t			err_tick;	/* HAL_GetTick() del último ERR:CMD */
	uint32_t			ping;

	/* Parámetros del último comando */
	uint32_t			slot;
	recipe_t			recipe;
} task_ble_dta_t;

/********************** internal functions declaration ***********************/
static void ble_process_line(task_ble_dta_t *p);
static void ble_send(const char *msg);
static void ble_send_status(void);
static void ble_tx_kick(task_ble_dta_t *p);
static bool parse_uint(const char **pp, uint32_t *p_value);

/********************** internal data definition *****************************/
const char *p_task_ble 		= "Task BLE (HM-10, UART Interrupts)";
const char *p_task_ble_		= "Non-Blocking Code";

static task_ble_dta_t task_ble_dta;

/********************** external data definition *****************************/
extern UART_HandleTypeDef huart3;

/********************** external functions definition ************************/
void task_ble_init(void *parameters)
{
	task_ble_dta_t *p = &task_ble_dta;

	/* Print out: Task Initialized */
	LOGGER_INFO(" ");
	LOGGER_INFO("  %s is running - Tick [mS] = %lu", GET_NAME(task_ble_init), HAL_GetTick());
	LOGGER_INFO("   %s is a %s", GET_NAME(task_ble), p_task_ble);
	LOGGER_INFO("   %s is a %s", GET_NAME(task_ble), p_task_ble_);

	memset(p, 0, sizeof(task_ble_dta_t));
	p->enabled = false;
	p->err_tick = HAL_GetTick() - BLE_ERR_MIN_PERIOD_MS;
	p->tick = BLE_STATUS_PERIOD_MS;

	/* Arranca la recepción por interrupción */
	HAL_UART_Receive_IT(&huart3, &p->rx_byte, 1);
}

void task_ble_update(void *parameters)
{
	task_ble_dta_t *p = &task_ble_dta;
	char c;

#if (1 == BLE_TEST_ECHO)
	/* Modo de prueba: eco de lo recibido y PING periódico */
	{
		char echo[BLE_TX_MSG_LEN];
		uint32_t n = 0;

		while ((p->rx_tail != p->rx_head) && (n < (BLE_TX_MSG_LEN - 3)))
		{
			c = (char)p->rx_ring[p->rx_tail];
			p->rx_tail = (p->rx_tail + 1) % BLE_RX_RING_LEN;
			if (('\r' != c) && ('\n' != c))
				echo[n++] = ((c < ' ') || (c > '~')) ? '?' : c;
		}
		if (0 < n)
		{
			echo[n] = '\0';
			ble_send(echo);
		}
		if (0 < p->tick)
			p->tick--;
		if (0 == p->tick)
		{
			p->tick = BLE_STATUS_PERIOD_MS;
			snprintf(echo, sizeof(echo), "PING %lu rx=%lu", ++p->ping, p->rx_count);
			ble_send(echo);
		}
		ble_tx_kick(p);
		return;
	}
#endif

	/* 1. Consumir bytes recibidos y armar líneas */
	while (p->rx_tail != p->rx_head)
	{
		c = (char)p->rx_ring[p->rx_tail];
		p->rx_tail = (p->rx_tail + 1) % BLE_RX_RING_LEN;

		if (('\n' == c) || ('\r' == c))
		{
			if ((0 < p->line_len) && !p->line_bad)
			{
				p->line[p->line_len] = '\0';
				ble_process_line(p);
			}
			/* Una línea con ruido se descarta sin responder */
			p->line_len = 0;
			p->line_bad = false;
		}
		else if ((c < ' ') || (c > '~'))
		{
			/* Byte no imprimible: ruido en la línea RX o error de baudios */
			p->line_bad = true;
		}
		else if ((BLE_LINE_LEN - 1) > p->line_len)
		{
			p->line[p->line_len++] = c;
		}
		else
		{
			/* Línea demasiado larga: se descarta */
			p->line_bad = true;
		}
	}

	/* 2. Estado periódico hacia la App */
	if (0 < p->tick)
		p->tick--;
	if (0 == p->tick)
	{
		p->tick = BLE_STATUS_PERIOD_MS;
		if (p->enabled)
			ble_send_status();
	}

	/* 3. Transmitir lo pendiente */
	ble_tx_kick(p);
}

void task_ble_set_enabled(bool enabled)
{
	task_ble_dta.enabled = enabled;
	if (enabled)
		ble_send("OK:BLE_ON");
}

void task_ble_get_params(uint32_t *p_slot, recipe_t *p_recipe)
{
	*p_slot = task_ble_dta.slot;
	*p_recipe = task_ble_dta.recipe;
}

void task_ble_notify(const char *msg)
{
	if (task_ble_dta.enabled)
		ble_send(msg);
}

void task_ble_rx_cplt_isr(void)
{
	task_ble_dta_t *p = &task_ble_dta;
	uint32_t next = (p->rx_head + 1) % BLE_RX_RING_LEN;

	p->rx_count++;

	/* Si el buffer está lleno se pierde el byte */
	if (next != p->rx_tail)
	{
		p->rx_ring[p->rx_head] = p->rx_byte;
		p->rx_head = next;
	}
	HAL_UART_Receive_IT(&huart3, &p->rx_byte, 1);
}

void task_ble_tx_done_isr(void)
{
	task_ble_dta.tx_busy = false;
}

void task_ble_error_isr(void)
{
	/* Overrun / ruido en RX: se descarta la línea en curso y se rearma la
	 * recepción. La transmisión no se toca: sigue hasta TxCpltCallback. */
	task_ble_dta.line_bad = true;
	HAL_UART_Receive_IT(&huart3, &task_ble_dta.rx_byte, 1);
}

/********************** internal functions definition ************************/
static void ble_process_line(task_ble_dta_t *p)
{
	const char *s = p->line;
	uint32_t a, b, c, d;

	/* Se ignoran en silencio: los avisos propios del HM-10 (OK+CONN,
	 * OK+LOST) y nuestros propios mensajes si vuelven por un eco (TX y RX
	 * en contacto). Responderles generaría una tormenta de ERR:CMD. */
	if ((0 == strncmp(s, "OK", 2)) || (0 == strncmp(s, "ST:", 3)) ||
		(0 == strncmp(s, "ERR:", 4)) || (0 == strncmp(s, "INFO:", 5)) ||
		(0 == strncmp(s, "ALARM:", 6)))
	{
		return;
	}

	if (0 == strcmp(s, "STATUS"))
	{
		ble_send_status();
		return;
	}

	if (!p->enabled)
	{
		ble_send("ERR:BLE_OFF");
		return;
	}

	if (0 == strcmp(s, "START"))
	{
		put_event_task_system(EV_SYS_BLE_START);
		ble_send("OK:START");
	}
	else if (0 == strcmp(s, "PAUSE"))
	{
		put_event_task_system(EV_SYS_BLE_PAUSE);
		ble_send("OK:PAUSE");
	}
	else if (0 == strcmp(s, "STOP"))
	{
		put_event_task_system(EV_SYS_BLE_STOP);
		ble_send("OK:STOP");
	}
	else if (0 == strncmp(s, "SET:", 4))
	{
		s += 4;
		if (parse_uint(&s, &a) && (',' == *s++) && parse_uint(&s, &b) &&
			(SYS_TEMP_MIN_C <= a) && (SYS_TEMP_MAX_C >= a) &&
			(SYS_TIME_MIN_MIN <= b) && (SYS_TIME_MAX_MIN >= b))
		{
			p->recipe.temp_c = (uint16_t)a;
			p->recipe.time_min = (uint8_t)b;
			p->recipe.heat_mode = 0;	/* La fuente la fijan los Dip Switches */
			put_event_task_system(EV_SYS_BLE_SET);
			ble_send("OK:SET");
		}
		else
		{
			ble_send("ERR:SET");
		}
	}
	else if (0 == strncmp(s, "REC:", 4))
	{
		s += 4;
		d = HEAT_TOP | HEAT_BOTTOM;
		if (parse_uint(&s, &a) && (',' == *s++) && parse_uint(&s, &b) &&
			(',' == *s++) && parse_uint(&s, &c) &&
			((('\0' == *s)) || ((',' == *s++) && parse_uint(&s, &d))) &&
			(1 <= a) && (SYS_RECIPE_QTY >= a) &&
			(SYS_TEMP_MIN_C <= b) && (SYS_TEMP_MAX_C >= b) &&
			(SYS_TIME_MIN_MIN <= c) && (SYS_TIME_MAX_MIN >= c))
		{
			p->slot = a - 1;
			p->recipe.temp_c = (uint16_t)b;
			p->recipe.time_min = (uint8_t)c;
			p->recipe.heat_mode = (uint8_t)(d & (HEAT_TOP | HEAT_BOTTOM | HEAT_FAN));
			put_event_task_system(EV_SYS_BLE_SAVE_RECIPE);
			ble_send("OK:REC");
		}
		else
		{
			ble_send("ERR:REC");
		}
	}
	else if (0 == strncmp(s, "RUN:", 4))
	{
		s += 4;
		if (parse_uint(&s, &a) && (1 <= a) && (SYS_RECIPE_QTY >= a))
		{
			p->slot = a - 1;
			put_event_task_system(EV_SYS_BLE_RUN_RECIPE);
			ble_send("OK:RUN");
		}
		else
		{
			ble_send("ERR:RUN");
		}
	}
	else
	{
		/* Limitado: un eco o ruido nunca puede armar una tormenta */
		if ((HAL_GetTick() - p->err_tick) >= BLE_ERR_MIN_PERIOD_MS)
		{
			p->err_tick = HAL_GetTick();
			ble_send("ERR:CMD");
		}
	}
}

static void ble_send_status(void)
{
	char msg[BLE_TX_MSG_LEN];
	uint32_t left = task_system_get_time_left();

	snprintf(msg, sizeof(msg), "ST:%s,T:%d,SP:%u,R:%02lu:%02lu",
			 task_system_get_state_name(),
			 (int)task_adc_get_temp_c(),
			 (unsigned)task_system_get_temp_set(),
			 left / 60ul, left % 60ul);
	ble_send(msg);
}

/* Encola un mensaje (se agrega "\r\n") */
static void ble_send(const char *msg)
{
	task_ble_dta_t *p = &task_ble_dta;

	if (BLE_TX_QUEUE_LEN <= p->tx_count)
		return;

	snprintf(p->tx_queue[p->tx_head], BLE_TX_MSG_LEN, "%s\r\n", msg);
	p->tx_head = (p->tx_head + 1) % BLE_TX_QUEUE_LEN;
	p->tx_count++;
}

static void ble_tx_kick(task_ble_dta_t *p)
{
	if (p->tx_busy || (0 == p->tx_count))
		return;

	/* No pisar tx_buf mientras la UART todavía lo está enviando */
	if (HAL_UART_STATE_READY != huart3.gState)
		return;

	strncpy(p->tx_buf, p->tx_queue[p->tx_tail], BLE_TX_MSG_LEN);
	p->tx_buf[BLE_TX_MSG_LEN - 1] = '\0';

	p->tx_busy = true;
	if (HAL_OK == HAL_UART_Transmit_IT(&huart3, (uint8_t *)p->tx_buf, (uint16_t)strlen(p->tx_buf)))
	{
		p->tx_tail = (p->tx_tail + 1) % BLE_TX_QUEUE_LEN;
		p->tx_count--;
	}
	else
	{
		/* UART ocupada: se reintenta en la próxima vuelta */
		p->tx_busy = false;
	}
}

static bool parse_uint(const char **pp, uint32_t *p_value)
{
	const char *s = *pp;
	uint32_t value = 0;

	if ((*s < '0') || (*s > '9'))
		return false;

	while ((*s >= '0') && (*s <= '9') && (value < 100000ul))
		value = value * 10ul + (uint32_t)(*s++ - '0');

	*pp = s;
	*p_value = value;
	return true;
}

/********************** end of file ******************************************/
