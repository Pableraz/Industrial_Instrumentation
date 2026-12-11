# Proyecto Final: Sistema de Control Multivariable de Procesos (ESP32-S3)

> **Universidad Politécnica de Sinaloa (UPSIN)** · Ingeniería Mecatrónica  
> **Asignatura:** Instrumentación Industrial  
> **Docente:** M.C. Ismael Millán Páez  
> **Controlador:** ESP32-S3-N16R8 CAM | **HMI Local:** TFT 3.5" ST7796S (LovyanGFX) + Encoder Rotativo KY-040

---

## 📖 Resumen Ejecutivo y Objetivo

Este proyecto documenta el diseño electrónico, el acondicionamiento de señales, la arquitectura de control en tiempo real y la depuración experimental de un **banco de pruebas hidrotérmico multivariable** basado en el microcontrolador **ESP32-S3-N16R8 CAM**.

El prototipo integra la adquisición simultánea de cuatro variables industriales fundamentales (**temperatura, presión, caudal y nivel**) junto con el accionamiento aislado de:
- Resistencia de inmersión de **110 V AC** (vía **SSR-40DA** + driver NPN **TIP41C**).
- Bomba centrífuga de **12 V DC** (vía módulo de relés optoacoplado **HW-383**).
- Electroválvula solenoide de **12 V DC** (vía módulo de relés optoacoplado **HW-383**).
- Indicador acústico piezoeléctrico (**Buzzer**).

### Alcance Operativo
1. **Arranque seguro:** Al energizarse el banco, todas las salidas de potencia se inicializan explícitamente en estado apagado (`OFF`).
2. **Ciclo Automático con Histéresis ($35\,^\circ\text{C} - 40\,^\circ\text{C}$):**
   - **Etapa de calentamiento:** La resistencia de inmersión calienta el fluido mientras la bomba y la electroválvula permanecen apagadas.
   - **Transición $> 40.0\,^\circ\text{C}$:** Se apaga la resistencia (`SSR = OFF`) y se activan simultáneamente la bomba y la electroválvula para recircular y enfriar el fluido.
   - **Transición $< 35.0\,^\circ\text{C}$:** Se apagan la bomba y la electroválvula y vuelve a encenderse la resistencia, repitiendo el ciclo indefinidamente.
3. **Modo Manual Directo:** Desde el menú rotativo en la HMI, el usuario puede conmutar de forma individual la resistencia SSR, la bomba, la electroválvula y el buzzer.
4. **Alerta Acústica No Bloqueante:** Ante cada cambio de estado de los actuadores, el buzzer emite **3 pitidos rápidos** (`55 ms ON / 55 ms OFF`) temporizados por `millis()`.

---

## 🧰 Selección de Sensores, Actuadores y Presupuesto

Todos los transductores cuya salida opera a $5\text{ V}$ fueron acondicionados mediante divisores resistivos de precisión ($1\text{ k}\Omega / 2\text{ k}\Omega$) para proteger las entradas de $3.3\text{ V}$ del módulo ESP32-S3-WROOM-1.

| Variable / Función | Dispositivo Seleccionado | Rango y Precisión | Tipo de Señal y Acondicionamiento | Costo Aprox. (MXN) |
| :--- | :--- | :--- | :--- | :---: |
| **Temperatura** | Sonda sumergible **DS18B20** (`GPIO 2`) | $-55\,^\circ\text{C}$ a $+125\,^\circ\text{C}$ ($\pm 0.5\,^\circ\text{C}$ de $-10\,^\circ\text{C}$ a $+85\,^\circ\text{C}$) | Digital serial 1-Wire (11 bits) con resistencia pull-up externa de $4.7\text{ k}\Omega$ a $3.3\text{ V}$. | \$65.00 |
| **Presión en Línea** | Transductor piezorresistivo G1/4 (`GPIO 1`) | $0$ a $5\text{ bar}$ ($0$ a $0.5\text{ MPa}$), linealidad $\pm 1.0\%\text{ FS}$ | Analógica $0.5\text{ V} - 4.5\text{ V DC}$ reducida con divisor $1\text{ k}\Omega / 2\text{ k}\Omega$ a $0.33\text{ V} - 3.00\text{ V}$ (`ADC1_CH0`, 12 bits, atenuación $11\text{ dB}$). | \$280.00 |
| **Flujo / Caudal** | Sensor de turbina efecto Hall **YF-S201** (`GPIO 5`) | $1$ a $30\text{ L/min}$ ($\pm 3\%$ lectura), factor $k = 7.5\text{ Hz/(L/min)}$ | Tren de pulsos rectangulares $5\text{ V}$ acondicionado con divisor $1\text{ k}\Omega / 2\text{ k}\Omega$ hacia interrupción externa por flanco `RISING`. | \$110.00 |
| **Nivel de Tanque** | Sensor ultrasónico **HC-SR04** (`GPIO 6 / GPIO 7`) | $2\text{ cm}$ a $400\text{ cm}$ (resolución $\sim 0.3\text{ cm}$; rango útil $5 - 25\text{ cm}$) | Disparo digital `TRIG` ($10\,\mu\text{s}$) y pulso `ECHO` de $5\text{ V}$ reducido mediante divisor $1\text{ k}\Omega / 2\text{ k}\Omega$ a $3.3\text{ V}$. | \$45.00 |
| **Calefacción (110 V AC)** | Resistencia de inmersión + **SSR-40DA** + driver **TIP41C** (`GPIO 3`) | $110\text{ V AC}$, conmutación por cruce por cero | Aislamiento óptico en SSR; etapa amplificadora *low-side* con transistor NPN TIP41C y $R_B = 330\,\Omega$ alimentada a $5\text{ V}$. | \$260.00 |
| **Bombeo y Corte** | Bomba DC $12\text{ V}$ + Electroválvula $12\text{ V}$ + Módulo relés **HW-383** (`GPIO 8 / 9`) | $12\text{ V DC}$, accionamiento electromecánico optoacoplado | Señales digitales de control con alimentación separada de $12\text{ V DC}$ y filtrado capacitivo de desacoplo. | \$390.00 |
| **HMI Local y Alerta** | Pantalla TFT 3.5" **ST7796S** + Encoder **KY-040** + Buzzer (`GPIO 47`) | $480 \times 320\text{ px}$ SPI ($10\text{ MHz}$), 20 pasos/rev | Bus `SPI3_HOST` sin bloqueo (`LovyanGFX`) e interrupción en cuadratura para navegación sin latencia. | \$320.00 |

---

## 🏗️ Arquitectura del Sistema

### 1. Diagrama Funcional de Bloques

```mermaid
flowchart LR
    subgraph SENSORES["Sensores de Campo"]
        T["DS18B20 (Temperatura)"]
        P["Transductor 0-5 bar (Presión)"]
        F["YF-S201 (Caudal)"]
        L["HC-SR04 (Nivel)"]
    end

    subgraph ACOND["Acondicionamiento (3.3 V)"]
        PU["Pull-up 4.7 kOhm"]
        DIV1["Divisor 1k / 2k"]
        DIV2["Divisor 1k / 2k"]
        DIV3["TRIG directo / ECHO Div 1k-2k"]
    end

    subgraph MCU["ESP32-S3-N16R8 CAM"]
        CORE["Controlador Dual-Core Xtensa LX7 (240 MHz)"]
    end

    subgraph HMI["Interfaz HMI Local"]
        ENC["Encoder KY-040 (GPIO 15, 16, 17)"]
        TFT["TFT ST7796S 480x320 (SPI3 10 MHz)"]
    end

    subgraph POTENCIA["Etapa de Aislamiento y Potencia"]
        TIP["Driver NPN TIP41C + SSR-40DA"]
        REL1["Relé HW-383 Canal 1"]
        REL2["Relé HW-383 Canal 2"]
        BUZ["Buzzer Piezoeléctrico (GPIO 47)"]
    end

    subgraph ACT["Actuadores"]
        RES["Resistencia Inmersión 110 V AC"]
        BOM["Bomba 12 V DC"]
        VAL["Electroválvula 12 V DC"]
    end

    T --> PU --> CORE
    P --> DIV1 --> CORE
    F --> DIV2 --> CORE
    L --> DIV3 --> CORE

    ENC --> CORE
    CORE --> TFT

    CORE -->|GPIO 3| TIP --> RES
    CORE -->|GPIO 8| REL1 --> BOM
    CORE -->|GPIO 9| REL2 --> VAL
    CORE -->|GPIO 47| BUZ
```

### 2. Asignación Completa de Pines (`ESP32-S3-N16R8 CAM`)

Para evitar conflictos con los pines reservados internamente para la memoria Octal SPI PSRAM del módulo N16R8 (`GPIO 35`, `GPIO 36`, `GPIO 37`) y los *strapping pins* (`GPIO 0`, `GPIO 45`, `GPIO 46`), se utilizó el siguiente mapa de conexiones:

| Pin GPIO | Periférico / Señal | Dirección | Función en el Banco de Pruebas |
| :--- | :--- | :--- | :--- |
| `GPIO 1` | `ADC1_CH0` | Entrada Analógica | Lectura de voltaje acondicionado ($0.33\text{ V} - 3.00\text{ V}$) del transductor de presión $0 - 5\text{ bar}$. |
| `GPIO 2` | Bus 1-Wire | Bidireccional | Sonda sumergible `DS18B20` activa en el tanque/línea de proceso. |
| `GPIO 3` | Salida Digital | Salida | Disparo de base (vía $R_B = 330\,\Omega$) del transistor `TIP41C` que conmuta el `SSR-40DA`. |
| `GPIO 5` | Interrupción Externa | Entrada (`INPUT_PULLUP`) | Conteo de pulsos por flanco de subida (`RISING`) del sensor de flujo `YF-S201`. |
| `GPIO 6 / 7` | Digital `OUT / IN` | Salida / Entrada | Disparo `TRIG` (`GPIO 6`) y recepción de eco `ECHO` acondicionado (`GPIO 7`) del `HC-SR04`. |
| `GPIO 8 / 9` | Salidas Relé | Salidas | Control del módulo `HW-383` (`RELAY_ACTIVE_LOW = true`) para bomba (`GPIO 8`) y electroválvula (`GPIO 9`). |
| `GPIO 10–14, 21` | `SPI3_HOST` + Control | Salidas | `CS` (`10`), `MOSI` (`11`), `SCLK` (`12`), `DC` (`13`), `RST` (`14`) y Backlight PWM (`21`) de la TFT `ST7796S`. |
| `GPIO 15–17` | Interrupción / Digital | Entradas (`INPUT_PULLUP`) | Señales `CLK` (`15`), `DT` (`16`) y pulsador `SW` (`17`) del encoder rotativo `KY-040`. |
| `GPIO 47` | Salida Digital | Salida | Control del buzzer piezoeléctrico para secuencia no bloqueante de 3 pitidos por transición. |

### 3. Diagrama P&ID Simplificado

```text
[ Depósito / Tanque de Proceso ]
   │              ▲         │
   │              │ Retorno ├──► [ LT-101: Ultrasónico HC-SR04 (Nivel) ]
   │              │ Recirc. └──► [ TT-101: Sonda DS18B20 en GPIO 2 (Temp.) ]
   ▼              │
[ Bomba 12V DC ] ─┴──► [ Cámara / Línea Calefactora ] ◄══ [ SSR-40DA ] ◄══ 110 V AC
(P-101, GPIO 8)        │ (Resistencia Inmersión)    │
                       └─────────────┬──────────────┘
                                     ├──► [ PT-101: Transductor Presión 0–5 bar ]
                                     ├──► [ FT-101: Caudalímetro Turbina YF-S201 ]
                                     ▼
                       [ Electroválvula Solenoide 12V ] ──► Descarga / Retorno a Tanque
                       (XV-101, GPIO 9)
```

---

## 📐 Acondicionamiento Matemático y Calibración

Las lecturas crudas se convierten a unidades de ingeniería en [`Programa/Programa.ino`](./Programa/Programa.ino) mediante:

1. **Presión Manométrica (`leerPresion`):**  
   A partir de la lectura calibrada en milivoltios del ADC ($V_{\text{adc}}$), se compensa el divisor resistivo $1\text{ k}\Omega / 2\text{ k}\Omega$ ($V_s = 3 \cdot V_{\text{adc}}$) y se escala entre $V_{\min} = 0.33\text{ V}$ y $V_{\max} = 3.00\text{ V}$:
   $$P\,(\text{bar}) = \left( \frac{V_s - 0.33}{3.00 - 0.33} \right) \times 5.0$$

2. **Caudal Volumétrico (`leerCaudal`):**  
   Mediante los pulsos $N_p$ acumulados en una ventana $\Delta t = 0.5\text{ s}$ y el factor característico del rotor `YF-S201` ($k = 7.5\text{ pulsos/s por L/min}$):
   $$Q\,(\text{L/min}) = \frac{N_p}{7.5 \times \Delta t}$$

3. **Nivel por Ultrasonido (`leerDistanciaYNivel`):**  
   Con la velocidad del sonido ($v_s = 0.0343\text{ cm/}\mu\text{s}$), el ancho de pulso $t_{\text{echo}}$ y las cotas calibradas del tanque ($d_{\text{vacío}} = 25.0\text{ cm}$, $d_{\text{lleno}} = 5.0\text{ cm}$):
   $$d\,(\text{cm}) = \frac{t_{\text{echo}} \times 0.0343}{2}, \qquad \text{Nivel}\,(\%) = \left( \frac{25.0 - d}{25.0 - 5.0} \right) \times 100$$

---

## 🧠 Lógica de Control y Arquitectura del Firmware

El firmware en [`Programa/Programa.ino`](./Programa/Programa.ino) implementa una arquitectura cooperativa **no bloqueante** basada en `millis()`, conversiones asíncronas 1-Wire (`dsT2.setWaitForConversion(false)`) e interrupciones por hardware (`isrCaudal`, `isrEncoder`).

```mermaid
stateDiagram-v2
    [*] --> Detenido: Energización (Salidas OFF)
    Detenido --> Calentamiento: Usuario activa Proceso Auto
    Calentamiento --> Enfriamiento: Temp > 40.0 C (3 pitidos)
    Enfriamiento --> Calentamiento: Temp < 35.0 C (3 pitidos)
    Calentamiento --> ModoManual: Selección Manual en Menú
    Enfriamiento --> ModoManual: Selección Manual en Menú
    Detenido --> ModoManual: Selección Manual en Menú
    ModoManual --> Detenido: Desactivar Modo Manual
```

### Componentes Principales del Código
- **Interrupciones (`IRAM_ATTR`):** `isrCaudal()` cuenta pulsos de flujo por flanco de subida; `isrEncoder()` decodifica el giro en cuadratura del `KY-040` con *debounce* de $4\text{ ms}$.
- **Buzzer No Bloqueante:** `dispararTresPitidos()` y `actualizarBuzzerNoBloqueante()` ejecutan 3 pulsos de $55\text{ ms}$ sin usar `delay()`.
- **Control de Actuadores:** `setBomba()`, `setValvula()`, `setCalor()` y `apagarTodosLosActuadores()` encapsulan la lógica activa en bajo de los relés (`RELAY_ACTIVE_LOW = true`) y activa en alto del driver NPN (`SSR_ACTIVE_LOW = false`).
- **Ciclo Térmico Automático:** `ejecutarCicloProceso()` gestiona la histéresis de $35.0\,^\circ\text{C} - 40.0\,^\circ\text{C}$ ignorando lecturas inválidas de sensor desconectado ($\le -100\,^\circ\text{C}$).
- **HMI Optimizada (`LovyanGFX`):** `dibujarBaseHMI()` pinta la plantilla estática una sola vez en `setup()`, mientras que `actualizarSensoresHMI()` y `actualizarMenuHMI()` usan `setTextPadding()` y redibujado selectivo para eliminar el parpadeo.

---

## 🛠️ Bitácora Técnica de Problemas y Soluciones

Durante la integración física y puesta en marcha en laboratorio (con multímetro digital y osciloscopio) se diagnosticaron y resolvieron 7 incidencias críticas:

| # | Problema Detectado | Causa Raíz Diagnosticada | Solución Implementada |
| :-: | :--- | :--- | :--- |
| **1** | Errores de compilación en `LovyanGFX` (`char` vs `char*`) y parpadeo severo en pantalla. | Búferes declarados como carácter simple y borrado completo del panel en cada ciclo. | Se corrigieron los arreglos `char buf[36]` con `snprintf()`, plantilla fija en `setup()` y `setTextPadding()`. |
| **2** | Pantalla TFT `ST7796S` en blanco tras cargar el programa. | Frecuencia SPI de $20\text{ MHz}$ sensible a capacitancia en cables Dupont y PSRAM octal sin habilitar. | Se habilitó **OPI PSRAM** en Arduino IDE, se redujo `freq_write` a $10\text{ MHz}$ y se estabilizó `BL` en `GPIO 21`. |
| **3** | Caída de tensión en riel de $5\text{ V}$ ($4.995\text{ V} \rightarrow 4.57\text{ V}$) y disparo errático de relés. | Resistencia en pistas de protoboard bajo consumo de $\sim 350\text{ mA}$ y ruido inductivo. | Se agregó capacitor electrolítico de $3300\,\mu\text{F} / 50\text{ V}$ + cerámico `103` ($10\text{ nF}$) en $5\text{ V}$ y `103` en $3.3\text{ V}$, estabilizando el riel en $4.758\text{ V}$. |
| **4** | El `SSR-40DA` no encendía al conectarlo directo a `GPIO 3`. | En carga, `GPIO 3` caía de $3.20\text{ V}$ a $2.91\text{ V}$, debajo del umbral de disparo del SSR ($3.0\text{ V}$). | Se diseñó driver *low-side* con transistor NPN `TIP41C` y $R_B = 330\,\Omega$, conmutando $\sim 4.76\text{ V}$ al SSR. |
| **5** | Falla en una de las dos sondas `DS18B20` (`-127.0 °C` constante en `GPIO 4`). | Sensor dañado (`DEVICE_DISCONNECTED_C`) verificado mediante prueba cruzada. | Se retiró la sonda dañada y se consolidó el control con el sensor sano en `GPIO 2`. |
| **6** | Monitor Serie en blanco y puerto USB-UART sin detección en Windows. | El puente USB-UART externo (`GPIO 43/44`) no enumeraba en Windows. | Se utilizó el puerto **USB OTG nativo** habilitando `USB CDC On Boot: Enabled`. |
| **7** | Activación indeseada de bomba y electroválvula al energizar la tarjeta. | Lógica activa en bajo del módulo `HW-383` y estado indeterminado previo a `pinMode()`. | Se ejecutó `digitalWrite()` en estado apagado **antes** de `pinMode(..., OUTPUT)` en `setup()`. |

---

## 🧪 Pruebas Experimentales y Resultados

| Etapa / Prueba | Condición Aplicada | Medición / Respuesta Observada | Estado |
| :--- | :--- | :--- | :---: |
| **Estabilidad de Rieles DC** | ESP32-S3 + TFT (100% brillo) + Relés activos ($\sim 350\text{ mA}$) | Salida regulador: $4.995\text{ V}$; riel con filtro $3300\,\mu\text{F} + 10\text{ nF}$: $4.758\text{ V}$; pin 5V ESP32: $4.735\text{ V}$. Cero reinicios. | ✅ Aprobado |
| **Etapa Driver SSR (`TIP41C`)** | Activación de `GPIO 3` en nivel alto ($3.20\text{ V}$ en vacío) | Saturación limpia del `TIP41C`, aplicando $4.75\text{ V}$ al `SSR-40DA` y conmutando la resistencia de $110\text{ V AC}$. | ✅ Aprobado |
| **Sensor Ultrasónico `HC-SR04`** | Prueba de proximidad con objeto a $< 10.0\text{ cm}$ vs $\ge 10.0\text{ cm}$ | Detección estable en cm y % de nivel; respuesta inmediata sin falsos ecos. | ✅ Aprobado |
| **Ciclo Automático ($35 - 40\,^\circ\text{C}$)** | Calentamiento desde $\sim 27\,^\circ\text{C}$ hasta $> 40.0\,^\circ\text{C}$ y enfriamiento | Al cruzar $40.1\,^\circ\text{C}$: SSR `OFF`, bomba y solenoide `ON` + 3 pitidos. Al bajar a $34.9\,^\circ\text{C}$: bomba y solenoide `OFF`, SSR `ON` + 3 pitidos. | ✅ Aprobado |
| **Monitoreo de Presión y Flujo** | Circulación forzada con bomba activa y cierre parcial de línea | Lectura continua en $\text{L/min}$ (`YF-S201`) y presión en $\text{bar}$ (`ADC1_CH0`) en tiempo real en la TFT. | ✅ Aprobado |
| **Control Manual por Encoder** | Selección individual de SSR, bomba, válvula y buzzer desde el menú | Respuesta inmediata al giro y pulsación del `KY-040` sin bloqueo por adquisición 1-Wire. | ✅ Aprobado |

---

## 🔒 Conclusiones y Recomendaciones de Seguridad

- **Aislamiento galvánico en $110\text{ V AC}$:** Mantener el `SSR-40DA` dentro de un gabinete aislado y verificar apriete y continuidad de bornes únicamente con la acometida de red desconectada.
- **Protección contra fuerza contraelectromotriz:** Conservar diodos de rueda libre (*flyback*) en paralelo con las bobinas de la bomba y electroválvula de $12\text{ V DC}$.
- **Escalamiento futuro:** Habilitar control **PID** proporcional en tiempo sobre el SSR e incorporar enclavamientos automáticos de paro por sobrepresión ($P > P_{\max}$) o trabajo en seco (caudal cero con bomba activa).

---

## 💻 Requisitos y Compilación (Arduino IDE)

### Librerías Requeridas
- [`LovyanGFX`](https://github.com/lovyan03/LovyanGFX)
- `OneWire`
- `DallasTemperature`

### Configuración de Placa en Arduino IDE (`ESP32-S3`)
1. **Board:** `ESP32S3 Dev Module`
2. **USB CDC On Boot:** `Enabled` *(requerido para programación y Monitor Serie por puerto USB OTG)*
3. **PSRAM:** `OPI PSRAM` *(requerido para el módulo N16R8)*
4. Cargar el archivo [`Programa/Programa.ino`](./Programa/Programa.ino) en el Arduino IDE y compilar/subir a la placa.

---

## 📚 Referencias
1. Espressif Systems. (2026). *ESP32-S3-WROOM-1 & ESP32-S3-WROOM-1U Datasheet (Version 1.8)*. Espressif Systems (Shanghai) Co., Ltd.
2. Millán Páez, I. (2026). *Guía de Proyecto Final: Diseño, implementación y prueba de un Sistema de Control Multivariable de Procesos*. Ingeniería Mecatrónica, Universidad Politécnica de Sinaloa (UPSIN).
