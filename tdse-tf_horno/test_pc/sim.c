#include <stdio.h>
#include <string.h>
#include <math.h>
#include "main.h"
#include "task_system_attribute.h"
#include "task_system_interface.h"
#include "task_actuator_attribute.h"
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

GPIO_TypeDef GPIOA_={0}, GPIOB_={1}, GPIOC_={2};
static uint16_t in_lvl[3]={0xFFFF,0xFFFF,0xFFFF}; /* pull-ups: idle high */
static uint16_t out_lvl[3];
uint32_t mock_ccr; static uint32_t tick;
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef*g, uint16_t p){return (in_lvl[g->id]&p)?GPIO_PIN_SET:GPIO_PIN_RESET;}
void HAL_GPIO_WritePin(GPIO_TypeDef*g, uint16_t p, GPIO_PinState s){ if(s) out_lvl[g->id]|=p; else out_lvl[g->id]&=~p;}
uint32_t HAL_GetTick(void){return tick;}
static uint32_t ch, adc_pot=2048, adc_ntc=0;
HAL_StatusTypeDef HAL_ADC_ConfigChannel(ADC_HandleTypeDef*h, ADC_ChannelConfTypeDef*c){ch=c->Channel;return HAL_OK;}
HAL_StatusTypeDef HAL_ADC_Start(ADC_HandleTypeDef*h){return HAL_OK;}
int mock_adc_eoc(void){return 1;}
uint32_t HAL_ADC_GetValue(ADC_HandleTypeDef*h){return ch==0?adc_pot:adc_ntc;}
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef*h, uint32_t c){return HAL_OK;}
static char txlog[4096]; 
uint8_t *mock_rxp;
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef*h, uint8_t*b, uint16_t n){mock_rxp=b;return HAL_OK;}
HAL_StatusTypeDef HAL_UART_Transmit_IT(UART_HandleTypeDef*h, uint8_t*b, uint16_t n){ if(strlen(txlog)+n>=sizeof(txlog)-1) memmove(txlog,txlog+2048,strlen(txlog+2048)+1); strncat(txlog,(char*)b,n); task_ble_tx_done_isr(); return HAL_OK;}
static uint8_t eeprom[64]; static int ee_present=1; static int ee_pending=0; static int ee_ok;
HAL_StatusTypeDef HAL_I2C_Mem_Read_IT(I2C_HandleTypeDef*h,uint16_t a,uint16_t m,uint16_t s,uint8_t*b,uint16_t n){memcpy(b,eeprom,n);ee_pending=3;ee_ok=ee_present;return HAL_OK;}
HAL_StatusTypeDef HAL_I2C_Mem_Write_IT(I2C_HandleTypeDef*h,uint16_t a,uint16_t m,uint16_t s,uint8_t*b,uint16_t n){if(ee_present)memcpy(eeprom,b,n);ee_pending=3;ee_ok=ee_present;return HAL_OK;}
int HAL_I2C_GetState(I2C_HandleTypeDef*h){return HAL_I2C_STATE_READY;}
HAL_StatusTypeDef HAL_I2C_DeInit(I2C_HandleTypeDef*h){return HAL_OK;}
HAL_StatusTypeDef HAL_I2C_Init(I2C_HandleTypeDef*h){return HAL_OK;}
ADC_HandleTypeDef hadc1; TIM_HandleTypeDef htim3; UART_HandleTypeDef huart3; I2C_HandleTypeDef hi2c1;
/* LCD mock */
static char lcd[2][17];
void put_event_task_display(uint32_t c, uint32_t r, const char *m){ while(r<2&&c<16&&*m) lcd[r][c++]=*m++; }
/* helpers */
static double temp_now=25;
static uint16_t raw_for(double t){double T=t+273.15; double R=100000.0*exp(3950.0*(1/T-1/298.15)); return (uint16_t)(4095.0*R/(R+4700.0));}
static void step(uint32_t n){ for(uint32_t i=0;i<n;i++){ tick++; adc_ntc=raw_for(temp_now);
  if(ee_pending&&--ee_pending==0) task_eeprom_i2c_done_isr(ee_ok);
  task_sensor_update(0);task_adc_update(0);task_ble_update(0);task_system_update(0);task_control_update(0);task_eeprom_update(0);task_actuator_update(0);task_pwm_update(0);} }
static void press(GPIO_TypeDef*g,uint16_t p){ in_lvl[g->id]&=~p; step(100); in_lvl[g->id]|=p; step(100);}
static void ble_rx(const char*s){ extern void task_ble_rx_cplt_isr(void); /* inject via rx_byte: hack using HAL Receive buffer */ 
  for(;*s;s++){ extern uint8_t *mock_rxp; *mock_rxp=(uint8_t)*s; task_ble_rx_cplt_isr(); } step(5);}
#define OUT(port,pin) ((out_lvl[(port)->id]&(pin))?1:0)
static int fails=0;
#define CHECK(c,msg) do{ if(c) printf("  ok   %s\n",msg); else {printf("  FAIL %s\n",msg); fails++;} }while(0)
static void show(const char*t){ printf("[t=%6.1fs] %-12s st=%-9s LCD|%.16s|%.16s| TOP=%d BOT=%d FAN=%d HEAT=%d SP=%d IDLE=%d BUZ=%d pwm=%u\n",tick/1000.0,t,task_system_get_state_name(),lcd[0],lcd[1],
 OUT(RELAY_TOP_GPIO_Port,RELAY_TOP_Pin),OUT(RELAY_BOTTOM_GPIO_Port,RELAY_BOTTOM_Pin),OUT(RELAY_FAN_GPIO_Port,RELAY_FAN_Pin),OUT(LED_HEAT_GPIO_Port,LED_HEAT_Pin),OUT(LED_SETPOINT_GPIO_Port,LED_SETPOINT_Pin),OUT(LED_IDLE_GPIO_Port,LED_IDLE_Pin),OUT(BUZZER_GPIO_Port,BUZZER_Pin),mock_ccr);}
int main(void){
  memset(lcd,' ',sizeof lcd); lcd[0][16]=lcd[1][16]=0;
  /* DIP1+DIP2+DIP4 ON (low) */
  in_lvl[2]&=~(DIP_1_Pin|DIP_2_Pin|DIP_4_Pin);
  task_sensor_init(0);task_adc_init(0);task_ble_init(0);task_system_init(0);task_control_init(0);task_eeprom_init(0);task_actuator_init(0);task_pwm_init(0);
  step(3000); show("boot");
  CHECK(!strncmp(lcd[0],"HORNO",5),"pantalla IDLE");
  CHECK(strstr(lcd[1]," 25C SI-")!=NULL,"temperatura y modo en IDLE");
  press(D10_GPIO_Port,D10_Pin); show("ENT"); CHECK(!strncmp(lcd[1],"> Coccion manual",16),"menu");
  press(D10_GPIO_Port,D10_Pin); show("ENT"); CHECK(strstr(lcd[1],"180 C")!=NULL,"set temp 180 (default eeprom)");
  press(D11_GPIO_Port,D11_Pin); press(D11_GPIO_Port,D11_Pin); show("NEXx2"); CHECK(strstr(lcd[1],"200 C")!=NULL,"temp 200");
  press(D10_GPIO_Port,D10_Pin); show("ENT"); CHECK(strstr(lcd[1]," 30 min")!=NULL,"set time 30");
  press(D11_GPIO_Port,D11_Pin); press(D11_GPIO_Port,D11_Pin); press(D11_GPIO_Port,D11_Pin); press(D11_GPIO_Port,D11_Pin); press(D11_GPIO_Port,D11_Pin); show("NEXx5"); CHECK(strstr(lcd[1]," 55 min")!=NULL,"time 55");
  /* volver a 5 min: 180->wrap */
  for(int i=0;i<26;i++) press(D11_GPIO_Port,D11_Pin); show("NEXx26"); CHECK(strstr(lcd[1],"  5 min")!=NULL,"wrap a 5 min");
  press(D10_GPIO_Port,D10_Pin); step(1000); show("START");
  CHECK(task_system_get_state()==ST_SYS_PREHEAT,"precalentando");
  CHECK(OUT(RELAY_TOP_GPIO_Port,RELAY_TOP_Pin)&&OUT(RELAY_BOTTOM_GPIO_Port,RELAY_BOTTOM_Pin),"resistencias ON");
  CHECK(mock_ccr>0,"luz encendida (PWM)");
  for(int i=0;i<180;i++){ temp_now+=1; step(100);} show("heat to 205");
  CHECK(task_system_get_state()==ST_SYS_COOKING,"pasa a COOKING al llegar al setpoint");
  CHECK(OUT(LED_SETPOINT_GPIO_Port,LED_SETPOINT_Pin),"LED setpoint");
  step(5000); show("cook");
  CHECK(!OUT(RELAY_TOP_GPIO_Port,RELAY_TOP_Pin),"histeresis: apaga sobre SP+3");
  temp_now=195; step(3000); show("cool 195"); CHECK(OUT(RELAY_TOP_GPIO_Port,RELAY_TOP_Pin),"histeresis: prende bajo SP-3");
  press(D11_GPIO_Port,D11_Pin); show("pause"); CHECK(task_system_get_state()==ST_SYS_PAUSED&&!OUT(RELAY_TOP_GPIO_Port,RELAY_TOP_Pin),"pausa apaga resistencias");
  uint32_t tl=task_system_get_time_left(); step(5000); CHECK(task_system_get_time_left()==tl,"pausa congela el tiempo");
  press(D10_GPIO_Port,D10_Pin); step(3000); show("resume"); CHECK(task_system_get_state()==ST_SYS_COOKING,"reanuda");
  temp_now=200; step(5*60*1000); show("end"); CHECK(task_system_get_state()==ST_SYS_DONE,"fin de coccion");
  CHECK(!OUT(RELAY_TOP_GPIO_Port,RELAY_TOP_Pin)&&!OUT(RELAY_BOTTOM_GPIO_Port,RELAY_BOTTOM_Pin),"resistencias OFF al terminar");
  int b=0; for(int i=0;i<20;i++){step(50); b+=OUT(BUZZER_GPIO_Port,BUZZER_Pin);} CHECK(b>3&&b<17,"buzzer intermitente");
  press(D10_GPIO_Port,D10_Pin); step(600); show("ENT"); CHECK(task_system_get_state()==ST_SYS_IDLE&&!OUT(BUZZER_GPIO_Port,BUZZER_Pin),"vuelve a IDLE y calla buzzer");
  /* sobretemperatura */
  temp_now=290; step(500); show("overtemp"); CHECK(task_system_get_state()==ST_SYS_FAULT&&OUT(BUZZER_GPIO_Port,BUZZER_Pin),"FALLA por sobretemperatura");
  press(D12_GPIO_Port,D12_Pin); CHECK(task_system_get_state()==ST_SYS_FAULT,"no sale con T alta");
  temp_now=200; step(500); show("temp ok"); press(D12_GPIO_Port,D12_Pin); step(600); show("ESC"); CHECK(task_system_get_state()==ST_SYS_IDLE,"reset de falla");
  /* BLE */
  CHECK(strstr(txlog,"ALARM:OVERTEMP")!=NULL,"BLE notifica sobretemperatura"); temp_now=25; step(500); txlog[0]=0;
  ble_rx("SET:150,10\n"); ble_rx("START\n"); step(500); show("BLE START"); CHECK(task_system_get_state()==ST_SYS_PREHEAT&&task_system_get_temp_set()==150,"BLE SET+START");
  ble_rx("STOP\n"); step(500); show("BLE STOP"); CHECK(task_system_get_state()==ST_SYS_IDLE,"BLE STOP");
  CHECK(!strncmp(lcd[0],"COCCION",7),"mensaje COCCION CANCELADA");
  ble_rx("REC:2,230,12,5\n"); step(100); ble_rx("RUN:2\n"); step(500); CHECK(task_system_get_state()==ST_SYS_PREHEAT&&task_system_get_temp_set()==230,"BLE REC+RUN receta");
  press(GPIOC,B1_Pin); step(500); CHECK(task_system_get_state()==ST_SYS_IDLE,"STOP local (B1)");
  step(2000); printf("--- TX BLE ---\n%s--------------\n", txlog);
  CHECK(strstr(txlog,"ALARM:CANCELLED")&&strstr(txlog,"ST:"),"notificaciones BLE");
  /* sin resistencias */
  in_lvl[2]|=(DIP_1_Pin|DIP_2_Pin); step(200); press(D10_GPIO_Port,D10_Pin);press(D10_GPIO_Port,D10_Pin);press(D10_GPIO_Port,D10_Pin);press(D10_GPIO_Port,D10_Pin); show("no heat"); CHECK(task_system_get_state()==ST_SYS_IDLE&&!strncmp(lcd[0],"Sin resist",10),"no arranca sin resistencias");
  /* EEPROM persistio */
  CHECK(eeprom[0]==0xA5&&eeprom[1]==0x48,"imagen escrita en EEPROM");
  /* Reinicio: recupera la ultima configuracion desde EEPROM */
  task_system_init(0); task_eeprom_init(0); step(3000);
  CHECK(task_system_get_temp_set()==230,"recupera ultima config al reiniciar");
  /* Reinicio sin EEPROM: valores por defecto */
  ee_present=0; task_system_init(0); task_eeprom_init(0); step(3000);
  CHECK(task_system_get_temp_set()==180&&task_system_get_state()==ST_SYS_IDLE,"sin EEPROM usa valores por defecto");
  printf("\n%d fallas\n",fails); return fails;
}
