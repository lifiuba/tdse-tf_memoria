/* HAL simulado para correr la lógica de app/ en la PC (test_pc) */
#ifndef __MAIN_H
#define __MAIN_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
typedef enum {GPIO_PIN_RESET=0, GPIO_PIN_SET} GPIO_PinState;
typedef struct { int id; } GPIO_TypeDef;
extern GPIO_TypeDef GPIOA_, GPIOB_, GPIOC_;
#define GPIOA (&GPIOA_)
#define GPIOB (&GPIOB_)
#define GPIOC (&GPIOC_)
typedef enum {HAL_OK=0,HAL_ERROR,HAL_BUSY,HAL_TIMEOUT} HAL_StatusTypeDef;
#define GPIO_PIN_0 (1u<<0)
#define GPIO_PIN_1 (1u<<1)
#define GPIO_PIN_2 (1u<<2)
#define GPIO_PIN_3 (1u<<3)
#define GPIO_PIN_4 (1u<<4)
#define GPIO_PIN_5 (1u<<5)
#define GPIO_PIN_6 (1u<<6)
#define GPIO_PIN_7 (1u<<7)
#define GPIO_PIN_8 (1u<<8)
#define GPIO_PIN_9 (1u<<9)
#define GPIO_PIN_10 (1u<<10)
#define GPIO_PIN_11 (1u<<11)
#define GPIO_PIN_12 (1u<<12)
#define GPIO_PIN_13 (1u<<13)
#define GPIO_PIN_14 (1u<<14)
#define GPIO_PIN_15 (1u<<15)
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef*, uint16_t);
void HAL_GPIO_WritePin(GPIO_TypeDef*, uint16_t, GPIO_PinState);
void HAL_GPIO_TogglePin(GPIO_TypeDef*, uint16_t);
uint32_t HAL_GetTick(void);
typedef struct {int x;} ADC_HandleTypeDef;
typedef struct {uint32_t Channel, Rank, SamplingTime;} ADC_ChannelConfTypeDef;
#define ADC_CHANNEL_0 0
#define ADC_CHANNEL_1 1
#define ADC_REGULAR_RANK_1 1
#define ADC_SAMPLETIME_71CYCLES_5 6
#define ADC_SAMPLETIME_239CYCLES_5 7
#define ADC_SAMPLETIME_55CYCLES_5 5
#define ADC_FLAG_EOC 2
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef*, ADC_ChannelConfTypeDef*);
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef*);
HAL_StatusTypeDef HAL_ADC_Stop(ADC_HandleTypeDef*);
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef*);
int mock_adc_eoc(void);
#define __HAL_ADC_GET_FLAG(h,f) mock_adc_eoc()
typedef struct {int x;} TIM_HandleTypeDef;
#define TIM_CHANNEL_3 8
extern uint32_t mock_ccr;
#define __HAL_TIM_SET_COMPARE(h,c,v) (mock_ccr=(v))
#define __HAL_TIM_GET_AUTORELOAD(h) 999u
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef*, uint32_t);
typedef struct {int x; uint32_t gState;} UART_HandleTypeDef;
#define HAL_UART_STATE_READY 0x20u
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef*, uint8_t*, uint16_t);
HAL_StatusTypeDef HAL_UART_Transmit_IT(UART_HandleTypeDef*, uint8_t*, uint16_t);
typedef struct {uint32_t TypeErase, Banks, PageAddress, NbPages;} FLASH_EraseInitTypeDef;
#define FLASH_TYPEERASE_PAGES 0
#define FLASH_TYPEPROGRAM_HALFWORD 1
#define FLASH_BANK_1 1
extern uint8_t mock_flash[1024];
#define FLASH_STORE_ADDR ((uintptr_t)mock_flash)
HAL_StatusTypeDef HAL_FLASH_Unlock(void);
HAL_StatusTypeDef HAL_FLASH_Lock(void);
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef*, uint32_t*);
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t, uintptr_t, uint64_t);
#define B1_Pin GPIO_PIN_13
#define B1_GPIO_Port GPIOC
#define DIP_1_Pin GPIO_PIN_0
#define DIP_1_GPIO_Port GPIOC
#define DIP_2_Pin GPIO_PIN_1
#define DIP_2_GPIO_Port GPIOC
#define DIP_3_Pin GPIO_PIN_2
#define DIP_3_GPIO_Port GPIOC
#define DIP_4_Pin GPIO_PIN_3
#define DIP_4_GPIO_Port GPIOC
#define POT_Pin GPIO_PIN_0
#define POT_GPIO_Port GPIOA
#define NTC_Pin GPIO_PIN_1
#define NTC_GPIO_Port GPIOA
#define USART_TX_Pin GPIO_PIN_2
#define USART_TX_GPIO_Port GPIOA
#define USART_RX_Pin GPIO_PIN_3
#define USART_RX_GPIO_Port GPIOA
#define LD2_Pin GPIO_PIN_5
#define LD2_GPIO_Port GPIOA
#define D12_Pin GPIO_PIN_6
#define D12_GPIO_Port GPIOA
#define D11_Pin GPIO_PIN_7
#define D11_GPIO_Port GPIOA
#define RELAY_TOP_Pin GPIO_PIN_4
#define RELAY_TOP_GPIO_Port GPIOC
#define RELAY_BOTTOM_Pin GPIO_PIN_5
#define RELAY_BOTTOM_GPIO_Port GPIOC
#define LIGHT_PWM_Pin GPIO_PIN_0
#define LIGHT_PWM_GPIO_Port GPIOB
#define D6_Pin GPIO_PIN_10
#define D6_GPIO_Port GPIOB
#define LED_SETPOINT_Pin GPIO_PIN_12
#define LED_SETPOINT_GPIO_Port GPIOB
#define BUZZER_Pin GPIO_PIN_13
#define BUZZER_GPIO_Port GPIOB
#define RELAY_FAN_Pin GPIO_PIN_6
#define RELAY_FAN_GPIO_Port GPIOC
#define D9_Pin GPIO_PIN_7
#define D9_GPIO_Port GPIOC
#define LED_IDLE_Pin GPIO_PIN_8
#define LED_IDLE_GPIO_Port GPIOC
#define LED_HEAT_Pin GPIO_PIN_9
#define LED_HEAT_GPIO_Port GPIOC
#define D7_Pin GPIO_PIN_8
#define D7_GPIO_Port GPIOA
#define D8_Pin GPIO_PIN_9
#define D8_GPIO_Port GPIOA
#define TMS_Pin GPIO_PIN_13
#define TMS_GPIO_Port GPIOA
#define TCK_Pin GPIO_PIN_14
#define TCK_GPIO_Port GPIOA
#define BLE_TX_Pin GPIO_PIN_10
#define BLE_TX_GPIO_Port GPIOC
#define BLE_RX_Pin GPIO_PIN_11
#define BLE_RX_GPIO_Port GPIOC
#define SWO_Pin GPIO_PIN_3
#define SWO_GPIO_Port GPIOB
#define D5_Pin GPIO_PIN_4
#define D5_GPIO_Port GPIOB
#define D4_Pin GPIO_PIN_5
#define D4_GPIO_Port GPIOB
#define D10_Pin GPIO_PIN_6
#define D10_GPIO_Port GPIOB
#endif
