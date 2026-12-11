# tdse-tf_horno: firmware del Controlador de Horno Inteligente

Proyecto STM32CubeIDE para la NUCLEO-F103RB. Es la base de código del Trabajo Final (ver [PROPUESTA.md](../PROPUESTA.md)).

Parte de `tdse-tp3_03-system_setup_menu` (TP3) e incorpora el ADC y el PWM de `tdse-tp4-led_ldr` (TP4).

Mantiene la arquitectura del curso:
- *Bare Metal*.
- *Event-Triggered System* con *Super-Loop* y tick de 1 ms.
- Medición de WCET con DWT.
- Una máquina de estados por tarea, con archivos `_attribute` (datos) e `_interface` (eventos/API).

## Tareas

Las tareas se ejecutan en este orden cada 1 ms (`app.c`), siguiendo el patrón escuchar → procesar → actuar.

| Tarea | Origen | Función | Requisitos |
|---|---|---|---|
| `task_sensor` | TP3 | Botones ENTER/NEXT/ESC/STOP y 4 Dip Switches con antirrebote | 3.1–3.3 |
| `task_adc` | TP4 | Potenciómetro + NTC sin bloqueo, promedio móvil, sobretemperatura y falla de sensor | 1.1, 1.2 |
| `task_ble` | nueva | HM-10 por USART3 con interrupciones, protocolo de comandos, estado periódico | 7.1–7.5 |
| `task_system` | TP3 | FSM principal: menú SET_UP, precalentamiento, cocción, pausa, fin y falla | 2.x, 6.x, 9.3 |
| `task_control` | nueva | Control ON/OFF con histéresis de las resistencias, LEDs HEATING y SETPOINT | 4.2, 4.3, 5.1 |
| `task_eeprom` | nueva | Recetas y última configuración en EEPROM I2C (AT24C32), transferencias por IT | 8.1, 8.2 |
| `task_actuator` | TP3 | LEDs, relés y buzzer con modos ON/OFF/BLINK/PULSE | 4.x, 6.x |
| `task_pwm` | TP4 | Dimmer de la luz interna (TIM3_CH3, 1 kHz) según el potenciómetro | 5.2 |
| `task_display` | TP3 | LCD 16x2 en modo 4 bits, un carácter por tick | 2.1 |

El bajo consumo está activado con `APP_LOW_POWER` en `app.h`: el núcleo hace `WFI` al terminar cada vuelta del super-loop.

## Estados del sistema

| Modo | Estados |
|---|---|
| NORMAL | `IDLE` → `PREHEAT` → `COOKING` ⇄ `PAUSED` → `DONE` |
| SET_UP | `MENU` → `SET_TEMP` → `SET_TIME` (manual) o `MENU` → `SEL_RECIPE` (recetas) |
| FALLA | `FAULT`: sobretemperatura (≥ 280 °C) o sensor abierto/en corto. Apaga todo, activa el buzzer continuo y hace titilar los LEDs. Se sale con ESC cuando la temperatura es segura. |

Controles locales:
- **ENTER:** avanza o confirma. En `PAUSED`, reanuda.
- **NEXT:** cambia el valor. Durante la cocción, pausa.
- **ESC:** vuelve atrás o cancela.
- **B1 (botón azul):** parada de emergencia.

Los Dip Switches eligen la fuente de calor en cualquier momento, incluso con el horno encendido:
- DIP1: resistencia superior.
- DIP2: resistencia inferior.
- DIP3: convección.
- DIP4: habilita el control remoto BLE.

## Pines (NUCLEO-F103RB)

| Función | Periférico | Pin |
|---|---|---|
| LCD RS, EN, D4–D7 | GPIO | D8, D9, D4–D7 (igual que TP3) |
| ENTER / NEXT / ESC | GPIO in pull-up | D10 / D11 / D12 (igual que TP3) |
| STOP | GPIO in | B1, PC13 |
| Potenciómetro | ADC1_IN0 | PA0 (A0) |
| NTC 100k B3950 con R fija de 4,7 kΩ a 3V3 | ADC1_IN1 | PA1 (A1) |
| Luz interna (dimmer) | TIM3_CH3 PWM | PB0 (A3) |
| HM-10 TX / RX | USART3 *partial remap*, 9600 bps | PC10 / PC11 |
| EEPROM SCL / SDA | I2C1 *remap*, 100 kHz | PB8 / PB9 (D15 / D14) |
| DIP1–DIP4 | GPIO in pull-up | PC0–PC3 |
| Relé superior / inferior / ventilador | GPIO out | PC4 / PC5 / PC6 |
| LED IDLE / HEATING / SETPOINT | GPIO out | PC8 / PC9 / PB12 |
| Buzzer (activo) | GPIO out | PB13 |
| Logger | Semihosting (USART2 queda libre para el VCP) | — |

El PWM pasó de PA6 (TP4) a PB0 porque PA6 es el botón ESC del TP3. USART3 e I2C1 usan *remap* porque sus pines por defecto los ocupan el LCD (PB10) y el botón ENTER (PB6).

## Protocolo BLE

Los comandos son de texto y terminan en `\n`:

```
START | PAUSE | STOP | STATUS
SET:<temp °C>,<min>            ej. SET:200,30
REC:<n 1-4>,<temp>,<min>[,<modo>]   modo: bit0 sup, bit1 inf, bit2 conv
RUN:<n 1-4>
```

El horno responde `OK:<cmd>` o `ERR:<motivo>`. Con DIP4 activado, además:
- Envía `ST:<estado>,T:<temp>,SP:<setpoint>,R:<mm:ss>` cada 1 s.
- Avisa eventos con `ALARM:OVERTEMP`, `ALARM:SENSOR` y `ALARM:CANCELLED`.
- Informa el progreso con `INFO:START`, `INFO:PREHEAT_DONE` e `INFO:DONE`.

## Abrir y compilar

1. En STM32CubeIDE: *File → Import → Existing Projects into Workspace* y elegir esta carpeta.
2. Abrir `tdse-tf_horno.ioc` y verificar la configuración de pines con la tabla de arriba. El `.ioc` y `Core/` se editaron a mano para sumar ADC1, TIM3, USART3, I2C1 y los GPIO nuevos. Al apretar *Generate Code*, CubeMX regenera `main.c`, `stm32f1xx_hal_msp.c` y `stm32f1xx_it.c`. Todo lo propio está en `app/` o en bloques `USER CODE`.
3. *Build* y *Debug*. El logger usa semihosting, así que el firmware tiene que correr con el debugger conectado. Para usarlo sin debugger, poner `LOGGER_CONFIG_ENABLE` en 0 en `logger.h`.

Para probar sin la NTC conectada, poner `ADC_SIMULATE_TEMP_WITH_POT` en 1 en `task_adc_attribute.h`. Así el potenciómetro simula la temperatura entre 0 y 300 °C. Si no, el sensor abierto lleva el sistema a FALLA, que es el comportamiento seguro.

## Simulación en PC

`test_pc/` compila las tareas de `app/src` contra un HAL simulado y recorre los casos de uso. Hoy pasan 37 verificaciones:
- Menú.
- Precalentamiento.
- Histéresis.
- Pausa.
- Fin de cocción.
- Sobretemperatura y reset.
- Comandos BLE.
- Recetas.
- Persistencia en EEPROM.

Para correrla: `sh test_pc/run.sh`. Requiere `gcc`.

## Pendiente / a verificar en hardware

- Polaridad de los módulos de relés: `RELAY_ON` en `board.h`.
- Dirección de la EEPROM: `EEPROM_I2C_ADDR`. Es 0x50 por defecto; en los módulos con DS3231 es 0x57.
- Valores reales del divisor de la NTC.
- Medición de WCET (`task_dta_list`), factor de uso de CPU y consumo con y sin `APP_LOW_POWER`, para la memoria final.
