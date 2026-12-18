<p align="center">
  <img src="https://www.fi.uba.ar/images/logo-fiuba.png" alt="Logo FIUBA" width="40%">
</p>

# Sistema Controlador de Horno Gastronómico Eléctrico Inteligente

## Memoria técnica del Trabajo Final

FIUBA - Electrónica - TA134 Taller de Sistemas Embebidos - Trabajo Final - 2026-2doC - Curso 1 - Grupo 02

**Aclaración:** el PCB ya fue fabricado, soldado y probado (ver secciones 3.2.6, 4.1 y 4.3), y sobre él se midieron la ocupación de memoria, los tiempos de ejecución y el factor de uso (secciones 4.4 a 4.6). Lo que todavía figura como pendiente (consumo, captura del *Build Analyzer*, esquema eléctrico, fotos y video) se completará en la versión final.

### Autores

| Padrón | Apellidos, Nombres |
| :----- | :----------------- |
| 107453 | Del Cioppo, Matías |
| 109609 | Ferrua, Luciano Andrés |
| 112572 | Franco, Lautaro Ignacio |

### Registro de versiones

| Versión | Fecha | Cambios |
| :-----: | :---: | :------ |
| 1.0 | 11/12/2026 | Esqueleto inicial de la memoria, con la historia del desarrollo hasta la prueba integral en protoboard. |
| 1.1 | 18/12/2026 | Segunda versión del PCB, fabricación, soldado y pruebas sobre el PCB. |
| 1.2 | 18/12/2026 | Correcciones de la revisión docente del *pull request* de la entrega 04. Ocupación de memoria, WCET y factor de uso medidos sobre el PCB. |
| 1.3 | - | Consumo, captura del *Build Analyzer*, esquema eléctrico, fotos del PCB soldado y video. |
| 1.4 | - | Versión final entregada. |

---

## Índice general

- [Capítulo 1: Introducción general](#capítulo-1-introducción-general)
  - [1.1 Análisis de necesidad y objetivo](#11-análisis-de-necesidad-y-objetivo)
  - [1.2 Diagrama en bloques general](#12-diagrama-en-bloques-general)
  - [1.3 Productos comerciales disponibles](#13-productos-comerciales-disponibles)
  - [1.4 Justificación del enfoque técnico](#14-justificación-del-enfoque-técnico)
  - [1.5 Alcance y limitaciones](#15-alcance-y-limitaciones)
- [Capítulo 2: Introducción específica](#capítulo-2-introducción-específica)
  - [2.1 Requisitos](#21-requisitos)
  - [2.2 Casos de uso](#22-casos-de-uso)
  - [2.3 Descripción de módulos principales](#23-descripción-de-módulos-principales)
    - [2.3.1 Placa NUCLEO-F103RB](#231-placa-nucleo-f103rb)
    - [2.3.2 Display LCD 16×2](#232-display-lcd-162)
    - [2.3.3 Termistor NTC 100 kΩ](#233-termistor-ntc-100-kω)
    - [2.3.4 Módulo Bluetooth HM-10](#234-módulo-bluetooth-hm-10)
    - [2.3.5 Buzzer TMB12A03](#235-buzzer-tmb12a03)
  - [2.4 Aplicación móvil](#24-aplicación-móvil)
- [Capítulo 3: Diseño e implementación](#capítulo-3-diseño-e-implementación)
  - [3.1 Proceso de desarrollo](#31-proceso-de-desarrollo)
  - [3.2 Diseño de hardware](#32-diseño-de-hardware)
    - [3.2.1 Criterio de interconexión y montaje](#321-criterio-de-interconexión-y-montaje)
    - [3.2.2 Asignación de pines](#322-asignación-de-pines)
    - [3.2.3 Esquema eléctrico y circuitos de cada módulo](#323-esquema-eléctrico-y-circuitos-de-cada-módulo)
    - [3.2.4 Elección de la resistencia del divisor de la NTC](#324-elección-de-la-resistencia-del-divisor-de-la-ntc)
    - [3.2.5 Etapa de potencia y presupuesto de corriente](#325-etapa-de-potencia-y-presupuesto-de-corriente)
    - [3.2.6 Diseño del PCB](#326-diseño-del-pcb)
  - [3.3 Diseño de firmware](#33-diseño-de-firmware)
    - [3.3.1 Arquitectura: ejecutivo cíclico y Event-Triggered System](#331-arquitectura-ejecutivo-cíclico-y-event-triggered-system)
    - [3.3.2 Tareas](#332-tareas)
    - [3.3.3 Máquina de estados del sistema](#333-máquina-de-estados-del-sistema)
    - [3.3.4 Medición de temperatura](#334-medición-de-temperatura)
    - [3.3.5 Control de temperatura y alarmas](#335-control-de-temperatura-y-alarmas)
    - [3.3.6 Persistencia en Flash interna](#336-persistencia-en-flash-interna)
    - [3.3.7 Comunicación BLE](#337-comunicación-ble)
    - [3.3.8 Fragmentos de código relevantes](#338-fragmentos-de-código-relevantes)
    - [3.3.9 Pantallas del LCD](#339-pantallas-del-lcd)
- [Capítulo 4: Ensayos y resultados](#capítulo-4-ensayos-y-resultados)
  - [4.1 Pruebas funcionales del hardware](#41-pruebas-funcionales-del-hardware)
  - [4.2 Pruebas funcionales del firmware](#42-pruebas-funcionales-del-firmware)
  - [4.3 Pruebas de integración](#43-pruebas-de-integración)
  - [4.4 Console y Build Analyzer](#44-console-y-build-analyzer)
  - [4.5 Medición y análisis de WCET por tarea](#45-medición-y-análisis-de-wcet-por-tarea)
  - [4.6 Cálculo del factor de uso de CPU](#46-cálculo-del-factor-de-uso-de-cpu)
  - [4.7 Medición y análisis de consumo](#47-medición-y-análisis-de-consumo)
  - [4.8 Gestión de bajo consumo](#48-gestión-de-bajo-consumo)
  - [4.9 Cumplimiento de requisitos](#49-cumplimiento-de-requisitos)
  - [4.10 Comparación con sistemas similares](#410-comparación-con-sistemas-similares)
  - [4.11 Documentación del desarrollo realizado](#411-documentación-del-desarrollo-realizado)
- [Capítulo 5: Conclusiones](#capítulo-5-conclusiones)
  - [5.1 Resultados obtenidos](#51-resultados-obtenidos)
  - [5.2 Lecciones aprendidas](#52-lecciones-aprendidas)
  - [5.3 Próximos pasos](#53-próximos-pasos)
- [Capítulo 6: Uso de herramientas de IA](#capítulo-6-uso-de-herramientas-de-ia)
- [Capítulo 7: Bibliografía y referencias](#capítulo-7-bibliografía-y-referencias)

---

## Capítulo 1: Introducción general

### 1.1 Análisis de necesidad y objetivo

Los hornos eléctricos de uso doméstico y gastronómico de gama media suelen controlarse con un termostato mecánico y un temporizador a cuerda. Con ese esquema la temperatura real del recinto no se conoce, el tiempo de cocción depende de que el usuario esté presente y no existe ningún aviso ante una sobretemperatura. Los modelos que agregan conectividad lo hacen a un precio considerablemente mayor y, en general, dependiendo de una plataforma cerrada en la nube.

El objetivo del trabajo fue diseñar e implementar un prototipo de controlador de horno eléctrico inteligente, del tipo PMV (Producto Mínimo Viable), basado en la placa de desarrollo NUCLEO-F103RB [1]. El controlador permite:

- Medir en tiempo real la temperatura del recinto mediante un termistor NTC (*Negative Temperature Coefficient*).
- Fijar la temperatura objetivo y el tiempo de cocción desde un menú local en un display LCD (*Liquid Crystal Display*) de 16×2 caracteres.
- Elegir la fuente de calor (resistencia superior, inferior y convección) con un bloque de *dip switches*.
- Regular la luz interna del horno con un potenciómetro y una salida PWM (*Pulse Width Modulation*). Esta función se implementó y se probó en protoboard, pero no se incluyó en el PCB final (ver sección 1.5).
- Monitorear y comandar la cocción desde un teléfono celular, mediante un módulo BLE (*Bluetooth Low Energy*) HM-10.
- Guardar recetas y la última configuración en memoria FLASH interna.
- Señalizar el estado con LEDs y un *buzzer*, y pasar a un modo de falla seguro ante sobretemperatura o falla del sensor.

### 1.2 Diagrama en bloques general

El sistema se organizó en tres grupos de módulos alrededor del microcontrolador: entradas y sensores, salidas y actuadores, y comunicación y memoria no volátil. Esta organización se ilustra en la figura 1.1.

<p align="center">
<img width="90%" alt="diagrama_bloques_horno" src="https://github.com/user-attachments/assets/5cb5a1c7-a29f-4e47-aecb-1c4f25c56aa7" />
</p>

<p align="center"><em>Figura 1.1: Diagrama en bloques general del controlador de horno. A la izquierda, las entradas (botones, dip switches, potenciómetro y sensor de temperatura); al centro, la NUCLEO-F103RB; a la derecha, las salidas (LCD, buzzer, LEDs y etapa de potencia) y abajo la comunicación BLE y la memoria no volátil.</em></p>

Se aclara que este es el diagrama original; el diagrama finalmente implementado se presentará en la figura 3.1 del capítulo 3, Diseño e implementación.

### 1.3 Productos comerciales disponibles

En el mercado argentino se identificaron dos familias de productos comparables, que se resumen en la tabla 1.1.

<p align="center"><em>Tabla 1.1: Productos comerciales similares al trabajo propuesto.</em></p>

| Producto | Tipo | Características principales | Limitaciones | Enlace |
| :--- | :--- | :--- | :--- | :---: |
| Hornos eléctricos digitales *smart* (ej. Yelmo, Smartlife) | Horno completo | Display, selección de resistencias, Wi-Fi/Bluetooth mediante plataformas genéricas (Tuya / Smart Life). | App cerrada y genérica: encendido y temporizado simple, sin recetas por etapas. *Firmware* propietario. | [link](https://www.mercadolibre.com.ar/horno-electrico-empotrable-vondom-wifi-pirolitico-con-pantalla-tft-y-air-fry-60-cm-ultra-capacidad-81l/p/MLA69655801) |
| Controladores térmicos con conectividad (ej. Inkbird ITC) | Termostato externo | Lectura de temperatura en el celular y alertas. | No gestionan los actuadores propios de un horno (resistencias independientes, convección, luz). | [link](https://tiendamia.com.ar/p/amz/b01ancb24w/inkbird-controlador-de-temperatura-de-doble-etapa-calefaccion-y-refrigeracion) |
| Hornos de ecosistema cerrado (ej. Xiaomi Smart Oven) | Horno completo | Recetas desde la app, control remoto. | Requieren conexión a la nube; sin almacenamiento local de recetas para operar sin internet. Precio elevado. | [link](https://es.banggood.com/XIAOMI-Mijia-MKX02M-Electric-Oven-1300W-12L-Mijia-APP-Support-Multifunction-Countertop-Oven-p-1826801.html) |


### 1.4 Justificación del enfoque técnico

Para elegir el proyecto se compararon tres alternativas (controlador completo con STM32, controlador básico con STM32 y termostato con Arduino UNO) con seis criterios ponderados. El detalle de esa comparación está en la sección 1.2 de [PROPUESTA.md](PROPUESTA.md). Se eligió el controlador completo porque obtuvo el mayor puntaje (439 contra 354 y 314) y porque permitía integrar todos los contenidos del curso: GPIO, ADC (*Analog to Digital Converter*), *timers* y PWM, UART (*Universal Asynchronous Receiver-Transmitter*), interrupciones, memoria no volátil y máquinas de estado.

Además, el diseño se apoyó en los trabajos prácticos previos de la materia. El proyecto del TP3 (menú de configuración con LCD y botones) aportó la arquitectura base y el manejo del display, y el TP4 aportó el ADC y el PWM. Esto permitió reutilizar código ya probado y concentrar el esfuerzo en la lógica propia del horno.

### 1.5 Alcance y limitaciones

El trabajo se planteó como un prototipo que controla y señaliza, no como un horno funcional conectado a la red eléctrica. En consecuencia:

- Las resistencias calefactoras y el ventilador de convección se representaron con LEDs. La etapa de potencia real (relés o relés de estado sólido con su propio *driver*) quedó fuera del alcance, como se explica en la sección 2.1.
- La temperatura se midió con una NTC de 100 kΩ, adecuada hasta unos 250 °C. Por eso la temperatura máxima configurable se limitó a 230 °C.
- La luz interna regulada por PWM se implementó en el *firmware* y se probó en protoboard, pero se decidió no incluirla en el PCB final. La placa no tiene el potenciómetro ni el LED de la luz.
- La app móvil se resolvió con una aplicación de terminal BLE con botones programables. Se utilizó Serial Bluetooth Terminal que permite el ingreso de comando por consola directo a la placa de desarrollo.

---

## Capítulo 2: Introducción específica

### 2.1 Requisitos

Los requisitos originales se definieron en la Tabla 2 de [PROPUESTA.md](PROPUESTA.md) y se reproducen en la tabla 2.1. Durante el desarrollo algunos se modificaron; los cambios y su justificación se resumen en la tabla 2.2.

<p align="center"><em>Tabla 2.1: Requisitos originales del proyecto.</em></p>

| Grupo | ID | Descripción |
| :--- | :---: | :--- |
| Sensores | 1.1 | El sistema medirá periódicamente la temperatura interna del horno mediante un sensor térmico (NTC / termocupla) conectado al ADC o SPI del STM32. |
| | 1.2 | El sistema utilizará un potenciómetro analógico (ADC) para el ajuste fino de intensidad de luz interna o de parámetros numéricos. |
| Interfaz LCD | 2.1 | El sistema contará con una pantalla LCD (2x16 / 20x4) para visualización del menú navegable. |
| | 2.2 | El sistema mostrará en el LCD una pantalla de bienvenida y estado en reposo (`IDLE`) al encender. |
| | 2.3 | El sistema mostrará en el LCD la temperatura actual medida y la temperatura objetivo durante el proceso de cocción. |
| | 2.4 | El sistema mostrará en el LCD el tiempo restante del temporizador de cocción. |
| | 2.5 | El sistema mostrará un mensaje de alerta explícito en el LCD cuando ocurra una sobretemperatura o falla. |
| Entradas / controles | 3.1 | El sistema contará con un teclado matricial/botones (`Enter`, `Next`, `Escape`) para la navegación del menú y confirmación de valores. |
| | 3.2 | El sistema implementará filtrado de antirrebote (*debounce*) por software para todos los botones de entrada. |
| | 3.3 | El sistema contará con un bloque de dip switches para la selección directa de la fuente de calor (superior, inferior, ambas, convección). |
| Indicadores luminosos | 4.1 | LED indicador de encendido/reposo (`IDLE`). |
| | 4.2 | LED indicador de resistencias activas (`HEATING`). |
| | 4.3 | LED indicador de temperatura objetivo alcanzada (`SETPOINT OK`). |
| | 4.4 | Notificación de alarma o falla mediante titileo de los LEDs indicadores. |
| Actuadores y potencia | 5.1 | Control de las resistencias (superior/inferior) mediante salidas digitales hacia relés/MOSFETs. |
| | 5.2 | Regulación de la luz interna mediante PWM. |
| Buzzer | 6.1 | Melodía corta al confirmar un menú o el inicio de cocción. |
| | 6.2 | Patrón sonoro repetitivo al finalizar el tiempo de cocción. |
| | 6.3 | Tono continuo ante sobretemperatura o estado de FALLA. |
| Comunicación BLE | 7.1 | Comunicación con la app mediante el módulo HM-10 (UART). |
| | 7.2 | Envío periódico a la app de la temperatura y del estado del temporizador. |
| | 7.3 | Recepción desde la app de comandos de inicio, pausa y parada de emergencia. |
| | 7.4 | Recepción desde la app de perfiles o parámetros de recetas. |
| | 7.5 | Notificación a la app de alarmas de sobretemperatura o cancelación. |
| Memoria | 8.1 | Almacenamiento de las recetas en EEPROM externa (I2C) o Flash interna. |
| | 8.2 | Recuperación de la última configuración válida al iniciar. |
| Arquitectura de firmware | 9.1 | *Firmware* modular *bare metal* con patrón *super-loop*. |
| | 9.2 | Base de tiempo de 1 ms (*SysTick*) para tareas no bloqueantes. |
| | 9.3 | Lógica principal organizada en máquinas de estados finitos. |

<p align="center"><em>Tabla 2.2: Cambios de requisitos durante el desarrollo.</em></p>

| ID | Cambio | Motivo |
| :---: | :--- | :--- |
| 1.1 | Se usó solo la NTC por ADC; se descartó la termocupla tipo K con MAX6675 (SPI). | La NTC ya estaba disponible y su rango alcanza para el prototipo. Simplificó el *hardware*. Además de que la termocupla implicaba una respuesta no lineal más compleja para el procesamiento de los datos.|
| 1.2 y 5.2 | El potenciómetro se usa solo para la intensidad de la luz interna. Esta función se probó en protoboard, pero no se incluyó en el PCB final. | La temperatura y el tiempo se fijan con el menú y/o con la app; usar la perilla para ambas cosas resultaba confuso. |
| 2.1 | Se usó el LCD 16×2 del TP3. | Reutilización del *hardware* y del *driver* ya portado. |
| 3.1 | Se reemplazó el teclado matricial por 3 botones (ENTER, NEXT, ESC) más el botón de usuario de la placa (B1) como STOP. Se descartó un cuarto botón. | El menú se navega con 3 teclas, igual que en el TP3. La parada también está disponible desde la app con el comando "STOP". |
| 4.1 a 4.3 | Los tres LEDs indicadores se unificaron en un LED RGB. | Reutilizar un módulo y código de trabajos prácticos anteriores y simplificar el cableado. Se determinó color rojo para HEATING, verde para IDLE y azul para SET POINT. |
| 5.1 | Los relés se reemplazaron por LEDs (uno por resistencia y uno por el ventilador). | Al calcular las corrientes se comprobó que manejar las bobinas de los relés desde la placa superaba los límites de la hoja de datos. Se simplificó al reemplazar por LEDs, los cuáles ya sabíamos utilizar y requieren una entrega de corriente mucho menor. |
| 8.1 | Se usó la Flash interna en lugar de una EEPROM externa. | Menos conexiones y un periférico menos (se liberó el I2C1). |
| Nuevo | Alarma de temperatura relativa al objetivo, además del límite absoluto de seguridad. | Detectar que el horno se pasó de la temperatura pedida (por ejemplo, por un relé pegado) mucho antes de llegar al límite absoluto de 255 °C (ver subsección 3.3.5). |
| Nuevo | ESC funciona como STOP en dos pasos durante la cocción: la primera pulsación pide confirmación y la segunda cancela. | Evitar cancelar una cocción por un toque accidental. El STOP de B1 y el de la app siguen siendo inmediatos. |

### 2.2 Casos de uso

Los casos de uso se tomaron de la sección 2.2 de [PROPUESTA.md](PROPUESTA.md) y se ajustaron a lo implementado. Se presentan en las tablas 2.3 a 2.5.

<p align="center"><em>Tabla 2.3: Caso de uso 1, configuración e inicio de cocción desde el panel local.</em></p>

| Elemento | Definición |
| :--- | :--- |
| **Disparador** | El usuario quiere iniciar una cocción configurando los parámetros desde el panel frontal. |
| **Precondiciones** | El sistema está encendido en reposo (`IDLE`) y el sensor de temperatura funciona correctamente. |
| **Flujo básico** | 1. El usuario elige la fuente de calor con los dip switches (DIP1 superior, DIP2 inferior, DIP3 convección).<br>2. Con ENTER entra al menú y elige el modo manual o una receta.<br>3. Con NEXT ajusta la temperatura objetivo y el tiempo, y confirma cada valor con ENTER.<br>4. El sistema pasa a precalentamiento (`PREHEAT`), enciende los LEDs de las resistencias elegidas y muestra en el LCD la temperatura medida y la objetivo.<br>5. Al alcanzar la temperatura objetivo suena un aviso y comienza la cuenta regresiva (`COOKING`).<br>6. Al terminar el tiempo se apagan las resistencias y el *buzzer* emite un patrón repetitivo (`DONE`). |
| **Flujos alternativos** | a. Sobretemperatura (absoluta, o por encima del objetivo más un margen) o sensor abierto/en corto: el sistema apaga todo, pasa a `FAULT`, muestra la alerta en el LCD, hace titilar los LEDs y activa el *buzzer* continuo.<br>b. Cancelación con ESC: el LCD pide confirmación; un segundo ESC cancela y vuelve a reposo, y ENTER o 5 s sin respuesta continúan la cocción.<br>c. Pausa con NEXT: se apagan las resistencias y se detiene el tiempo; ENTER reanuda. |

<p align="center"><em>Tabla 2.4: Caso de uso 2, control y monitoreo remoto por BLE.</em></p>

| Elemento | Definición |
| :--- | :--- |
| **Disparador** | El usuario consulta o comanda el horno desde el celular. |
| **Precondiciones** | El HM-10 está vinculado con el celular y el control remoto está habilitado (DIP4). |
| **Flujo básico** | 1. El horno envía cada 1 s una línea de estado `ST:<estado>,T:<temp>,SP:<objetivo>,R:<mm:ss>`.<br>2. El usuario envía `SET:<temp>,<min>` o `RUN:<n>` para cargar parámetros o una receta guardada.<br>3. El horno responde `OK:<comando>`, actualiza el LCD y, con `START`, inicia la cocción.<br>4. El horno informa el progreso con `INFO:START`, `INFO:PREHEAT_DONE` e `INFO:DONE`. |
| **Flujos alternativos** | a. Parámetros fuera de rango: el horno responde `ERR:SET` y no cambia nada.<br>b. Pérdida de la conexión BLE: el horno sigue la cocción en curso de forma autónoma. |

<p align="center"><em>Tabla 2.5: Caso de uso 3, parada de emergencia.</em></p>

| Elemento | Definición |
| :--- | :--- |
| **Disparador** | El usuario detecta una anomalía (olor a quemado, humo) y quiere cortar la cocción de inmediato. |
| **Precondiciones** | Hay una cocción en curso. |
| **Flujo básico** | 1. El usuario presiona B1 en el panel o envía `STOP` desde la app.<br>2. El sistema apaga las resistencias, el ventilador y la luz.<br>3. El *buzzer* emite un aviso breve, el LCD muestra la cancelación y la app recibe `ALARM:CANCELLED`.<br>4. El sistema vuelve a reposo. |
| **Flujos alternativos** | a. Sin conexión BLE: se usa B1 o ESC (en dos pasos).<br>b. Si antes se supera el límite de temperatura, el sistema pasa solo a `FAULT`. |

### 2.3 Descripción de módulos principales

En esta sección se describen los componentes que se usaron pero que no fueron diseñados por el grupo.

#### 2.3.1 Placa NUCLEO-F103RB

La NUCLEO-F103RB [1] tiene un microcontrolador STM32F103RB [2] con núcleo ARM Cortex-M3 a 64 MHz, 128 KB de Flash y 20 KB de RAM. Se eligió porque es la placa de la materia y porque ya se habían usado sus periféricos en los trabajos prácticos. Los pines que no están en los conectores tipo Arduino se tomaron de los conectores *morpho* CN7 y CN10, según el manual UM1724 [3].

#### 2.3.2 Display LCD 16×2

Display de caracteres con controlador HD44780 [4], manejado en modo de 4 bits por GPIO. Se reutilizó el *driver* portado en el TP3, en el que las demoras se resolvieron sin bloquear el *super-loop*.

#### 2.3.3 Termistor NTC 100 kΩ

Termistor NTC de 100 kΩ a 25 °C con coeficiente B = 3950 K [5], conectado en un divisor resistivo a 3,3 V. La conversión de resistencia a temperatura se hizo con la ecuación del parámetro B, que se presenta en la subsección 3.3.4.

#### 2.3.4 Módulo Bluetooth HM-10

Módulo BLE basado en el CC2541 [6] que expone un puerto serie transparente a 9600 bps a través del servicio `FFE0` y la característica `FFE1`. Por ser BLE, no lo reconocen las aplicaciones pensadas para Bluetooth clásico (como las del HC-05/HC-06), y los datos viajan en paquetes de hasta 20 bytes.

#### 2.3.5 Buzzer TMB12A03

Para la señalización sonora se usó el TMB12A03, un *buzzer* electromagnético activo de 12 mm de diámetro. Al ser activo, tiene el oscilador incorporado y suena con un tono fijo cercano a 2,4 kHz con solo aplicarle tensión continua; no necesita una señal PWM. Su tensión nominal es de 3 V, con un rango de operación de 1,5 V a 5 V, y su consumo máximo es de 30 mA [13]. Como funciona a la tensión de las salidas del microcontrolador, se conectó directamente a un pin GPIO, sin resistencia ni transistor (ver subsección 3.2.3). Con un *buzzer* activo no puede cambiarse la frecuencia, por lo que los distintos avisos se diferenciaron por la duración y el ritmo de los pitidos.

### 2.4 Aplicación móvil

La interfaz móvil no se desarrolló como parte del trabajo: se usó la aplicación Serial Bluetooth Terminal [7] para Android, que reconoce módulos BLE como el HM-10 y permite programar botones de macro. Se configuraron de la siguiente forma:

- Conexión: menú *Devices*, pestaña *Bluetooth LE*, y selección del módulo.
- Envío: fin de línea LF (`\n`), que es el que el *firmware* espera para procesar cada comando.
- Recepción: fin de línea CR+LF, que es con el que el horno termina sus mensajes.
- Macros: M1 `START`, M2 `PAUSE`, M3 `STOP` y M4 `STATUS`. En las pruebas se usó directamente la consola; los dos modos de uso son equivalentes.

Los comandos con parámetros (`SET`, `REC` y `RUN`) se escribieron en el cuadro de texto de la aplicación. En la figura 2.1 se muestra la consola durante la configuración de una cocción. El protocolo de comandos se describe en la subsección 3.3.7.

<p align="center">
<img width="30%" alt="Screenshot_20261125-184705" src="https://github.com/user-attachments/assets/2d7281b6-8145-4c77-b049-bc905a2c5d95" />
</p>
<p align="center"><em>Figura 2.1: Consola de Serial Bluetooth Terminal durante la configuración de una cocción.</em></p>

---

## Capítulo 3: Diseño e implementación

### 3.1 Proceso de desarrollo

El trabajo se desarrolló en etapas, que se resumen en la tabla 3.1. Las entregas intermedias están registradas en la bitácora del [README.md](README.md).

<p align="center"><em>Tabla 3.1: Etapas del desarrollo del trabajo.</em></p>

| Fecha | Etapa | Resultado |
| :---: | :--- | :--- |
| 07/10/2026 | Entrega 01: README y bitácora | Repositorio creado y docentes invitados. |
| 30/10/2026 | Entrega 02: [PROPUESTA.md](PROPUESTA.md) | Selección del proyecto, 29 requisitos y 3 casos de uso. Hubo correcciones del flujo de *pull requests* antes de su aprobación. |
| 11/11/2026 | *Firmware* base | Se unió la arquitectura del TP3 (super-loop, *tick* de 1 ms, máquinas de estado, LCD y botones) con el ADC y el PWM del TP4. Se agregaron las tareas nuevas: control, BLE y memoria. Se validó la lógica con una simulación en PC antes de tener el *hardware* armado (ver sección 4.2). |
| 13/11/2026 | Asignación de pines | Se remapearon periféricos para evitar conflictos entre el TP3 y el TP4 (ver subsección 3.2.2). |
| 18/11/2026 | Cambios de *hardware* | EEPROM externa reemplazada por Flash interna; relés reemplazados por LEDs; resistencia fija de la NTC cambiada de 4,7 kΩ a 1 kΩ y límites de temperatura ajustados al rango de la NTC. |
| 20/11/2026 | Entrega 03: [Informe de Avance](Informe_de_Avance.md) | Primeras pruebas por módulo en protoboard. En ese momento estaban implementados pero sin probar el tiempo restante y la alerta de falla en el LCD (2.4, 2.5); faltaban configurar la melodía y el tono de falla del *buzzer* (6.1, 6.3), el titileo de los LEDs (4.4) y el PWM de la luz (5.2); y los comandos recibidos por BLE todavía no ejecutaban la acción pedida (7.3, 7.4). Ya se habían decidido los LEDs en lugar de relés y el LED RGB. |
| 25/11/2026 | Depuración en protoboard | Se resolvieron fallas del LCD (conexionado), un dip switch que leía siempre activo por un puente olvidado y un error de inicialización del actuador que dejaba apagado el LED de reposo. Los comandos BLE no se ejecutaban por la configuración del fin de línea en la app y por un eco en el enlace que generaba una catarata de respuestas de error; se agregó al *firmware* un modo de diagnóstico y protecciones contra el eco (ver secciones 4.1 y 4.2). Para las pruebas se bajaron los mínimos de temperatura y tiempo. |
| 02/12/2026 | Prueba integral en protoboard | Funcionamiento completo del sistema con todos los periféricos conectados, comandado desde el panel y desde Serial Bluetooth Terminal (ver sección 4.3). |
| 03/12/2026 | Alarma relativa y *buzzer* definitivo | Se agregó la alarma de temperatura relativa al objetivo, se volvió a los límites normales de temperatura y tiempo, y se incorporó el *buzzer* TMB12A03 conectado directamente a PB13, que se probó con resultado correcto. |
| 05/12/2026 | Diseño del PCB en KiCad (versión 1) | Placa de una capa que se monta sobre la NUCLEO-F103RB y reúne todos los periféricos probados en protoboard (ver subsección 3.2.6). |
| 11/12/2026 | Entrega 04: esqueleto de la memoria | Entrega de un boceto de la memoria final (.md), junto con el código desarrollado. |
| 14/12/2026 | Revisión del PCB (versión 2) | Al comparar el diseño con la asignación de pines del *firmware* se encontraron errores que se corrigieron antes de fabricar: el LED de SETPOINT iba a un pin de GND de la Nucleo, el conector del *buzzer* tenía 5 V y se reacomodaron los colores del LED RGB (ver subsección 3.2.6). |
| [completar] | Fabricación y soldado del PCB | Placa versión 2 fabricada y soldada. |
| 18/12/2026 | Pruebas sobre el PCB | En la primera prueba la temperatura quedaba fija (~137 °C), el módulo Bluetooth se vinculaba pero no enviaba el estado ni recibía comandos, y los LEDs de las cargas no encendían. Se corrigieron las conexiones de la NTC y del HM-10, y con eso el sistema completo funcionó sobre el PCB (ver sección 4.1). |
| En proceso | Mediciones, video y memoria final | - |
| En proceso | Entrega final | - |


A partir de los cambios de la tabla 3.1 se actualizó el diagrama en bloques de la figura 1.1. El diagrama final se presenta en la figura 3.1. Respecto del diseño inicial, los cambios fueron los siguientes:

- Sensor de temperatura: quedó solo la NTC leída por el ADC; se descartó la termocupla tipo K con el MAX6675 por SPI.
- Entradas: el teclado matricial previsto se reemplazó por tres botones (ENTER, NEXT y ESC), más el botón B1 de la Nucleo como STOP.
- Indicadores: los tres LEDs de estado (IDLE, HEATING y SETPOINT) se unificaron en un LED RGB.
- Etapa de potencia: los relés de las resistencias y del ventilador se reemplazaron por un LED por carga (ver subsección 3.2.5).
- Memoria no volátil: la EEPROM externa por I2C se reemplazó por la última página de la Flash interna, con lo que dejó de usarse el bus I2C.
- Luz interna: el potenciómetro y la salida PWM se mantuvieron en el *firmware* y se probaron en protoboard, pero no se incluyeron en el PCB final.

<p align="center">
<img width="90%" alt="diagrama_bloques_horno" src="https://github.com/user-attachments/assets/5f16de54-6082-400d-a4cd-b924507c866c" />
</p>

<p align="center"><em>Figura 3.1: Diagrama en bloques final, con los periféricos y sus conexiones.</em></p>

### 3.2 Diseño de hardware

#### 3.2.1 Criterio de interconexión y montaje

El desarrollo se hizo en dos etapas. Primero, cada módulo y luego el sistema completo se probaron en protoboard, conectando los periféricos a la NUCLEO-F103RB con cables. Esa etapa sirvió solo para validar el diseño eléctrico y el *firmware* antes de fijarlo.

Una vez verificado el funcionamiento integral, se diseñó en KiCad un PCB (*Printed Circuit Board*) propio sobre el que se suelda el prototipo final, como exigen las pautas del trabajo de no usar protoboard. El diseño de esa placa se describe en la subsección 3.2.6.

#### 3.2.2 Asignación de pines

La asignación de pines partió de la de los trabajos prácticos, para reutilizar el conexionado del LCD y de los botones. Hubo tres conflictos, que se resolvieron así:

- El PWM del TP4 estaba en PA6, que en el TP3 es el botón ESC. Se movió a TIM3_CH3 en PB0.
- Los pines por defecto de USART3 (PB10/PB11) chocaban con el dato D6 del LCD en PB10. Se usó el *partial remap* de USART3 a PC10/PC11.
- Los pines por defecto del I2C1 chocaban con el botón ENTER (PB6). Se usó el *remap* a PB8/PB9. Este periférico se eliminó después, al pasar a la Flash interna.

La asignación final se presenta en la tabla 3.2.

<p align="center"><em>Tabla 3.2: Asignación de pines de la NUCLEO-F103RB.</em></p>

| Función | Periférico | Pin del micro | Pin Arduino / morpho |
| :--- | :--- | :---: | :---: |
| LCD RS | GPIO salida | PA9 | D8 |
| LCD E | GPIO salida | PC7 | D9 |
| LCD D4 / D5 / D6 / D7 | GPIO salida | PB5 / PB4 / PB10 / PA8 | D4 / D5 / D6 / D7 |
| Botón ENTER | GPIO entrada, *pull-up* | PB6 | D10 |
| Botón NEXT | GPIO entrada, *pull-up* | PA7 | D11 |
| Botón ESC | GPIO entrada, *pull-up* | PA6 | D12 |
| Botón STOP (B1 de la placa) | GPIO entrada | PC13 | — |
| DIP1 (superior) / DIP2 (inferior) | GPIO entrada, *pull-up* | PC0 / PC1 | A5 / A4 |
| DIP3 (convección) / DIP4 (habilita BLE) | GPIO entrada, *pull-up* | PC2 / PC3 | CN7-35 / CN7-37 |
| NTC | ADC1_IN0 | PA0 | A0 |
| Potenciómetro de la luz (solo en protoboard) | ADC1_IN1 | PA1 | A1 |
| Luz interna (solo en protoboard) | TIM3_CH3 (PWM) | PB0 | A3 |
| HM-10 RXD / TXD | USART3 TX / RX (*partial remap*), 9600 bps; RX con *pull-up* | PC10 / PC11 | CN7-1 / CN7-2 (en el PCB, con cables cruzados) |
| LED resistencia superior / inferior / ventilador | GPIO salida | PC4 / PC5 / PC6 | CN10-34 / CN10-6 / CN10-4 |
| LEDs de estado IDLE / HEATING / SETPOINT (LED RGB) | GPIO salida | PC8 / PC9 / PB12 | CN10-2 / CN10-1 / CN10-16 |
| *Buzzer* TMB12A03 | GPIO salida (directo) | PB13 | CN10-30 |

La tabla corresponde a la versión final, sobre el PCB. En las pruebas en protoboard la NTC estaba en A1 y el potenciómetro en A0; como en el PCB el divisor de la NTC quedó conectado a A0, se intercambiaron los dos canales en `board.h` (ver sección 4.1).

#### 3.2.3 Esquema eléctrico y circuitos de cada módulo

El esquema completo se presenta en la figura 3.2. Los criterios de diseño de cada circuito fueron los siguientes:

- Botones y dip switches: se conectaron entre el pin y GND, con la resistencia de *pull-up* interna del micro. Por eso no llevan resistencias externas y son activos en bajo.
- LEDs: los tres LEDs que representan las cargas, cada uno con una resistencia serie de 330 Ω. El módulo RGB cuenta con sus propias resistencias. En las pruebas en protoboard hubo además un LED con 330 Ω para la luz interna, manejado por PWM, que no se incluyó en el PCB.
- *Buzzer*: el TMB12A03 se conectó con su terminal positivo a PB13 y el negativo a GND, sin resistencia ni transistor. La salida en alto (3,3 V) lo hace sonar y en bajo lo apaga, por lo que en `board.h` se definió `BUZZER_ON` como `GPIO_PIN_SET`.
- NTC: divisor entre 3,3 V y GND con la resistencia fija arriba y la NTC abajo (ver subsección 3.2.4). Nunca se alimentó a 5 V, porque la entrada del ADC no lo tolera.
- Potenciómetro de la luz (solo en protoboard): entre 3,3 V y GND, con el cursor al ADC.
- HM-10: conexión cruzada (TXD del módulo al RX del micro y viceversa), alimentado a 5 V. En el PCB el cruce se hizo con cables (ver sección 4.1).
- LCD: alimentado a 5 V, RW a GND y contraste con un *trimpot* (RV1, de 1 kΩ en el PCB) y luz de fondo con una resistencia de 1 kΩ.


<p align="center">
<img width="90%" alt="esquema_electrico" src="imagenes/memoria/esquema_electrico.png" />
</p>

<p align="center"><em>Figura 3.2: Esquema eléctrico del controlador, exportado del proyecto de KiCad del PCB.</em></p>

#### 3.2.4 Elección de la resistencia del divisor de la NTC

Con la NTC abajo y la resistencia fija arriba, la tensión en la entrada del ADC es la de la ecuación (3.1):

$$V_{ADC} = 3{,}3\ \mathrm{V} \cdot \frac{R_{NTC}}{R_{NTC} + R_{fija}} \qquad (3.1)$$

La resistencia de la NTC sigue la ecuación del parámetro B (3.2), con $R_0 = 100\ \mathrm{k\Omega}$, $T_0 = 298{,}15\ \mathrm{K}$ y $B = 3950\ \mathrm{K}$:

$$R_{NTC}(T) = R_0 \cdot e^{B\left(\frac{1}{T} - \frac{1}{T_0}\right)} \qquad (3.2)$$

En el rango de cocción la NTC baja a valores del orden de 1 kΩ (por ejemplo, unos 0,74 kΩ a 200 °C). Con la resistencia fija original de 4,7 kΩ, la tensión quedaba comprimida cerca de 0 V y la resolución en ese rango era pobre. Por eso se cambió a 1 kΩ, que ubica la tensión cerca de la mitad del rango del ADC en la zona de trabajo. En el *firmware*, el valor de la resistencia fija se cargó con el valor medido con el tester (`NTC_R_FIX_OHM`).

#### 3.2.5 Etapa de potencia y presupuesto de corriente

En la propuesta, las resistencias y el ventilador se iban a manejar con relés. Al calcular las corrientes se encontró que alimentar las bobinas de los relés desde la placa superaba los límites indicados en la hoja de datos [2], [3]. Como el objetivo del trabajo era el controlador y no la etapa de potencia, se decidió representar cada carga con un LED. El presupuesto de corriente final se presenta en la tabla 3.3.

<p align="center"><em>Tabla 3.3: Presupuesto de corriente del prototipo.</em></p>

| Carga | Alimentación | Corriente estimada [mA] | Cantidad | Total [mA] |
| :--- | :---: | :---: | :---: | :---: |
| LEDs de cargas (330 Ω) | 3,3 V (GPIO) | pendiente | 3 | pendiente|
| LED RGB | 3,3 V (GPIO) | pendiente | 1 | pendiente |
| *Buzzer* TMB12A03 | 3,3 V (GPIO) | 30 (máx. según hoja de datos) pendiente | 1 | pendiente |
| LCD con *backlight* | 5 V | pendiente | 1 | pendiente |
| HM-10 | pendiente | pendiente | 1 | pendiente |
| **Total** | | | | **pendiente** |

#### 3.2.6 Diseño del PCB

Para el prototipo final se diseñó en KiCad un PCB que funciona como *shield* de la NUCLEO-F103RB: se monta encima de ella y reúne en un solo lugar todos los componentes que en la etapa de pruebas estaban en el protoboard. La distribución de componentes y pistas se presenta en la figura 3.3, y la vista 3D de ambas caras en las figuras 3.4 y 3.5. El proyecto de KiCad está en la carpeta [`hardware/kicad/Placa`](hardware/kicad/Placa).

<p align="center">
<img width="80%" alt="pcb_kicad_layout" src="imagenes/memoria/pcb_kicad_layout.jpeg" />
</p>

<p align="center"><em>Figura 3.3: Diseño del PCB en KiCad. Las pistas y el plano de masa están en la cara inferior. Al centro, los conectores hembra para los morpho CN7 y CN10 y los conectores macho tipo Arduino; abajo, el LCD.</em></p>

<p align="center">
<img width="80%" alt="pcb_kicad_3d_superior" src="imagenes/memoria/pcb_kicad_3d_superior.jpeg" />
</p>

<p align="center"><em>Figura 3.4: Vista 3D de la cara superior del PCB con los componentes montados.</em></p>

<p align="center">
<img width="80%" alt="pcb_kicad_3d_inferior" src="imagenes/memoria/pcb_kicad_3d_inferior.jpeg" />
</p>

<p align="center"><em>Figura 3.5: Vista 3D de la cara inferior del PCB, con las pistas, el plano de masa y la identificación del grupo y de la materia.</em></p>

Las características principales de la placa se resumen en la tabla 3.4.

<p align="center"><em>Tabla 3.4: Características del PCB.</em></p>

| Característica | Valor |
| :--- | :--- |
| Dimensiones | 119,5 mm × 100 mm |
| Capas de cobre usadas | Una (cara inferior, B.Cu). La cara superior solo lleva los componentes y la serigrafía. |
| Ancho de pista | 1,5 mm en todas las pistas |
| Plano de masa | Relleno de cobre conectado a GND en la cara inferior |
| Vías | Ninguna |
| Puentes | Tres resistencias de 0 Ω: R5 y R6 llevan las señales E y RS del LCD, y R7 la del LED de SETPOINT, por encima de otras pistas |
| Tecnología de montaje | Todos los componentes son de inserción (THT) |

Los criterios del diseño fueron los siguientes:

- Una sola capa de cobre: todas las pistas se trazaron en la cara inferior, sin vías. Esto simplifica la fabricación y el soldado manual; donde dos pistas debían cruzarse se usaron resistencias de 0 Ω como puentes.
- Pistas anchas y plano de masa: el ancho de 1,5 mm sobra para las corrientes del circuito y tolera mejor un proceso de fabricación artesanal. El relleno de cobre a GND reduce la resistencia del retorno y el ruido sobre la lectura de la NTC.
- Conexión con la Nucleo: la placa lleva tiras de pines hembra para los dos conectores *morpho* (J5 para CN7 y J6 para CN10) y tiras macho para los conectores tipo Arduino (J2 para D0–D7, J4 para D8–D15 y J3 para A0–A5) y para el conector de alimentación (J1). Así quedan disponibles los pines que no están en los conectores Arduino (PC0–PC11, PB12, PB13) sin cables sueltos, y la placa toma 3,3 V, 5 V y GND de la Nucleo.
- Distribución por función: a la izquierda, los indicadores (LED RGB de estado y los tres LEDs que representan las resistencias y el ventilador, cada uno de estos últimos con su resistencia de 330 Ω) y el conector rotulado "Teclado" (J8), al que se conectan los botones ENTER, NEXT y ESC; a la derecha, el conector del módulo HM-10 (J7), el bloque de *dip switches* (SW1) y la NTC (TH1); abajo, el LCD 16×2 (DS1) con su *trimpot* de contraste (RV1) y la resistencia de la luz de fondo (R4, 1 kΩ), y el *buzzer* (BZ1), soldado directamente a la placa.
- Divisor de la NTC ajustable: la resistencia fija del divisor de la NTC se reemplazó por un *trimpot* de 1 kΩ (RV2) conectado como resistencia variable. Permite calibrar la lectura ajustando su valor y cargando el valor medido en `NTC_R_FIX_OHM`.
- Módulos enchufables: el HM-10 y el LCD van en conectores, de modo que pueden retirarse para depurar o reemplazarse sin desoldar.
- Puntos de masa: dos conectores de dos pines (sin referencia en el diseño) llevan GND, para conectar la punta del osciloscopio o del tester durante las mediciones.
- Identificación: la placa lleva el nombre de la materia y los apellidos de los integrantes del grupo.

Antes de mandar a fabricar, se revisó la lista de conexiones del PCB (*netlist*) contra la asignación de pines del *firmware* (tabla 3.2) y el *pinout* de la Nucleo [3]. En la primera versión se encontraron tres problemas, que se corrigieron en la versión 2:

- El LED de SETPOINT estaba conectado al pin 20 de CN10, que en la Nucleo es GND, en lugar del pin 16 (PB12). Se corrigió la pista, con un puente de 0 Ω (R7) para cruzar otras pistas.
- El *buzzer* iba en un conector de tres pines que incluía 5 V. Como el TMB12A03 se maneja directamente desde PB13, se reemplazó por el *buzzer* soldado (BZ1) entre PB13 y GND.
- Se reasignaron los canales del LED RGB, con el rojo para HEATING (tabla 2.2). [confirmar: en el diseño de la versión 2 el verde quedó en SETPOINT y el azul en IDLE, mientras que la tabla 2.2 indica verde para IDLE y azul para SET POINT]

Al probar la placa fabricada aparecieron otros dos errores de conexión, que se describen en la sección 4.1 junto con su solución:

- La NTC llegaba al pin A0 (PA0), pero el *firmware* la leía en A1 (PA1), por lo que la temperatura quedaba fija. Se resolvió en el *firmware*, intercambiando los canales del ADC.
- Las líneas TX y RX del HM-10 no quedaban cruzadas con las de la USART3, por lo que el módulo se vinculaba con el celular pero no había comunicación en ningún sentido. Se resolvió conectando el módulo con cables cruzados.

Las figuras 3.3 a 3.5 corresponden a la primera versión del diseño; la versión 2 conserva la misma distribución, con las correcciones mencionadas. [completar: reemplazar por las imágenes de la versión 2 o por fotos de la placa soldada]


### 3.3 Diseño de firmware

#### 3.3.1 Arquitectura: ejecutivo cíclico y Event-Triggered System

El proyecto de STM32CubeIDE completo está en la carpeta [`tdse-tf_horno/`](tdse-tf_horno) del repositorio; el código propio del trabajo está en `tdse-tf_horno/app/`.

El *firmware* se programó *bare metal* (sin sistema operativo) como un ETS (*Event-Triggered System*) de ejecución cíclica. Se partió de la  base del proyecto del TP3 y se mantuvo su estructura:

- `main.c`, generado por STM32CubeMX, inicializa los periféricos y llama a `app_init()` y, dentro del lazo principal, a `app_update()`.
- El *callback* del *SysTick* (`HAL_SYSTICK_Callback`) incrementa un contador de *ticks* cada 1 ms.
- `app_update()` ejecuta una vuelta del *super-loop* por cada *tick* pendiente: recorre la lista de tareas (`task_cfg_list[]`) y llama al *update* de cada una, midiendo su tiempo de ejecución.
- Entre vueltas, el núcleo se duerme con la instrucción `WFI` (*Wait For Interrupt*) y lo despierta la próxima interrupción. Esta función se habilita con `APP_LOW_POWER` en `app.h`.

Cada tarea sigue el patrón del TP3: un archivo `.c` con su máquina de estados, un `_attribute.h` con los estados, eventos y la estructura de datos, y un `_interface` con las funciones que usan las demás tareas para enviarle eventos (por ejemplo, `put_event_task_system()`). Las tareas se comunican por colas de eventos y nunca se llaman entre sí directamente. El esquema se ilustra en la figura 3.6.

<p align="center">
<img width="95%" alt="diagrama_tareas" src="imagenes/memoria/diagrama_tareas.png" />
</p>

<p align="center"><em>Figura 3.6: Tareas del firmware agrupadas según el esquema escuchar, procesar y actuar, y la información que intercambian. Las flechas indican el sentido de los eventos y datos; la línea punteada indica los mensajes que `task_system` envía a la app. En gris, `task_pwm`, que sigue en el firmware pero no tiene hardware en el PCB.</em></p>

#### 3.3.2 Tareas

Las tareas, en el orden en que se ejecutan en cada vuelta, se describen en la tabla 3.5. El orden sigue el esquema escrutar, procesar y actuar.

<p align="center"><em>Tabla 3.5: Tareas del firmware.</em></p>

| Tarea | Origen | Función | Periféricos |
| :--- | :--- | :--- | :--- |
| `task_sensor` | TP3 (ampliada) | Lee los botones y los dip switches con antirrebote por máquina de estados y genera eventos hacia `task_system`. | GPIO |
| `task_adc` | TP4 (ampliada) | Convierte el potenciómetro y la NTC sin bloquear, promedia, pasa la NTC a °C y detecta sobretemperatura o sensor abierto/en corto. | ADC1 |
| `task_ble` | Nueva | Recibe por interrupción las líneas de la app, las interpreta y las traduce a eventos. Envía el estado cada 1 s y los avisos. | USART3 + interrupciones |
| `task_system` | TP3 (reescrita) | *Statechart* principal del horno (ver subsección 3.3.3). | — |
| `task_control` | Nueva | Control ON/OFF con histéresis de las resistencias elegidas con los dips. | — |
| `task_eeprom` | Nueva | Guarda y recupera las recetas y la última configuración en la última página de la Flash interna. | Flash |
| `task_actuator` | TP3 (ampliada) | Maneja los LEDs de cargas, los LEDs de estado y el *buzzer* con modos OFF, ON, BLINK y PULSE. | GPIO |
| `task_pwm` | TP4 (modificada) | Fija el ciclo de trabajo de la luz interna según el potenciómetro. Sigue en el *firmware*, aunque el PCB final no tiene la luz. | TIM3_CH3 |
| `task_display` | TP3 | Escribe en el LCD los textos que pide `task_system`, sin bloquear. | GPIO |

En `task_pwm` se reemplazó la función `setPWM()` del TP4, que detenía y volvía a inicializar el *timer* en cada llamada, por una escritura directa del registro de comparación (`__HAL_TIM_SET_COMPARE()`). Así se evitaron cortes en la señal al mover el potenciómetro.

#### 3.3.3 Máquina de estados del sistema

La lógica del horno se modeló con un *statechart* con tres modos de operación: NORMAL, SET_UP y FALLA. Se ilustra en la figura 3.7.

<p align="center">
<img width="90%" alt="statechart" src="imagenes/memoria/statechart.png" />
</p>

<p align="center"><em>Figura 3.7: Statechart del horno. Modo SET_UP: MENU, SET_TEMP, SET_TIME y SEL_RECIPE. Modo NORMAL: IDLE, DONE y los estados de cocción (PREHEAT, COOKING y PAUSED). Modo FALLA: FAULT, que apaga todas las cargas, activa el buzzer continuo y hace titilar los LEDs. Las transiciones que salen del recuadro «En cocción» valen para sus tres estados. STOP agrupa B1, el comando de la app y ESC confirmado en dos pasos.</em></p>

Los aspectos principales de su diseño fueron:

- En `PREHEAT` y `COOKING`, `task_system` le pasa a `task_control` la temperatura objetivo y la fuente de calor; el control decide cuándo encender cada carga.
- Los dip switches se leen en todo momento, de modo que la fuente de calor puede cambiarse con el horno funcionando.
- El STOP por ESC se implementó en dos pasos. La primera pulsación muestra "Cancelar coccion / ESC=Si ENTER=No" y abre una ventana de 5 s. Un segundo ESC cancela; ENTER o el vencimiento de la ventana descartan el pedido. El STOP de B1 y el de la app son inmediatos.
- Los límites se fijaron en el rango de la NTC: temperatura objetivo máxima de 230 °C y paso a FALLA a 255 °C. Los límites, el paso de cada valor en el menú y los valores por defecto se definieron como constantes en `task_system_attribute.h`, de modo que el menú, la validación de `SET` y la carga desde la Flash usan los mismos valores. Para las pruebas de funcionamiento en protoboard estos valores se modificaron temporalmente, de modo de poder recorrer ciclos completos en poco tiempo con la NTC a temperatura ambiente y de llegar a los límites desde la app. Los valores definitivos y los usados en las pruebas se comparan en la tabla 3.6.
- `START` desde la app solo se acepta en reposo o en pausa, y con al menos una resistencia elegida (DIP1 o DIP2). Si no hay ninguna, el horno responde `ERR:NO_HEAT_SOURCE` y el LCD muestra durante 2 s "Sin resistencia / Active DIP 1 o 2".
- Los comandos `SET` y `RUN` de la app solo se atienden en reposo. Al iniciar una cocción se guarda en la Flash la última configuración usada (requisito 8.2).
- Si al iniciar la lectura de la NTC no es válida, el sistema pasa directamente a FALLA de sensor.
- La luz interna se enciende al iniciar la cocción y se apaga al terminar, al cancelar o en FALLA.
- En DONE el *buzzer* suena de forma intermitente durante un máximo de 30 s; se sale con ENTER, ESC o STOP.

<p align="center"><em>Tabla 3.6: Límites de configuración de la cocción: valores definitivos y valores usados en las pruebas de funcionamiento.</em></p>

| Parámetro | Constante | Definitivo | Pruebas de funcionamiento |
| :--- | :--- | :---: | :---: |
| Temperatura mínima | `SYS_TEMP_MIN_C` | 50 °C | 15 °C |
| Temperatura máxima | `SYS_TEMP_MAX_C` | 230 °C | 230 °C |
| Paso de temperatura en el menú | `SYS_TEMP_STEP_C` | 10 °C | 10 °C |
| Temperatura por defecto | `SYS_TEMP_DEFAULT_C` | 180 °C | 180 °C |
| Tiempo mínimo | `SYS_TIME_MIN_MIN` | 5 min | 1 min |
| Tiempo máximo | `SYS_TIME_MAX_MIN` | 180 min | 180 min |
| Paso de tiempo en el menú | `SYS_TIME_STEP_MIN` | 5 min | 5 min |
| Tiempo por defecto | `SYS_TIME_DEFAULT_MIN` | 30 min | 30 min |
| Margen de la alarma relativa | `SYS_OVER_SP_MARGIN_C` | 10 °C | 3 °C |

En el menú, NEXT suma el paso y, al superar el máximo, vuelve al mínimo. Desde la app (`SET`) se acepta cualquier valor dentro del rango, sin importar el paso.

En los valores definitivos los mínimos son múltiplos del paso, de modo que desde el menú se recorren todos los valores entre el mínimo y el máximo (50, 60, …, 230 °C y 5, 10, …, 180 min). En las pruebas, en cambio, el objetivo era poder cargar desde la app (`SET`) valores cercanos a la temperatura ambiente y tiempos de 1 minuto, y llegar a los límites, sin importar el recorrido del menú.

#### 3.3.4 Medición de temperatura

`task_adc` convierte por turnos el potenciómetro y la NTC, sin esperar activamente el fin de conversión, y promedia varias muestras para reducir el ruido. A partir de las cuentas se calcula la resistencia de la NTC con la ecuación (3.1) y la temperatura con la ecuación (3.2). Si la lectura queda fuera del rango físico posible (NTC abierta o en corto), se genera un evento de falla de sensor.

Para las pruebas sin NTC se agregó la opción `ADC_SIMULATE_TEMP_WITH_POT`, que toma la temperatura del potenciómetro. Sin esa opción, y sin la NTC conectada, el sistema entra en FALLA, que es el comportamiento seguro esperado.

#### 3.3.5 Control de temperatura y alarmas

Se usó un control ON/OFF con histéresis (`CTRL_HYST_C`, de 3 °C): las resistencias elegidas se encienden cuando la temperatura baja de $T_{obj} - 3$ °C y se apagan cuando supera $T_{obj} + 3$ °C. Entre esos dos valores mantienen el estado en que estaban. Sin la histéresis, el ruido de la NTC (del orden de ±1 °C) haría conmutar las cargas muchas veces por segundo alrededor del objetivo. Además, entre dos conmutaciones tienen que pasar al menos 2 s (`CTRL_MIN_SWITCH_MS`), para proteger los relés de la versión con etapa de potencia. El precalentamiento se da por terminado cuando la temperatura llega a 5 °C del objetivo (`CTRL_SETPOINT_BAND_C`); en ese momento se enciende el LED SETPOINT y empieza a correr el tiempo. Se eligió este control porque las resistencias reales se conmutarían con relés, que no admiten conmutación rápida, y porque la inercia térmica de un horno hace innecesario un PID para el alcance del prototipo.

Además del control, el sistema tiene dos alarmas de temperatura independientes, que se comparan en la tabla 3.7.

<p align="center"><em>Tabla 3.7: Alarmas de temperatura.</em></p>

| | Alarma absoluta de seguridad | Alarma relativa al objetivo |
| :--- | :--- | :--- |
| Límite | Fijo: 255 °C (`TEMP_SAFETY_MAX_C`). | Variable: objetivo + margen (`SYS_OVER_SP_MARGIN_C`, 10 °C; 3 °C en las pruebas). |
| Cuándo se vigila | Siempre, aun en reposo. | Solo durante el precalentamiento, la cocción y la pausa. |
| Confirmación | Inmediata. | La temperatura debe quedar sobre el límite 3 s seguidos (`SYS_OVER_SP_DELAY_MS`). |
| Liberación | Debajo de 225 °C (histéresis de 30 °C, `TEMP_SAFETY_HYST_C`). | Debajo de objetivo + margen − 2 °C (`SYS_OVER_SP_HYST_C`): objetivo + 8 °C. |
| LCD | `!!   FALLA    !!` / `SOBRETEMPERATURA` | `!!   FALLA    !!` / `TEMP > OBJETIVO` |
| App | `ALARM:OVERTEMP` | `ALARM:OVER_SP` |
| Qué detecta | Una situación grave, que nunca debería alcanzarse con el control funcionando. | Que el horno se pasó de lo pedido y no está regulando, por ejemplo por un relé pegado. |

El límite relativo se calcula con la ecuación (3.3), donde $T_{obj}$ es la temperatura objetivo elegida en el menú, con `SET` desde la app o con una receta:

$$T_{alarma} = T_{obj} + \Delta T_{margen} \qquad (3.3)$$

Por ejemplo, con un objetivo de 180 °C la alarma relativa se dispara a 190 °C, mientras que la absoluta sigue en 255 °C. Si se cambia el objetivo, el límite se recalcula solo.

La alarma relativa se agregó porque la absoluta llega tarde: si un relé quedara pegado durante una cocción a 100 °C, el horno tendría que superar los 255 °C para que se cortara. Con la alarma relativa, la falla se detecta pocos grados por encima del objetivo. Las dos alarmas llevan al mismo estado FAULT: se apagan todas las cargas, suena el *buzzer* de forma continua y titilan los LEDs. Cuando la causa desaparece, el *buzzer* se calla y el LCD muestra `FALLA superada` / `ESC p/ reset`; si la condición vuelve antes del ESC, la alarma se reactiva. Si mientras está activa la alarma relativa se alcanza el límite absoluto, este la reemplaza, por ser la más grave.

En el diseño se resolvieron dos casos particulares:

- El retardo de confirmación de 3 s evita que un pico de ruido de la NTC dispare una falsa alarma.
- La alarma relativa se arma recién cuando la temperatura estuvo al menos una vez por debajo del límite. Así, iniciar una receta de 100 °C con el horno todavía a 200 °C, por una cocción anterior, no genera una falsa alarma.

El margen definitivo se fijó en 10 °C. Tiene que ser mayor que la histéresis del control, porque las resistencias recién se apagan al superar el objetivo + 3 °C, y además dejar lugar para el sobrepaso: por la inercia térmica, la temperatura de un horno sigue subiendo algunos grados después de apagar las resistencias. Con 10 °C quedan unos 7 °C de margen para ese sobrepaso, sin que la alarma deje de detectar una falla mucho antes que el límite absoluto.

En las pruebas de funcionamiento en protoboard el margen se bajó a 3 °C (antes se había usado 5 °C), para poder disparar la alarma calentando la NTC con los dedos. Ese valor no sirve para un horno real, porque coincide con el punto en que el control apaga las resistencias y cualquier sobrepaso de más de 3 s produciría una FALLA.

#### 3.3.6 Persistencia en Flash interna

Las recetas y la última configuración se guardan en la última página de la Flash (1 KB en `0x0801FC00`). Para que el código no la pise, se redujo en el *linker script* la región de Flash de 128 KB a 127 KB. Al iniciar, `task_eeprom` lee la página y valida su contenido; si no es válido, carga los valores por defecto (180 °C, 30 min y cuatro recetas de ejemplo).

Mientras se borra o se programa la Flash, el STM32F103 no puede leerla, por lo que el núcleo queda detenido hasta que termina la operación [10]. Es la única operación bloqueante del sistema: se midió un tiempo de ejecución de `task_eeprom` de unos 22,8 ms al grabar (ver sección 4.5), acorde con el tiempo de borrado de página de 20 ms a 40 ms de la hoja de datos [2]. Para que ocurra pocas veces, solo se graba si el contenido cambió y 2 s después del último cambio (`DEL_EE_WRITE_DELAY_MS`), lo que agrupa varios cambios en una sola grabación. En la práctica se graba al guardar una receta (`REC`) y al iniciar una cocción con una configuración distinta de la última guardada; en este último caso, la grabación ocurre durante los primeros segundos del precalentamiento. 

#### 3.3.7 Comunicación BLE

`task_ble` recibe los caracteres por interrupción en un *buffer* y procesa la línea completa al llegar el fin de línea (`\n`). El protocolo es de texto, con los comandos de la tabla 3.8.

<p align="center"><em>Tabla 3.8: Protocolo de comandos entre la app y el horno.</em></p>

| Comando | Ejemplo | Respuesta | Descripción |
| :--- | :--- | :--- | :--- |
| `STATUS` | `STATUS` | `ST:IDLE,T:22,SP:180,R:00:00` | Consulta el estado. |
| `SET:<temp>,<min>` | `SET:150,10` | `OK:SET` o `ERR:SET` | Fija temperatura y tiempo. |
| `START` | `START` | `OK:START`, `INFO:START` | Inicia o reanuda la cocción. |
| `PAUSE` | `PAUSE` | `OK:PAUSE` | Pausa la cocción. |
| `STOP` | `STOP` | `OK:STOP`, `ALARM:CANCELLED` | Parada inmediata. |
| `RUN:<n>` | `RUN:1` | `OK:RUN` | Ejecuta la receta guardada n (1 a 4). |
| `REC:<n>,<temp>,<min>[,<modo>]` | `REC:2,200,25,3` | `OK:REC` | Guarda una receta. Modo: 1 superior, 2 inferior, 4 convección (se suman). El modo se guarda y se muestra en el menú de recetas, pero la fuente de calor activa la siguen fijando los dip switches. |

Con DIP4 activo, el horno además envía la línea de estado cada 1 s y los avisos `ALARM:OVERTEMP`, `ALARM:OVER_SP`, `ALARM:SENSOR`, `INFO:PREHEAT_DONE` e `INFO:DONE`. Como la línea de estado supera los 20 bytes de un paquete BLE, la app la recibe partida y debe reconstruirla hasta el fin de línea.

Los comandos deben terminar en LF y las respuestas del horno terminan en CR+LF. Las respuestas de error son `ERR:CMD` (comando desconocido o mal escrito), `ERR:SET` (parámetros fuera de rango), `ERR:BLE_OFF` (DIP4 abierto) y `ERR:NO_HEAT_SOURCE` (sin resistencia elegida).

La recepción usa un *buffer* circular de 64 bytes que llena la interrupción de la UART, y la tarea arma líneas de hasta 32 caracteres. La transmisión usa una cola de 4 mensajes de hasta 48 bytes, para que un mensaje no pise a otro mientras se está enviando. A partir de lo observado en las pruebas (ver sección 4.1), se agregaron tres protecciones:

1. Si vuelve al horno uno de sus propios mensajes (`ST:`, `OK:`, `ERR:`, `INFO:`, `ALARM:`), se ignora.
2. Las líneas con caracteres no imprimibles se descartan sin responder.
3. Se responde como mucho un `ERR:CMD` por segundo (`BLE_ERR_MIN_PERIOD_MS`).

Además, se dejó un modo de diagnóstico del enlace (`BLE_TEST_ECHO`), que en lugar de interpretar comandos devuelve lo recibido y envía cada 1 s una línea `PING n rx=<bytes recibidos>`. Sirve para verificar el cableado y el enlace sin depender del intérprete de comandos.

#### 3.3.8 Fragmentos de código relevantes

En esta subsección se presentan tres fragmentos del código. Los números de la izquierda son los números de línea del archivo original.

El código 3.1 es el lazo del ejecutivo cíclico en `app.c`, que se mantuvo del TP3. Mientras haya *ticks* pendientes, recorre la lista de tareas (línea 174), ejecuta el *update* de cada una (línea 179) y mide su tiempo de ejecución con el contador de ciclos del núcleo (líneas 176 y 184). Con esa medición actualiza el mejor y el peor caso de cada tarea (BCET y WCET, líneas 186 a 194), que son los valores de la sección 4.5, y acumula el tiempo total de la vuelta (línea 196). Al terminar, si está habilitado el bajo consumo, el núcleo entra en modo *Sleep* con `WFI` hasta la próxima interrupción (línea 219).

```c
174          for (index = 0; TASK_QTY > index; index++)
175          {
176              cycle_counter_reset();
177  
178              /* Run task_x_update */
179              (*task_cfg_list[index].task_update)(task_cfg_list[index].parameters);
180  
181              /* Update variables */
182              task_dta_list[index].NOE++;
183  
184              task_dta_list[index].LET = cycle_counter_get_time_us();
185  
186              if (task_dta_list[index].BCET > task_dta_list[index].LET)
187              {
188                  task_dta_list[index].BCET = task_dta_list[index].LET;
189              }
190  
191              if (task_dta_list[index].WCET < task_dta_list[index].LET)
192              {
193                  task_dta_list[index].WCET = task_dta_list[index].LET;
194              }
195  
196              g_app_runtime_us += task_dta_list[index].LET;
197          }
...
215  #if (1 == APP_LOW_POWER)
216      /* Bajo consumo: sin ticks pendientes, el núcleo duerme hasta la próxima
217       * interrupción (SysTick cada 1 mS, UART, I2C). Desactivar para medir
218       * el consumo "sin bajo consumo" en la memoria final. */
219      HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
220  #endif
```

<p align="center"><em>Código 3.1: Lazo del ejecutivo cíclico con medición de tiempos y entrada al modo Sleep (app.c).</em></p>

El código 3.2 es el núcleo del control con histéresis de `task_control.c`. Con las resistencias encendidas, se apagan cuando la temperatura llega al objetivo + 3 °C (línea 126); apagadas, se encienden cuando baja al objetivo − 3 °C y hay al menos una resistencia elegida con los *dip switches* (línea 147). En las dos transiciones se recarga un contador (líneas 129 y 150) que impide volver a conmutar antes de 2 s.

```c
126              else if ((0 == p->tick) && (temp >= (sp + CTRL_HYST_C)))
127              {
128                  control_heaters(false, p->heat_mode);
129                  p->tick = CTRL_MIN_SWITCH_MS;
130                  p->state = ST_CTRL_HOLD;
131              }
...
147                  if ((0 == p->tick) && (temp <= (sp - CTRL_HYST_C)) && (HEAT_RESISTORS & p->heat_mode))
148                  {
149                      control_heaters(true, p->heat_mode);
150                      p->tick = CTRL_MIN_SWITCH_MS;
151                      p->state = ST_CTRL_HEATING;
152                  }
```

<p align="center"><em>Código 3.2: Control ON/OFF con histéresis y tiempo mínimo entre conmutaciones (task_control.c).</em></p>

El código 3.3 es la alarma relativa al objetivo de `task_system.c`, que se ejecuta en cada vuelta. El límite se calcula sumando el margen al objetivo (línea 685), igual que en la ecuación (3.3). Fuera del precalentamiento, la cocción y la pausa, la alarma no se vigila (líneas 687 a 692). Mientras la temperatura está por debajo del límite, la alarma queda armada y el contador en cero (líneas 694 a 699); si nunca estuvo por debajo, como al arrancar con el horno caliente, no se vigila (líneas 701 y 702). Solo si la temperatura se mantiene sobre el límite durante `SYS_OVER_SP_DELAY_MS` milisegundos seguidos, el sistema pasa a FALLA (líneas 704 a 708).

```c
682  static void sys_check_over_setpoint(task_system_dta_t *p)
683  {
684      int16_t temp = task_adc_get_temp_c();
685      int16_t limit = (int16_t)p->temp_set_c + SYS_OVER_SP_MARGIN_C;
686  
687      if ((ST_SYS_PREHEAT != p->state) && (ST_SYS_COOKING != p->state) &&
688          (ST_SYS_PAUSED != p->state))
689      {
690          p->tick_over_sp = 0;
691          return;
692      }
693  
694      if (temp < limit)
695      {
696          p->over_sp_armed = true;
697          p->tick_over_sp = 0;
698          return;
699      }
700  
701      if (!p->over_sp_armed)
702          return;
703  
704      if (SYS_OVER_SP_DELAY_MS > p->tick_over_sp)
705          p->tick_over_sp++;
706  
707      if (SYS_OVER_SP_DELAY_MS <= p->tick_over_sp)
708          sys_enter_fault(p, EV_SYS_OVER_SP);
709  }
```

<p align="center"><em>Código 3.3: Alarma de temperatura relativa al objetivo (task_system.c).</em></p>

#### 3.3.9 Pantallas del LCD

El LCD de 16×2 es la interfaz local del horno: en cada estado del *statechart*, `task_system` arma el texto de las dos filas y se lo pasa a `task_display`. La tabla 3.9 resume lo que se muestra en cada estado: en reposo y durante la cocción, la temperatura medida y la objetivo, el tiempo restante y la fuente de calor elegida; en los estados de configuración, el valor que se está editando; y en FALLA, la causa de la alarma. La bienvenida y las pantallas de cancelación y de falta de resistencia se muestran durante 2 s, y luego se vuelve al estado correspondiente.

<p align="center"><em>Tabla 3.9: Pantallas del LCD en cada estado. Los valores numéricos son de ejemplo. En el indicador de fuente de calor, S, I y V corresponden a la resistencia superior, la inferior y el ventilador; un guion indica que está apagado.</em></p>

| Estado | Fila 1 | Fila 2 |
| :--- | :--- | :--- |
| Bienvenida (al encender, 2 s) | `Horno Inteligent` | `TdSE - Grupo 02` |
| IDLE | `HORNO   ENT=Menu` | `T: 22C S-- BT` (temperatura, resistencias elegidas y BLE habilitado) |
| MENU | `Menu principal` | `> Coccion manual` o `> Recetas` |
| SET_TEMP | `Temp. objetivo` | `> 180 C` |
| SET_TIME | `Tiempo coccion` | `> 30 min` |
| SEL_RECIPE | `Receta 1/4` | `220C  15min S--` (temperatura, tiempo y modo guardados) |
| PREHEAT | `T: 22/180C SI-` (medida / objetivo y fuente de calor) | `Precalentando...` |
| COOKING | `T:180/180C SI-` | `Resta 29:59` |
| PAUSED | `PAUSA  ESC=Cancl` | `Resta 12:34 ENT` |
| Confirmación de STOP | `Cancelar coccion` | `ESC=Si ENTER=No` |
| DONE | `COCCION TERMINAD` | `ENTER p/ salir` |
| FAULT (falla de sensor) | `!!   FALLA    !!` | `SENSOR DE TEMP.` |
| FAULT (sobretemperatura absoluta) | `!!   FALLA    !!` | `SOBRETEMPERATURA` |
| FAULT (alarma relativa) | `!!   FALLA    !!` | `TEMP > OBJETIVO` |
| FAULT superada | `FALLA superada` | `ESC p/ reset` |
| Cancelación (2 s) | `COCCION` | `CANCELADA` |
| `START` sin resistencia elegida | `Sin resistencia` | `Active DIP 1 o 2` |

---

## Capítulo 4: Ensayos y resultados

### 4.1 Pruebas funcionales del hardware

Cada módulo se probó primero por separado en protoboard. Los resultados se presentan en la tabla 4.1.

<p align="center"><em>Tabla 4.1: Pruebas funcionales del hardware.</em></p>

| Ensayo | Procedimiento | Resultado | Estado |
| :--- | :--- | :--- | :---: |
| LCD | Pantalla de reposo y navegación del menú. | Al principio el LCD no mostraba nada aunque el *firmware* escribía bien la memoria del display (verificado con *Live Expressions*). Se encontró un problema de conexionado y se corrigió, ya que se lo estaba alimentando con menor tensión de la necesaria para el correcto funcionamiento del display. Además se ajustó el potenciómetro para el brillo exacto. | ✅ |
| Botones y dips | Lectura con antirrebote y eventos en *Live Expressions*; lectura directa del registro de entrada del puerto C (`GPIOC->IDR`, dirección `0x40011008`). | DIP1 (PC0) leía siempre activo aunque estuviera abierto. La causa era un puente de A5 a GND que se había usado para simular el dip antes de tenerlo; A5 es el mismo pin que PC0. Al quitarlo, los 4 dips leyeron correctamente. | ✅ |
| NTC | Lectura a temperatura ambiente y calentando el sensor con los dedos. | Se verificó una temperatura ambiente acorde (21°C) y un aumento en la misma al ser expuesta al calor humano. | ✅ |
| Potenciómetro y PWM | Variación del brillo de la luz interna. | Se verificó un correcto funcionamiento en protoboard. Esta función no se incluyó en el PCB final. | ✅ |
| *Buzzer* TMB12A03 | Patrones corto, repetitivo y continuo. | Conectado directamente a PB13, sonaron correctamente los tres patrones: pitido corto al confirmar o iniciar, intermitente al terminar la cocción y continuo en FALLA. | ✅ |
| LEDs de cargas y de estado | Encendido según el estado y la fuente de calor. | Funcionaron correctamente. | ✅ |
| HM-10 | Vinculación con Serial Bluetooth Terminal, recepción de la línea de estado y envío de comandos. | La placa transmitía bien (llegaban los `ST:` cada 1 s), pero los comandos no se ejecutaban. Había dos causas: la app no enviaba fin de línea y en el enlace aparecía un eco que generaba unas 20 respuestas `ERR:CMD` por segundo. Con el modo `BLE_TEST_ECHO` se verificó que a PC11 entraban caracteres que nadie había escrito, con el ritmo de los intervalos de conexión BLE (unos 45 ms), lo que ubicó el origen del lado Bluetooth y no en el cableado. Con LF en la app y las protecciones de la subsección 3.3.7, los comandos funcionaron. | ✅ |
| Alimentación compartida de 5 V | Conexión y desconexión del HM-10 con la placa encendida. | Al desconectar el VCC del módulo con la placa encendida, la caída en la línea de 5 V reiniciaba el LCD, que quedaba mostrando cuadrados hasta un *reset*. Se adoptó como procedimiento conectar y desconectar módulos con la placa apagada. | ✅ |
| PCB soldado: temperatura | Lectura de la NTC a temperatura ambiente y calentándola con los dedos. | La temperatura quedaba fija en unos 137 °C y no cambiaba al tocar la NTC. El divisor de la NTC estaba conectado a A0 (PA0) y el *firmware* lee la NTC en A1 (PA1), es decir, un pin sin nada conectado. Como el potenciómetro no está en el PCB, se resolvió en el *firmware* sin tocar la placa: en `board.h` se intercambiaron `ADC_CHANNEL_NTC` y `ADC_CHANNEL_POT`, de modo que la NTC se lee en el canal 0 (PA0). Con eso la lectura volvió a seguir la temperatura. | ✅ |
| PCB soldado: Bluetooth | Vinculación con Serial Bluetooth Terminal, recepción del estado y envío de comandos. | El módulo se vinculaba con el celular, pero no llegaba el estado ni se ejecutaban los comandos. En el PCB, TX y RX del HM-10 quedaban conectados con TX y RX de la USART3 sin cruzar. Se corrigió conectando el módulo con cables cruzados en lugar de enchufarlo directo en el conector J7: TXD del módulo a PC11 (RX de la USART3) y RXD a PC10 (TX). Con eso llegó el estado y se ejecutaron los comandos. | ✅ |
| PCB soldado: LEDs de las cargas | Encendido de los LEDs al iniciar una cocción con DIP1 o DIP2 activos. | No encendían, pero no por un problema propio: con la lectura fija de 137 °C, el control veía el horno siempre por encima del objetivo y nunca encendía las resistencias. Con la NTC corregida funcionaron. | ✅ |
| PCB soldado: resto de los módulos | Continuidad de las pistas antes de alimentar y repetición de los ensayos anteriores (LCD, botones, dips, LED RGB, *buzzer*). | Funcionaron correctamente. | ✅ |


### 4.2 Pruebas funcionales del firmware

Antes de contar con el *hardware* armado, la lógica se verificó con una simulación en PC (`test_pc/`). En ella se compilaron las tareas del *firmware* reemplazando las funciones de la HAL por versiones simuladas (ADC, UART, Flash y GPIO), y se ejecutaron escenarios automáticos. Los resultados se presentan en la tabla 4.2.

<p align="center"><em>Tabla 4.2: Escenarios verificados en la simulación en PC.</em></p>

| Escenario | Qué se verificó | Estado |
| :--- | :--- | :---: |
| Caso de uso 1 | Menú local, inicio con ENTER, precalentamiento, cocción y fin. | ✅ |
| Caso de uso 2 | Comandos `SET`, `START` y envío periódico de estado por BLE. | ✅ |
| Caso de uso 3 | STOP desde la app y desde B1. | ✅ |
| Histéresis | Encendido y apagado de las cargas alrededor del objetivo. | ✅ |
| Pausa y reanudación | El tiempo se detiene y se reanuda correctamente. | ✅ |
| ESC en dos pasos | Confirmación, cancelación con ENTER y vencimiento de 5 s. | ✅ |
| Sobretemperatura absoluta y sensor | Paso a FAULT en reposo y en cocción, liberación con histéresis de 30 °C y salida solo con ESC. | ✅ |
| Alarma relativa | Disparo a objetivo + margen sostenido 3 s; un pico de 2 s no dispara; liberación con histéresis; reactivación si vuelve a subir antes del ESC. | ✅ |
| Arranque con el horno caliente | Iniciar una receta con la temperatura por encima del límite relativo no da falsa alarma; una vez en rango, sí se vigila. | ✅ |
| Prioridad de alarmas | La absoluta reemplaza a la relativa. | ✅ |
| Robustez BLE | Los ecos de los propios mensajes y el ruido se ignoran sin responder. | ✅ |
| Recetas y persistencia | Guardado en Flash simulada y recuperación al reiniciar. | ✅ |

La simulación se compiló con los *sanitizers* de direcciones y de comportamiento indefinido de GCC. Los límites, márgenes y tiempos se toman de las mismas constantes del *firmware*, por lo que se corrió con los valores definitivos y con los de las pruebas de funcionamiento (tabla 3.6). En los dos casos pasaron las 54 verificaciones, sin errores de acceso a memoria. Para correrla: `sh tdse-tf_horno/test_pc/run.sh`.

Durante la prueba en la placa se encontró un error que la simulación no detectó: al arrancar, `task_system` pedía encender el LED de reposo antes de que se inicializara `task_actuator`, y la inicialización de esta última borraba ese pedido. El LED de reposo recién se encendía después de la primera cocción. Se corrigió quitando de `task_actuator_init()` el reinicio del evento pendiente, ya que las variables arrancan en cero de todos modos. El caso se verificó leyendo el registro de salida del puerto C (`GPIOC->ODR`, dirección `0x4001100C`) en *Live Expressions*: el bit 8 (PC8, LED de reposo) pasó a valer 1 al arrancar.

Las pruebas del enlace BLE mostraron otros dos problemas del *firmware*:

- Cuando se encolaban varios mensajes seguidos, uno podía pisar al que se estaba transmitiendo y llegaban líneas con el comienzo roto. Se resolvió con la cola de transmisión descripta en la subsección 3.3.7.
- El horno respondía `ERR:CMD` a cada línea con ruido o a cada eco de sus propios mensajes, lo que amplificaba el problema. Se agregaron las tres protecciones de esa misma subsección.

Durante esta etapa también se encontró que, al copiar a mano fragmentos de archivos nuevos sobre los viejos, quedaban versiones mezcladas en la placa. Para detectarlo se agregó al modo de diagnóstico un contador (`task_ble_dta.ping`) que solo existe en la versión nueva: si *Live Expressions* no lo encontraba, la placa tenía grabado el *firmware* anterior.

### 4.3 Pruebas de integración

La prueba de integración consistió en recorrer los tres casos de uso con todos los periféricos conectados. Se hizo primero en protoboard y luego sobre el PCB soldado, una vez corregidas las conexiones de la NTC y del HM-10; en los dos casos con resultado exitoso. Los resultados se presentan en la tabla 4.3.

<p align="center"><em>Tabla 4.3: Pruebas de integración.</em></p>

| Prueba | Protoboard | PCB soldado |
| :--- | :---: | :---: |
| Cocción manual completa desde el panel (caso de uso 1) | ✅ | ✅ |
| Cocción desde la app con `SET` y `START` (caso de uso 2) | ✅ | ✅ |
| Guardado de una receta con `REC`, *reset* de la placa y ejecución con `RUN` | ✅ | ✅ |
| Pausa y reanudación desde el panel y desde la app | ✅ | ✅ |
| STOP desde B1, desde la app y con ESC en dos pasos (caso de uso 3) | ✅ | ✅ |
| Cambio de la fuente de calor con los dips durante la cocción | ✅ | ✅ |
| Falla de sensor (NTC desconectada), alerta en LCD y app, y salida de FAULT | ✅ | ✅ |
| Sobretemperatura simulada con el potenciómetro (`ADC_SIMULATE_TEMP_WITH_POT`) | ✅ | No aplica (el PCB no tiene potenciómetro) |
| Alarma relativa, con los valores de prueba (margen de 3 °C): objetivo apenas por encima de la temperatura ambiente (por ejemplo, `SET:25,5`), `START` y NTC calentada por encima del objetivo + 3 °C durante 3 s | ✅ | ✅ |
| Señalización con el *buzzer* en confirmación, fin de cocción y FALLA | ✅ | ✅ |
| `START` sin resistencia elegida (respuesta `ERR:NO_HEAT_SOURCE`) | ✅ | ✅ |
| Recuperación de la configuración tras un reinicio | ✅ | ✅ |

En protoboard, todas las pruebas se hicieron con el sistema completo conectado y comandado desde el panel y desde Serial Bluetooth Terminal. Para recorrer los ciclos en poco tiempo se usaron los valores de prueba de la tabla 3.6. Con `SET:30,1` y luego `START`, el horno pasó a precalentamiento; al calentar la NTC con los dedos alcanzó el objetivo, pasó a cocción y terminó al minuto. La secuencia de comandos usada para verificar el enlace fue `STATUS`, `SET:30,1`, `START`, `PAUSE`, `START` y `STOP`, controlando en cada paso la respuesta en la app, el LCD y los LEDs.

La alarma relativa solo se arma cuando la temperatura estuvo al menos una vez por debajo del límite (subsección 3.3.5). En la primera prueba sobre el PCB se eligió un objetivo de 15 °C, por debajo de la temperatura ambiente, y la alarma no cortó aunque la NTC llegó a 30 °C: el comportamiento era el esperado, pero el caso de prueba no servía. Se repitió con un objetivo apenas por encima de la temperatura ambiente, de modo que la NTC arrancara por debajo del límite, y la alarma cortó correctamente.

El video del funcionamiento, grabado sobre el PCB soldado, está disponible en [completar: link al video sobre el PCB].


### 4.4 Console y Build Analyzer

La ocupación de memoria de la versión definitiva se obtuvo de la salida de `arm-none-eabi-size` en la consola de compilación de STM32CubeIDE (código 4.1) y del *Build Analyzer* (figura 4.1). La compilación terminó sin errores ni advertencias.

```
arm-none-eabi-size  tdse-tf_horno.elf
   text    data     bss     dec     hex filename
  44812     200    3384   48396    bd0c tdse-tf_horno.elf
Build Finished. 0 errors, 0 warnings.
```

<p align="center"><em>Código 4.1: Salida de la consola de compilación (configuración Debug).</em></p>

El tamaño de cada sección se presenta en la tabla 4.4.

<p align="center"><em>Tabla 4.4: Tamaño por sección.</em></p>

| Sección | Contenido | Tamaño [bytes] |
| :--- | :--- | :---: |
| `.text` | Código y constantes (en Flash) | 44812 |
| `.data` | Variables inicializadas (copia en Flash y en RAM) | 200 |
| `.bss` | Variables sin inicializar, más la pila y el *heap* mínimos reservados por el *linker script* (1536 bytes) | 3384 |

La Flash ocupada es la suma de `.text` y `.data`, y la RAM ocupada, la de `.data` y `.bss`. Los porcentajes de la tabla 4.5 se calcularon sobre las regiones definidas en el *linker script*, donde la Flash es de 127 KB porque la última página se reservó para las recetas (subsección 3.3.6).

<p align="center"><em>Tabla 4.5: Ocupación por región.</em></p>

| Región | Usado [bytes] | Total [bytes] | Uso [%] |
| :--- | :---: | :---: | :---: |
| FLASH | 45012 | 130048 (127 KB) | 34,6 |
| RAM | 3584 | 20480 (20 KB) | 17,5 |

Quedan libres alrededor del 65 % de la Flash y del 82 % de la RAM, por lo que hay lugar para las mejoras de la sección 5.3. La compilación medida es la de depuración (Debug); una compilación optimizada (Release) ocuparía menos Flash.

<p align="center">
<img width="80%" alt="build_analyzer" src="imagenes/memoria/build_analyzer.png" />
</p>

<p align="center"><em>Figura 4.1: Captura del Build Analyzer de la versión definitiva. [completar: captura]</em></p>

### 4.5 Medición y análisis de WCET por tarea

El tiempo de ejecución de cada tarea se midió con el contador de ciclos del núcleo (DWT), como en los trabajos prácticos. En cada vuelta, `app_update()` guarda para cada tarea, en el arreglo `task_dta_list[]`, la cantidad de ejecuciones (NOE), el tiempo de la última (LET), el mejor caso (BCET, *Best Case Execution Time*) y el peor caso observado (WCET, *Worst Case Execution Time*), todos en µs. Los valores se leyeron con *Live Expressions* sobre el PCB, después de unos 78 minutos de funcionamiento (NOE ≈ 4,68 millones de ejecuciones por tarea). Durante ese tiempo se ejercitaron los caminos más pesados: navegación del menú, redibujado del LCD, comandos BLE, guardado de recetas y paso a FAULT [confirmar]. Los resultados se presentan en la tabla 4.6.

<p align="center"><em>Tabla 4.6: Tiempos de ejecución medidos por tarea sobre el PCB.</em></p>

| Índice | Tarea | BCET [µs] | WCET [µs] | Período [ms] | Condición del peor caso |
| :---: | :--- | :---: | :---: | :---: | :--- |
| 0 | `task_sensor` | 23 | 35 | 1 | Antirrebote de los cuatro botones y los cuatro dips; el peor caso, al generar eventos. |
| 1 | `task_adc` | 2 | 81 | 1 | Fin de conversión de la NTC: promedio y cálculo de la temperatura con la ecuación (3.2), con `logf()` emulado por *software* (el Cortex-M3 no tiene FPU). |
| 2 | `task_ble` | 2 | 172 | 1 | Interpretación de una línea recibida y armado de la línea de estado con `snprintf()`. |
| 3 | `task_system` | 4 | 215 | 1 | Cambio de estado con armado de los textos del LCD con `snprintf()`. |
| 4 | `task_control` | 3 | 13 | 1 | Decisión de encendido o apagado de las cargas. |
| 5 | `task_eeprom` | 2 | 22779 | 1 | Grabación en Flash: borrado de página y programación (bloqueante, ver subsección 3.3.6). |
| 6 | `task_actuator` | 14 | 26 | 1 | Actualización de los LEDs y del *buzzer*. |
| 7 | `task_pwm` | 1 | 12 | 1 | Actualización del ciclo de trabajo. |
| 8 | `task_display` | 2 | 89 | 1 | Escritura de caracteres en el LCD. |
| | **Total sin grabación en Flash** | | **645** | | Suma de los WCET, tomando 2 µs para `task_eeprom` cuando no graba. |
| | **Total con grabación en Flash** | | **23422** | | Suma de todos los WCET medidos. |

`task_eeprom` es la única tarea cuyo peor caso supera el período de 1 ms: corresponde a la grabación de la Flash descripta en la subsección 3.3.6. Sin contar esa grabación, la tarea más pesada es `task_system`, con 215 µs.

En una vuelta típica la suma de los últimos tiempos medidos (LET) fue de 57 µs, es decir, que la CPU trabaja menos del 6 % de cada milisegundo y el resto del tiempo duerme (sección 4.8).



### 4.6 Cálculo del factor de uso de CPU

El factor de uso de la CPU se calculó con la ecuación (4.1), donde $C_i$ es el WCET de la tarea $i$ y $T_i$ su período:

$$U = \sum_{i=1}^{n} \frac{C_i}{T_i} \qquad (4.1)$$

Como todas las tareas se ejecutan en cada vuelta de 1 ms, la ecuación se reduce a la suma de los WCET dividida por 1000 µs. Con los valores de la tabla 4.6, sin contar la grabación en Flash, la suma de los WCET es de 645 µs y se obtuvo el valor de la ecuación (4.2):

$$U = \frac{645}{1000} \approx 0{,}65 \qquad (4.2)$$

Este valor es conservador, porque los peores casos de las distintas tareas no ocurren en la misma vuelta: por ejemplo, `task_ble` interpreta un comando en una vuelta y `task_system` cambia de estado en la siguiente. Aun así, la restricción de que una vuelta del *super-loop* dure menos de 1 ms se cumple con un margen de unos 355 µs.

La excepción es la vuelta en la que se graba la Flash, que dura unos 23,4 ms (U ≈ 23,4 en esa vuelta). Como el núcleo queda detenido, durante ese tiempo tampoco se atienden interrupciones: los *ticks* del *SysTick* que vencen mientras tanto quedan como uno solo pendiente, por lo que la base de tiempo se atrasa unos 22 ms en cada grabación, y un carácter que llegue por la UART en ese intervalo puede perderse. Como la grabación ocurre pocas veces y nunca en forma periódica, el efecto es despreciable para tiempos de cocción de minutos, pero es la razón por la que el requisito 9.2 quedó con limitaciones (tabla 4.8). La solución se plantea en la sección 5.3.

### 4.7 Medición y análisis de consumo

El consumo se midió con un multímetro en serie: la corriente del microcontrolador en el puente JP6 (IDD) de la Nucleo y la corriente total en la línea de 5 V. Se midió sin y con el modo de bajo consumo (`APP_LOW_POWER`). Como no se contó con un osciloscopio, la fracción de tiempo en que la CPU está activa se estimó con los tiempos de ejecución leídos con *Live Expressions* (sección 4.5). Los resultados se presentan en la tabla 4.7.

<p align="center"><em>Tabla 4.7: Consumo medido.</em></p>

| Condición | I (3,3 V) sin bajo consumo [mA] | I (3,3 V) con bajo consumo [mA] | I (5 V) sin bajo consumo [mA] | I (5 V) con bajo consumo [mA] |
| :--- | :---: | :---: | :---: | :---: |
| Reposo (IDLE) | pendiente | pendiente | pendiente | pendiente |
| Cocción, todas las cargas encendidas | pendiente | pendiente | pendiente | pendiente |
| BLE conectado transmitiendo | pendiente | pendiente | pendiente | pendiente |
| FAULT (*buzzer* y LEDs titilando) | pendiente | pendiente | pendiente | pendiente |

### 4.8 Gestión de bajo consumo

Se implementó el modo *Sleep* del Cortex-M3: al terminar cada vuelta del *super-loop*, el núcleo ejecuta `WFI` y queda detenido hasta la próxima interrupción (el *SysTick* de 1 ms, la UART o el ADC). Los periféricos siguen funcionando, por lo que el comportamiento del sistema no cambia. No se usaron los modos *Stop* o *Standby* porque el horno debe responder a los botones, a la app y al control de temperatura en todo momento.

Según las mediciones de la sección 4.5, en una vuelta típica las tareas trabajan unos 57 µs, por lo que el núcleo pasa más del 94 % de cada milisegundo detenido en `WFI`. [completar con la diferencia de consumo medida en la sección 4.7]

### 4.9 Cumplimiento de requisitos

El estado final de cada requisito se presenta en la tabla 4.8, junto con el estado que tenía en el informe de avance del 20/11/2026, para mostrar la evolución. La referencia de colores está en la tabla 4.9.

<p align="center"><em>Tabla 4.8: Cumplimiento de requisitos.</em></p>

| ID | Requisito (resumido) | Avance (20/11) | Estado final | Observaciones |
| :---: | :--- | :---: | :---: | :--- |
| 1.1 | Medición periódica de temperatura con NTC por ADC | 🟢 | 🟢 | |
| 1.2 | Potenciómetro para la luz interna | 🟡 | 🟡 | Implementado y probado en protoboard; no se incluyó en el PCB final (ver tabla 2.2). |
| 2.1 | LCD con menú navegable | 🟢 | 🟢 | |
| 2.2 | Pantalla de bienvenida y reposo | 🟢 | 🟢 | |
| 2.3 | Temperatura actual y objetivo en el LCD | 🟢 | 🟢 | |
| 2.4 | Tiempo restante en el LCD | 🟡 | 🟢 | |
| 2.5 | Alerta de falla en el LCD | 🟡 | 🟢 | |
| 3.1 | Botones ENTER, NEXT y ESC | 🟢 | 🟢 | Más B1 como STOP. |
| 3.2 | Antirrebote por software | 🟢 | 🟢 | |
| 3.3 | Dip switches para la fuente de calor | 🟢 | 🟢 | |
| 4.1 a 4.3 | LEDs IDLE, HEATING y SETPOINT OK | 🟢 | 🟢 | Unificados en un LED RGB. |
| 4.4 | Titileo de LEDs ante falla | 🟡 | 🟢 | |
| 5.1 | Resistencias con relés/MOSFETs | 🔴 | 🔴 | Reemplazadas por LEDs (ver subsección 3.2.5). |
| 5.2 | Luz interna por PWM | 🟡 | 🟡 | Implementado y probado en protoboard; no se incluyó en el PCB final. |
| 6.1 | Melodía al confirmar o iniciar | 🟡 | 🟢 | |
| 6.2 | Patrón repetitivo al terminar | 🟢 | 🟢 | |
| 6.3 | Tono continuo ante falla | 🟡 | 🟢 | |
| 7.1 | Comunicación con HM-10 | 🟢 | 🟢 | |
| 7.2 | Envío periódico de temperatura y tiempo | 🟢 | 🟢 | |
| 7.3 | Inicio, pausa y STOP desde la app | 🟡 | 🟢 | |
| 7.4 | Recetas desde la app | 🟡 | 🟢 | `REC` y `RUN`. |
| 7.5 | Avisos de alarma y cancelación a la app | 🟢 | 🟢 | |
| 8.1 | Recetas en memoria no volátil | 🟢 | 🟢 | Flash interna. |
| 8.2 | Recuperación de la configuración al iniciar | 🟢 | 🟢 | |
| 9.1 | *Bare metal*, *super-loop* | 🟢 | 🟢 | |
| 9.2 | *Tick* de 1 ms, tareas no bloqueantes | 🟢 | 🟡 | Salvo la grabación de la Flash, que bloquea unos 23 ms (ver secciones 4.5 y 4.6). |
| 9.3 | Máquinas de estado | 🟢 | 🟢 | |

<p align="center"><em>Tabla 4.9: Referencia de estados.</em></p>

| Estado | Significado |
| :---: | :--- |
| 🟢 | Implementado y verificado. |
| 🟡 | Implementado con limitaciones (en la columna de avance: en proceso de implementación). |
| 🔴 | No implementado; se reemplazó por otra solución (se aclara en observaciones). |

### 4.10 Comparación con sistemas similares

La comparación del trabajo con los productos de la sección 1.3 se presenta en la tabla 4.10.

<p align="center"><em>Tabla 4.10: Comparación del prototipo con productos comerciales.</em></p>

| Característica | Hornos *smart* (Yelmo / Smartlife) | Inkbird ITC | Xiaomi Smart Oven | Este trabajo |
| :--- | :---: | :---: | :---: | :---: |
| Medición de temperatura en tiempo real | Sí | Sí | Sí | Sí |
| Selección de fuente de calor | Sí | No | Sí | Sí (dip switches) |
| Recetas guardadas en el equipo | Sí | No | No (nube) | Sí (Flash) |
| Funciona sin internet | Sí | Sí | No | Sí |
| Comando desde el celular | Sí (app genérica) | Sí | Sí | Sí (BLE, protocolo abierto) |
| Parada de emergencia remota | Si | No | Sí | Sí |
| *Firmware* abierto | No | No | No | Sí |
| Costo aproximado | [completar] | [completar] | [completar] | [completar] |

### 4.11 Documentación del desarrollo realizado

<p align="center"><em>Tabla 4.11: Documentación del trabajo.</em></p>

| Documento | Ubicación |
| :--- | :--- |
| Bitácora de entregas | [README.md](README.md) |
| Propuesta, requisitos y casos de uso | [PROPUESTA.md](PROPUESTA.md) |
| Informe de avance | [Informe_de_Avance.md](Informe_de_Avance.md)|
| Memoria técnica (este documento) | [Memoria_Video_Codigo.md](Memoria_Video_Codigo.md) |
| Proyecto de STM32CubeIDE (*firmware*) | [`tdse-tf_horno/`](tdse-tf_horno), con su propio [README](tdse-tf_horno/README.md) |
| Simulación en PC | [`tdse-tf_horno/test_pc/`](tdse-tf_horno/test_pc) |
| Esquema eléctrico | `imagenes/memoria/esquema_electrico.png` |
| Diseño del PCB (imágenes) | `imagenes/memoria/pcb_kicad_*.jpeg` |
| Fuentes de las figuras 3.6 y 3.7 (Graphviz) | `imagenes/memoria/fuentes/` |
| Proyecto de KiCad (esquemático y PCB) | [`hardware/kicad/Placa`](hardware/kicad/Placa) |
| Video del funcionamiento sobre el PCB | [completar: link al video] |

---

## Capítulo 5: Conclusiones

### 5.1 Resultados obtenidos

- Se logró crear un MVP de la idea inicial, creando un controlador de horno completo sobre la NUCLEO-F103RB, con menú local, control remoto por BLE, recetas en Flash y modo de falla seguro.
- El *firmware* respetó la arquitectura de la materia: *bare metal*, ejecutivo cíclico con *tick* de 1 ms, tareas no bloqueantes comunicadas por eventos y máquinas de estado.
- Se reutilizó y amplió el código de los TP3 y TP4, lo que redujo el tiempo de desarrollo y los errores.
- La simulación en PC permitió validar la lógica antes de tener el *hardware* armado.
- Se diseñó en KiCad un PCB propio para el prototipo final, que reemplaza el cableado de prueba. Se fabricó, se soldó y el sistema completo funcionó sobre él.
- Sobre el PCB, el *firmware* ocupa el 34,6 % de la Flash y el 17,5 % de la RAM, y el factor de uso de la CPU es de 0,65 en el peor caso sin contar la grabación de la Flash, la única operación que supera el *tick* de 1 ms.
- [completar: consumo con y sin bajo consumo]

### 5.2 Lecciones aprendidas

- Calcular el presupuesto de corriente antes de elegir los actuadores: los relés se descartaron recién en el armado.
- Planificar la asignación de pines de todos los periféricos juntos, porque reunir proyectos distintos genera conflictos (PA6, PB10, PB6).
- Elegir los componentes de acondicionamiento para el rango de trabajo y no para la temperatura ambiente, como pasó con la resistencia del divisor de la NTC.
- El orden de inicialización de las tareas importa cuando una tarea le envía eventos a otra durante su propio *init*.
- Verificar con el depurador (*Live Expressions*) si un problema es de *firmware* o de *hardware* antes de cambiar código, como en el caso del LCD. Leer directamente los registros de los puertos (IDR y ODR) resultó la forma más rápida de saber qué ve el micro en cada pin.
- Retirar los puentes provisorios usados para simular componentes antes de conectar los definitivos.
- En un enlace serie, no responder a cualquier línea recibida: un eco o ruido puede convertir cada respuesta en una nueva entrada y saturar el enlace.
- Contar con un modo de diagnóstico simple (eco y contador de bytes) ayuda a separar problemas de cableado de problemas del protocolo.
- Reemplazar archivos completos y no fragmentos al actualizar el *firmware*, y tener una forma de confirmar qué versión está grabada en la placa.
- No conectar ni desconectar módulos con la placa alimentada cuando comparten la línea de 5 V con otros periféricos.
- Gestionar los tiempos requeridos para cada paso del proyecto.
- Probar componentes antes de conectar al circuito principal (compramos un buzzer que vino fallado, debimos revisar todo el código y finalmente era el periférico que no funcionaba).
- Tomar nota del conexionado y registrarlo de manera prolija para que sea reproducible entre pruebas.
- Antes de fabricar un PCB, comparar su lista de conexiones con la asignación de pines del *firmware* y con el *pinout* de la placa de desarrollo. Esa revisión encontró tres errores antes de fabricar, pero dos (la NTC y el cruce TX/RX del HM-10) recién aparecieron con la placa armada.
- Diseñar los casos de prueba teniendo en cuenta las condiciones de cada función: la alarma relativa no se podía probar con un objetivo por debajo de la temperatura ambiente.


### 5.3 Próximos pasos
Si realmente se fuera a implementar un prototipo real para salir al mercado, se debería:
- Diseñar una segunda versión del PCB que integre el microcontrolador, para no depender de la placa Nucleo.
- Agregar una etapa de potencia real: relés o SSR (*Solid State Relay*) con *driver* y alimentación propios, aislados del micro.
- Ajustar el margen de la alarma relativa según la inercia térmica medida en un horno real.
- Reemplazar la NTC por una termocupla tipo K con MAX6675 por SPI, para superar los 250 °C.
- Desarrollar una app propia (por ejemplo, en MIT App Inventor) con interfaz gráfica.
- Implementar recetas por etapas (distinta temperatura y fuente de calor en cada tramo).
- Evitar el bloqueo de la grabación en Flash: ejecutar desde RAM la rutina de grabación y las interrupciones (con la tabla de vectores en RAM), para no perder *ticks* ni caracteres de la UART, o usar una EEPROM externa manejada por interrupción.

---

## Capítulo 6: Uso de herramientas de IA

Durante el trabajo se usó Claude (Anthropic) como asistente. Todo lo generado se revisó, compiló y probó en la placa por el grupo, y varias decisiones (Flash interna, LEDs en lugar de relés, ESC en dos pasos, eliminación del cuarto botón) las tomó el grupo y se le indicaron a la herramienta. Los usos principales y comunes a todos los estudiantes fueron:

- Redacción y revisión de los documentos de entrega: borrador del Informe de Avance a partir de la propuesta y esqueleto de esta memoria.
- Generación del proyecto base de *firmware*, uniendo la arquitectura del TP3 con el ADC y el PWM del TP4 y agregando las tareas nuevas, siguiendo el estilo de código de la materia.
- Simulación en PC de la lógica del *firmware* con funciones de la HAL simuladas.
- Asignación de pines sin conflictos y esquema de conexiones de la placa.
- Diagnóstico durante las pruebas en protoboard: interpretación de valores de *Live Expressions* y de los registros de los puertos, error de inicialización de `task_actuator`, fallas del LCD, el dip con el puente olvidado y el eco del enlace BLE (con el modo de diagnóstico `BLE_TEST_ECHO` y las protecciones agregadas a `task_ble`).
- Explicación del funcionamiento del HM-10 (BLE, servicio `FFE0`, paquetes de 20 bytes) y elección de la app de prueba.

| Integrante | Uso de IA |
| :--- | :--- |
| Del Cioppo, Matías | Se utilizó Gemini para investigar modelos exactos comparables con el prototipo a desarrollar. Además de asistencia con la creación del diagrama de bloques realizado en python con graphviz. Finalmente se usó para determinar que tipo de buzzer y sensor térmico convenían comprar para la aplicación pensada (además de la consulta a los docentes del curso).|
| Ferrua, Luciano Andrés | Por el momento, nada extra a los usos comunes del grupo. |
| Franco, Lautaro Ignacio | Diseño e implementación de la alarma de temperatura relativa al objetivo, y su verificación en la simulación. Revisión del diseño del PCB contra la asignación de pines del *firmware*, y diagnóstico de las fallas de la primera prueba sobre el PCB (NTC, HM-10 y LEDs de las cargas). |

Todos los usos descriptos previamente fueron revisados y corregidos manualmente por los estudiantes para garantizar que el trabajo final cumpla con los requisitos de la materia.

---

## Capítulo 7: Bibliografía y referencias

[1] STMicroelectronics, *NUCLEO-F103RB - STM32 Nucleo-64 development board with STM32F103RB MCU*. [Online]. Available: https://www.st.com/en/evaluation-tools/nucleo-f103rb.html

[2] STMicroelectronics, *STM32F103x8, STM32F103xB Datasheet*, DS5319. [Online]. Available: https://www.st.com/resource/en/datasheet/stm32f103rb.pdf

[3] STMicroelectronics, *STM32 Nucleo-64 boards (MB1136) User manual*, UM1724. [Online]. Available: https://www.st.com/resource/en/user_manual/um1724-stm32-nucleo64-boards-mb1136-stmicroelectronics.pdf

[4] Hitachi, *HD44780U (LCD-II) Dot Matrix Liquid Crystal Display Controller/Driver*. 

[5] Transfer Multisort Elektronik. (s. f.). NTCM-100K-B3950: NTC thermistor datasheet [Hoja de datos]. TME. https://www.tme.eu/Document/f9d2f5e38227fc1c7d979e546ff51768/NTCM-100K-B3950.pdf

[6] Jinan Huamao Technology, *HM Bluetooth module datasheet (HM-10)*.

[7] K. Morich, *Serial Bluetooth Terminal* (aplicación para Android). [Online]. Available: https://play.google.com/store/apps/details?id=de.kai_morich.serial_bluetooth_terminal

[8] MIT, *MIT App Inventor*. [Online]. Available: https://appinventor.mit.edu

[9] A. Lutenberg, P. Gomez y E. Pernia, *A Beginner's Guide to Designing Embedded System Applications on Arm Cortex-M Microcontrollers*. Arm Education Media, 2022. [Online]. Available: https://www.arm.com/resources/education/books/designing-embedded-systems

[10] STMicroelectronics, *STM32F10xxx Reference Manual*, RM0008. [Online]. Available: https://www.st.com/resource/en/reference_manual/rm0008-stm32f101xx-stm32f102xx-stm32f103xx-stm32f105xx-and-stm32f107xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf

[11] J. M. Cruz, A. Lutenberg et al., material de clase de TA134 Taller de Sistemas Embebidos, FIUBA, 2026 (Microcontroladores, Máquina de Estados, GPIO, Interrupts, Timers, ADC y PWM).

[12] FIUBA - TA134, guías de los trabajos prácticos TP2, TP3 y TP4 (2026).

[13] Jiangsu Huaneng Electronics, *TMB12A03 Product Specification*. [Online]. Available: https://www.lcsc.com/datasheet/lcsc_datasheet_Jiangsu-Huaneng-Elec-TMB12A03_C96222.pdf