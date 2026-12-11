/*
 * sim.c - Simulación en PC de la lógica del horno (sin placa).
 *
 * Compila las tareas de app/src contra un HAL simulado (mock/) y recorre
 * los casos de uso de la propuesta y las alarmas. Los límites y márgenes se
 * toman de las mismas constantes del firmware, así que la prueba vale tanto
 * con los valores de prueba como con los definitivos.
 *
 * Uso: sh test_pc/run.sh
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "main.h"
#include "board.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_actuator_attribute.h"
#include "task_adc_attribute.h"
#include "task_ble_interface.h"
#include "task_eeprom_interface.h"
#include "task_sensor.h"
#include "task_system.h"
#include "task_actuator.h"
#include "task_adc.h"
#include "task_pwm.h"
#include "task_control.h"
#include "task_ble.h"
#include "task_eeprom.h"

/* ------------------------------------------------------------ HAL simulado */
GPIO_TypeDef GPIOA_ = {0}, GPIOB_ = {1}, GPIOC_ = {2};
static uint16_t in_lvl[3] = {0xFFFF, 0xFFFF, 0xFFFF};	/* pull-ups */
static uint16_t out_lvl[3];
uint32_t mock_ccr;
static uint32_t tick;

GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *g, uint16_t p) { return (in_lvl[g->id] & p) ? GPIO_PIN_SET : GPIO_PIN_RESET; }
void HAL_GPIO_WritePin(GPIO_TypeDef *g, uint16_t p, GPIO_PinState s) { if (s) out_lvl[g->id] |= p; else out_lvl[g->id] &= ~p; }
void HAL_GPIO_TogglePin(GPIO_TypeDef *g, uint16_t p) { out_lvl[g->id] ^= p; }
uint32_t HAL_GetTick(void) { return tick; }

static uint32_t ch, adc_pot = 2048, adc_ntc = 0;
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef *h, ADC_ChannelConfTypeDef *c) { ch = c->Channel; return HAL_OK; }
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef *h) { return HAL_OK; }
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef *h) { return HAL_OK; }
int mock_adc_eoc(void) { return 1; }
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef *h) { return ch == ADC_CHANNEL_POT ? adc_pot : adc_ntc; }
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *h, uint32_t c) { return HAL_OK; }

static char txlog[8192];
static uint8_t *rx_ptr;
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *h, uint8_t *b, uint16_t n) { rx_ptr = b; return HAL_OK; }
HAL_StatusTypeDef HAL_UART_Transmit_IT(UART_HandleTypeDef *h, uint8_t *b, uint16_t n)
{
	if (strlen(txlog) + n >= sizeof(txlog) - 1) memmove(txlog, txlog + 4096, strlen(txlog + 4096) + 1);
	strncat(txlog, (char *)b, n);
	task_ble_tx_done_isr();
	return HAL_OK;
}

uint8_t mock_flash[1024];
static int flash_unlocked;
HAL_StatusTypeDef HAL_FLASH_Unlock(void) { flash_unlocked = 1; return HAL_OK; }
HAL_StatusTypeDef HAL_FLASH_Lock(void) { flash_unlocked = 0; return HAL_OK; }
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *e, uint32_t *pe) { if (!flash_unlocked) return HAL_ERROR; memset(mock_flash, 0xFF, sizeof mock_flash); return HAL_OK; }
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t t, uintptr_t a, uint64_t d) { uint16_t *p = (uint16_t *)a; if (!flash_unlocked || *p != 0xFFFF) return HAL_ERROR; *p = (uint16_t)d; return HAL_OK; }

ADC_HandleTypeDef hadc1; TIM_HandleTypeDef htim3; UART_HandleTypeDef huart3 = {0, HAL_UART_STATE_READY};

/* LCD simulado */
static char lcd[2][17];
void put_event_task_display(uint32_t c, uint32_t r, const char *m) { while (r < 2 && c < 16 && *m) lcd[r][c++] = *m++; }

/* ------------------------------------------------------------ utilidades */
#define SP		(50)						/* Objetivo de las pruebas [°C] */
#define MARGIN	(SYS_OVER_SP_MARGIN_C)
#define HYST	(SYS_OVER_SP_HYST_C)

static double temp_now = 22;
static int ntc_open = 0;
static uint16_t raw_for(double t)
{
	double T = t + 273.15, R = NTC_R0_OHM * exp(NTC_BETA * (1 / T - 1 / NTC_T0_K));
	return (uint16_t)(4095.0 * R / (R + NTC_R_FIX_OHM));
}
static void step(uint32_t n)
{
	for (uint32_t i = 0; i < n; i++) {
		tick++;
		adc_ntc = ntc_open ? 4095 : raw_for(temp_now);
		task_sensor_update(0); task_adc_update(0); task_ble_update(0); task_system_update(0);
		task_control_update(0); task_eeprom_update(0); task_actuator_update(0); task_pwm_update(0);
	}
}
static void press(GPIO_TypeDef *g, uint16_t p) { in_lvl[g->id] &= ~p; step(100); in_lvl[g->id] |= p; step(100); }
static void ble_rx(const char *s) { for (; *s; s++) { *rx_ptr = (uint8_t)*s; task_ble_rx_cplt_isr(); } step(5); }
#define OUT(port, pin) ((out_lvl[(port)->id] & (pin)) ? 1 : 0)
#define BUZ_ON() (OUT(BUZZER_PORT, BUZZER_PIN) == (BUZZER_ON == GPIO_PIN_SET))
static int fails = 0, oks = 0;
#define CHECK(c, msg) do { if (c) { oks++; printf("  ok   %s\n", msg); } else { fails++; printf("  FAIL %s\n", msg); } } while (0)
static void show(const char *t)
{
	printf("[t=%7.1fs] %-16s st=%-10s T=%5.1f LCD|%.16s|%.16s| BUZ=%d\n", tick / 1000.0, t,
		   task_system_get_state_name(), temp_now, lcd[0], lcd[1], BUZ_ON());
}
static const char *tx_mark(void) { return txlog + strlen(txlog); }
static int count(const char *h, const char *n) { int c = 0; for (; (h = strstr(h, n)); h++) c++; return c; }
static void init_all(void)
{
	task_sensor_init(0); task_adc_init(0); task_ble_init(0); task_system_init(0);
	task_control_init(0); task_eeprom_init(0); task_actuator_init(0); task_pwm_init(0);
}

int main(void)
{
	const char *m;
	char cmd[32], msg[64];

	memset(mock_flash, 0xFF, sizeof mock_flash);
	memset(lcd, ' ', sizeof lcd); lcd[0][16] = lcd[1][16] = 0;
	in_lvl[2] &= ~(DIP_1_Pin | DIP_4_Pin);	/* DIP1 (superior) y DIP4 (BT) cerrados */

	printf("Limites: %d-%d C, %d-%d min. Alarma relativa: objetivo + %d C (%lu ms), libera en objetivo + %d C\n",
		   SYS_TEMP_MIN_C, SYS_TEMP_MAX_C, SYS_TIME_MIN_MIN, SYS_TIME_MAX_MIN,
		   MARGIN, (unsigned long)SYS_OVER_SP_DELAY_MS, MARGIN - HYST);

	init_all();
	step(3000); show("arranque");
	CHECK(!strncmp(lcd[0], "HORNO", 5), "pantalla de reposo");
	CHECK(OUT(LED_IDLE_PORT, LED_IDLE_PIN), "LED IDLE encendido al arrancar");
	CHECK(!BUZ_ON(), "buzzer apagado en reposo");

	/* ---- Caso de uso 2: ciclo completo por BLE */
	printf("\n== Ciclo completo por BLE (SET:%d,5)\n", SP);
	snprintf(cmd, sizeof cmd, "SET:%d,5\n", SP);
	m = tx_mark(); ble_rx(cmd); CHECK(strstr(m, "OK:SET") != NULL, "SET -> OK:SET");
	ble_rx("START\n"); step(300); show("START");
	CHECK(task_system_get_state() == ST_SYS_PREHEAT, "precalentando");
	while (temp_now < SP) { temp_now += 1; step(500); }
	show("llega al objetivo"); CHECK(task_system_get_state() == ST_SYS_COOKING, "pasa a coccion");
	step(5ul * 60ul * 1000ul + 1000ul); show("fin");
	CHECK(task_system_get_state() == ST_SYS_DONE, "termina la coccion");
	press(D10_GPIO_Port, D10_Pin); step(500);
	CHECK(task_system_get_state() == ST_SYS_IDLE && !BUZ_ON(), "ENTER vuelve a reposo");

	/* ---- Alarma relativa al objetivo */
	printf("\n== Alarma relativa: objetivo %d C, margen %d C\n", SP, MARGIN);
	temp_now = SP - 2; step(500);
	ble_rx(cmd); ble_rx("START\n"); step(300);
	temp_now = SP + 1; step(3000); show("cocinando");
	CHECK(task_system_get_state() == ST_SYS_COOKING, "cocinando en el objetivo");
	temp_now = SP + MARGIN + 1; step(2000); temp_now = SP + 1; step(1000); show("pico corto");
	CHECK(task_system_get_state() == ST_SYS_COOKING, "un pico de 2 s sobre el limite no dispara");
	m = tx_mark(); temp_now = SP + MARGIN + 1; step(SYS_OVER_SP_DELAY_MS + 200); show("sostenido");
	CHECK(task_system_get_state() == ST_SYS_FAULT, "sobre el limite durante el retardo -> FALLA");
	CHECK(!strncmp(lcd[1], "TEMP > OBJETIVO", 15), "LCD: TEMP > OBJETIVO");
	CHECK(strstr(m, "ALARM:OVER_SP") != NULL, "App: ALARM:OVER_SP");
	CHECK(BUZ_ON(), "buzzer continuo");
	CHECK(!OUT(RELAY_TOP_PORT, RELAY_TOP_PIN), "resistencias apagadas");
	press(D12_GPIO_Port, D12_Pin); step(300);
	CHECK(task_system_get_state() == ST_SYS_FAULT, "ESC no sale mientras sigue caliente");
	temp_now = SP + MARGIN - HYST + 1; step(1000); show("todavia alto");
	CHECK(task_system_get_state() == ST_SYS_FAULT && BUZ_ON(), "no libera antes de la histeresis");
	temp_now = SP + MARGIN - HYST - 1; step(1000); show("bajo");
	CHECK(!BUZ_ON() && !strncmp(lcd[0], "FALLA superada", 14), "debajo de la histeresis: se calla y pide reset");
	temp_now = SP + MARGIN + 2; step(500); show("vuelve a subir");
	CHECK(BUZ_ON() && !strncmp(lcd[1], "TEMP > OBJETIVO", 15), "si vuelve a subir antes del reset, re-alarma");
	temp_now = SP - 2; step(1000); press(D12_GPIO_Port, D12_Pin); step(500); show("ESC");
	CHECK(task_system_get_state() == ST_SYS_IDLE, "ESC con temperatura normal -> reposo");

	/* ---- Arranque con el horno todavía caliente */
	printf("\n== Arranque con el horno caliente (%d C) y objetivo de %d C\n", SP + 40, SP);
	temp_now = SP + 40; step(500);
	ble_rx(cmd); ble_rx("START\n"); step(10000); show("caliente, 10 s");
	CHECK(task_system_get_state() == ST_SYS_PREHEAT || task_system_get_state() == ST_SYS_COOKING,
		  "no hay falsa alarma por arrancar caliente");
	temp_now = SP + 1; step(3000); show("entra en rango");
	temp_now = SP + MARGIN + 10; step(SYS_OVER_SP_DELAY_MS + 500); show("se pasa");
	CHECK(task_system_get_state() == ST_SYS_FAULT, "una vez en rango, si se pasa -> FALLA");

	/* ---- La absoluta reemplaza a la relativa */
	printf("\n== Sobretemperatura absoluta (%d C)\n", TEMP_SAFETY_MAX_C);
	m = tx_mark(); temp_now = TEMP_SAFETY_MAX_C + 35; step(500); show("muy caliente");
	CHECK(!strncmp(lcd[1], "SOBRETEMPERATURA", 16), "la absoluta reemplaza el mensaje");
	CHECK(strstr(m, "ALARM:OVERTEMP") != NULL, "App: ALARM:OVERTEMP");
	temp_now = TEMP_SAFETY_MAX_C - TEMP_SAFETY_HYST_C + 5; step(1000);
	snprintf(msg, sizeof msg, "%d C todavia no libera (hyst %d)", TEMP_SAFETY_MAX_C - TEMP_SAFETY_HYST_C + 5, TEMP_SAFETY_HYST_C);
	CHECK(BUZ_ON(), msg);
	temp_now = 22; step(1000); press(D12_GPIO_Port, D12_Pin); step(500); show("reset");
	CHECK(task_system_get_state() == ST_SYS_IDLE, "reset despues de enfriar");
	temp_now = TEMP_SAFETY_MAX_C + 35; step(500);
	CHECK(task_system_get_state() == ST_SYS_FAULT, "absoluta en reposo -> FALLA");
	temp_now = 22; step(1000); press(D12_GPIO_Port, D12_Pin); step(500);

	/* ---- Caso de uso 3: STOP con ESC en dos pasos y desde la app */
	printf("\n== STOP\n");
	snprintf(cmd, sizeof cmd, "SET:%d,5\n", SP + 10);
	ble_rx(cmd); ble_rx("START\n"); step(300);
	press(D12_GPIO_Port, D12_Pin);
	CHECK(task_system_get_state() == ST_SYS_PREHEAT && !strncmp(lcd[0], "Cancelar coccion", 16), "1er ESC pide confirmacion");
	press(D12_GPIO_Port, D12_Pin); step(300);
	CHECK(task_system_get_state() == ST_SYS_IDLE, "2do ESC cancela");
	ble_rx("START\n"); step(300); m = tx_mark(); ble_rx("STOP\n"); step(300);
	CHECK(task_system_get_state() == ST_SYS_IDLE && strstr(m, "ALARM:CANCELLED"), "STOP desde la app");

	/* ---- Caso de uso 1: desde el panel, y STOP con B1 */
	printf("\n== Caso de uso 1: menu local y STOP con B1\n");
	press(D10_GPIO_Port, D10_Pin);
	CHECK(task_system_get_state() == ST_SYS_MENU, "ENTER abre el menu");
	press(D10_GPIO_Port, D10_Pin);
	CHECK(task_system_get_state() == ST_SYS_SET_TEMP && !strncmp(lcd[0], "Temp. objetivo", 14), "ENTER: temperatura objetivo");
	press(D11_GPIO_Port, D11_Pin);
	press(D10_GPIO_Port, D10_Pin);
	CHECK(task_system_get_state() == ST_SYS_SET_TIME, "NEXT cambia el valor y ENTER pasa al tiempo");
	press(D10_GPIO_Port, D10_Pin); step(300); show("ENTER inicia");
	CHECK(task_system_get_state() == ST_SYS_PREHEAT && !strncmp(lcd[1], "Precalentando", 13), "ENTER inicia el precalentamiento");
	press(B1_GPIO_Port, B1_Pin); step(300);
	CHECK(task_system_get_state() == ST_SYS_IDLE, "B1 cancela al instante");

	/* ---- Estado periódico por BLE */
	m = tx_mark(); step(3100);
	CHECK(count(m, "ST:") >= 3, "envia el estado cada 1 s");

	/* ---- Histéresis del control */
	printf("\n== Histeresis del control (objetivo %d C)\n", SP);
	temp_now = SP - 10; step(500);
	snprintf(cmd, sizeof cmd, "SET:%d,5\n", SP);
	ble_rx(cmd); ble_rx("START\n"); step(2500);
	CHECK(OUT(RELAY_TOP_PORT, RELAY_TOP_PIN), "debajo del objetivo: resistencia encendida");
	temp_now = SP + 3; step(2500);
	CHECK(!OUT(RELAY_TOP_PORT, RELAY_TOP_PIN), "en objetivo + 3: se apaga");
	temp_now = SP - 1; step(2500);
	CHECK(!OUT(RELAY_TOP_PORT, RELAY_TOP_PIN), "dentro de la banda: sigue apagada");
	temp_now = SP - 3; step(2500);
	CHECK(OUT(RELAY_TOP_PORT, RELAY_TOP_PIN), "en objetivo - 3: se enciende");

	/* ---- Pausa y reanudación */
	printf("\n== Pausa y ESC en dos pasos\n");
	temp_now = SP; step(2000);
	CHECK(task_system_get_state() == ST_SYS_COOKING, "cocinando");
	press(D11_GPIO_Port, D11_Pin); step(600);
	{
		char r1[17], r2[17];
		memcpy(r1, lcd[1], 17); step(3000); memcpy(r2, lcd[1], 17);
		CHECK(task_system_get_state() == ST_SYS_PAUSED && !strcmp(r1, r2), "NEXT pausa y el tiempo se detiene");
		CHECK(!OUT(RELAY_TOP_PORT, RELAY_TOP_PIN), "en pausa las resistencias se apagan");
	}
	press(D10_GPIO_Port, D10_Pin); step(300);
	CHECK(task_system_get_state() == ST_SYS_COOKING, "ENTER reanuda");

	/* ---- ESC: ENTER descarta y la ventana vence */
	press(D12_GPIO_Port, D12_Pin); step(600);
	CHECK(!strncmp(lcd[0], "Cancelar coccion", 16), "1er ESC pide confirmacion");
	press(D10_GPIO_Port, D10_Pin); step(600);
	CHECK(task_system_get_state() == ST_SYS_COOKING && strncmp(lcd[0], "Cancelar", 8), "ENTER descarta y sigue cocinando");
	press(D12_GPIO_Port, D12_Pin); step(5500);
	CHECK(task_system_get_state() == ST_SYS_COOKING && strncmp(lcd[0], "Cancelar", 8), "sin respuesta en 5 s, sigue cocinando");

	/* ---- Falla de sensor */
	printf("\n== Falla de sensor\n");
	m = tx_mark(); ntc_open = 1; step(1000); show("NTC abierta");
	CHECK(task_system_get_state() == ST_SYS_FAULT && !strncmp(lcd[1], "SENSOR DE TEMP.", 15), "NTC abierta -> FALLA de sensor");
	CHECK(strstr(m, "ALARM:SENSOR") != NULL, "App: ALARM:SENSOR");
	ntc_open = 0; temp_now = 22; step(1000); press(D12_GPIO_Port, D12_Pin); step(500);
	CHECK(task_system_get_state() == ST_SYS_IDLE, "NTC reconectada y ESC -> reposo");

	/* ---- Recetas y persistencia en Flash */
	printf("\n== Recetas y persistencia\n");
	snprintf(cmd, sizeof cmd, "SET:%d,5\n", SP + 20);
	ble_rx(cmd); ble_rx("START\n"); step(300); ble_rx("STOP\n"); step(300);
	snprintf(cmd, sizeof cmd, "REC:2,%d,10,3\n", SP + 10);
	m = tx_mark(); ble_rx(cmd); CHECK(strstr(m, "OK:REC") != NULL, "REC -> OK:REC");
	step(4000);
	init_all(); step(3000); show("reset");
	m = tx_mark(); ble_rx("STATUS\n");
	snprintf(msg, sizeof msg, "SP:%d", SP + 20);
	CHECK(strstr(m, msg) != NULL, "tras el reset recupera la ultima configuracion");
	ble_rx("RUN:2\n"); step(1000); show("RUN:2");
	snprintf(msg, sizeof msg, "/%3dC", SP + 10);
	CHECK(task_system_get_state() == ST_SYS_PREHEAT && strstr(lcd[0], msg) != NULL, "RUN:2 arranca la receta guardada");
	ble_rx("STOP\n"); step(300);

	/* ---- Robustez BLE */
	printf("\n== Robustez BLE\n");
	m = tx_mark(); ble_rx("ST:IDLE,T:22\r\n"); ble_rx("ERR:CMD\r\n"); ble_rx("\x01\x02\n");
	CHECK(strstr(m, "ERR") == NULL, "eco y ruido se ignoran");

	printf("\n%d ok, %d fallas\n", oks, fails);
	return fails;
}
