/*
 * board.h
 *
 * Trabajo Final - Controlador de Horno Gastronómico Eléctrico Inteligente
 * Placa: NUCLEO-F103RB
 *
 * Mapeo de los periféricos del horno a los pines definidos en main.h
 * (labels de CubeMX). Si cambian un pin en el .ioc, sólo hay que revisar
 * este archivo.
 */

#ifndef BOARD_H_
#define BOARD_H_

#ifdef __cplusplus
extern "C" {
#endif

/********************** inclusions *******************************************/
#include "main.h"

/********************** macros ***********************************************/
#define ZERO				(0)

#define NUCLEO_F103RC		(0)
#define NUCLEO_F303K8		(1)
#define NUCLEO_F401RE		(2)
#define NUCLEO_F446RE		(3)
#define NUCLEO_F413ZH		(4)
#define NUCLEO_F429ZI		(5)
#define NUCLEO_F439ZI		(6)
#define NUCLEO_F767ZI		(7)
#define STM32F407G_DISC1	(8)
#define STM32F429I_DISC1	(9)

#define BOARD (NUCLEO_F103RC)

#if (BOARD == NUCLEO_F103RC)

/* ---------- Botones (activo bajo, pull-up interno) ---------- */
/* B1 (botón azul de la Nucleo): parada local de emergencia */
#define BTN_STOP_PIN		B1_Pin
#define BTN_STOP_PORT		B1_GPIO_Port
#define BTN_STOP_PRESSED	GPIO_PIN_RESET

#define BTN_ENT_PIN			D10_Pin
#define BTN_ENT_PORT		D10_GPIO_Port
#define BTN_ENT_PRESSED		GPIO_PIN_RESET

#define BTN_NEX_PIN			D11_Pin
#define BTN_NEX_PORT		D11_GPIO_Port
#define BTN_NEX_PRESSED		GPIO_PIN_RESET

#define BTN_ESC_PIN			D12_Pin
#define BTN_ESC_PORT		D12_GPIO_Port
#define BTN_ESC_PRESSED		GPIO_PIN_RESET

/* ---------- Dip Switches (ON = contacto a GND) ---------- */
#define DIP_TOP_PIN			DIP_1_Pin		/* Resistencia superior */
#define DIP_TOP_PORT		DIP_1_GPIO_Port
#define DIP_BOTTOM_PIN		DIP_2_Pin		/* Resistencia inferior */
#define DIP_BOTTOM_PORT		DIP_2_GPIO_Port
#define DIP_FAN_PIN			DIP_3_Pin		/* Convección (ventilador) */
#define DIP_FAN_PORT		DIP_3_GPIO_Port
#define DIP_BLE_PIN			DIP_4_Pin		/* Habilita control remoto BLE */
#define DIP_BLE_PORT		DIP_4_GPIO_Port
#define DIP_ON				GPIO_PIN_RESET

/* ---------- LEDs indicadores ---------- */
#define LED_A_PIN			LD2_Pin			/* Heartbeat (LED verde de la Nucleo) */
#define LED_A_PORT			LD2_GPIO_Port
#define LED_IDLE_PIN		LED_IDLE_Pin
#define LED_IDLE_PORT		LED_IDLE_GPIO_Port
#define LED_HEAT_PIN		LED_HEAT_Pin
#define LED_HEAT_PORT		LED_HEAT_GPIO_Port
#define LED_SETPOINT_PIN	LED_SETPOINT_Pin
#define LED_SETPOINT_PORT	LED_SETPOINT_GPIO_Port
#define LED_ON				GPIO_PIN_SET
#define LED_OFF				GPIO_PIN_RESET

/* ---------- Relés / MOSFETs de potencia ---------- */
#define RELAY_TOP_PIN		RELAY_TOP_Pin
#define RELAY_TOP_PORT		RELAY_TOP_GPIO_Port
#define RELAY_BOTTOM_PIN	RELAY_BOTTOM_Pin
#define RELAY_BOTTOM_PORT	RELAY_BOTTOM_GPIO_Port
#define RELAY_FAN_PIN		RELAY_FAN_Pin
#define RELAY_FAN_PORT		RELAY_FAN_GPIO_Port
/* Ajustar si el módulo de relés es activo bajo */
#define RELAY_ON			GPIO_PIN_SET
#define RELAY_OFF			GPIO_PIN_RESET

/* ---------- Buzzer: TMB12A03 (activo, 3 V) conectado directo a PB13 ----------
 * Sin resistencia ni transistor: PB13 en alto = suena, en bajo = apagado.
 * PB13 arranca en bajo (main.c), así que no suena al encender. */
#define BUZZER_PIN			BUZZER_Pin
#define BUZZER_PORT			BUZZER_GPIO_Port
#define BUZZER_ON			GPIO_PIN_SET	/* PB13 en alto = suena */
#define BUZZER_OFF			GPIO_PIN_RESET

/* ---------- Periféricos ---------- */
/* En el PCB la NTC quedó en A0: se intercambiaron los canales.
 * El potenciómetro (luz interna) no se incluyó en el PCB. */
#define ADC_CHANNEL_POT		ADC_CHANNEL_1	/* PA1 (A1), sin uso en el PCB */
#define ADC_CHANNEL_NTC		ADC_CHANNEL_0	/* PA0 (A0), divisor de la NTC en el PCB */
#define PWM_LIGHT_CHANNEL	TIM_CHANNEL_3	/* TIM3_CH3 - PB0 (A3) */

#endif /* (BOARD == NUCLEO_F103RC) */

/********************** typedef **********************************************/

/********************** external data declaration ****************************/

/********************** external functions declaration ***********************/

#ifdef __cplusplus
}
#endif

#endif /* BOARD_H_ */

/********************** end of file ******************************************/
