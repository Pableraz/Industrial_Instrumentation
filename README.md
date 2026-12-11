# Actividades de Instrumentación Industrial

Repositorio de códigos, simulaciones de procesos y documentación técnica de la asignatura **Instrumentación Industrial** (Ingeniería Mecatrónica - **Universidad Politécnica de Sinaloa**).

---

## 📌 Contenido del Repositorio

El proyecto contiene las implementaciones en lenguaje C para el control de las cuatro variables principales de la automatización e instrumentación de procesos:

| Carpeta | Variable de Proceso | Sensores / Transmisores | Estrategias de Control | Interfaz HMI |
| :--- | :--- | :--- | :--- | :--- |
| [`01_Control_Nivel`](./01_Control_Nivel) | **Nivel** | Transmisores 4–20 mA (0–100%) | ON/OFF con histéresis y Proporcional (P) | Consola estructurada |
| [`02_Control_Temperatura`](./02_Control_Temperatura) | **Temperatura** | NTC, Termopar Tipo K, RTD PT100 | ON/OFF térmico y Proporcional (P) | Tabla de variables por zona |
| [`03_Control_Presion`](./03_Control_Presion) | **Presión** | Piezorresistivo, Piezoeléctrico, Diferencial (0–10 bar) | ON/OFF y Proporcional (P) | Barras ASCII de desviación |
| [`04_Control_Flujo`](./04_Control_Flujo) | **Flujo / Caudal** | Flujómetros 4–20 mA (0–100 L/min) | ON/OFF para bombas y Proporcional para VFD | Panel ANSI a color en tiempo real |
| [`05_Proyecto_Final_Control_Multivariable`](./05_Proyecto_Final_Control_Multivariable) | **Multivariable (Temp, Presión, Flujo, Nivel)** | DS18B20, Piezorresistivo 0–5 bar, YF-S201, HC-SR04 | Ciclo térmico ON/OFF con histéresis (35–40 °C) + Modo Manual | TFT 3.5" ST7796S (LovyanGFX) + Encoder KY-040 |

---

## ⚙️ Fundamentos de Instrumentación Comunes

### 1. Norma de Transmisión Analógica (Lazo de Corriente 4–20 mA)
Todas las actividades implementan la conversión lineal entre la variable física ($X$) y la corriente de instrumentación ($I$):
$$I = 4.0 + \left( \frac{X - X_{\min}}{X_{\max} - X_{\min}} \right) \times 16.0$$

### 2. Modulación y Actuadores
Las salidas calculadas por los algoritmos ($0.0\%$ a $100.0\%$) se reconvierten a corriente para gobernar servoválvulas, calentadores de estado sólido o variadores de frecuencia (VFD):
$$I_{\text{salida}} = 4.0 + \left( \frac{\text{Salida}\%}{100.0} \right) \times 16.0$$

---

## 🛠️ Requisitos y Compilación

### Requisitos:
- Compilador de C compatible con C99 / C11 (GCC / MinGW, Clang o MSVC) para las actividades `01`–`04`.
- **Arduino IDE** (con soporte para **ESP32-S3** y librerías `LovyanGFX`, `OneWire`, `DallasTemperature`) para el proyecto final `05_Proyecto_Final_Control_Multivariable`.

### Instrucciones de compilación general:
Para compilar cualquiera de las actividades:
```bash
# Ejemplo: compilar actividad de control de nivel
cd 01_Control_Nivel
gcc main.c -o main.exe
./main.exe
```

---
*Desarrollado para la materia de Instrumentación Industrial - Ingeniería Mecatrónica.*
