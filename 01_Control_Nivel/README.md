# Actividad 1: Sistema de Control y Monitoreo de Nivel en Tanques Industriales

## 📖 Descripción General
Esta actividad corresponde a la unidad de **Variables de Proceso: Nivel**. Modela y simula en lenguaje C el comportamiento de tres tanques industriales interconectados dentro de una planta de procesamiento:
1. **Tanque de Mezcla:** Control modulante de nivel mediante acción **Proporcional (P)**.
2. **Tanque de Almacenamiento:** Control todo/nada (**ON/OFF**) con banda de histéresis.
3. **Tanque de Dosificación:** Control todo/nada (**ON/OFF**) con banda de histéresis.

---

## ⚙️ Principios de Instrumentación

### 1. Acondicionamiento de Señal Analógica (4–20 mA)
En entornos industriales, la norma estándar para la transmisión analógica de señales es el lazo de corriente de **4 a 20 mA**:
- **4 mA:** Representa el valor mínimo medible (cero vivo o $0\%$).
- **20 mA:** Representa el fondo de escala ($100\%$).

La ecuación lineal utilizada para convertir la corriente medida $I_{\text{sensor}}$ a porcentaje de llenado $Nivel(\%)$ es:

$$Nivel(\%) = \left(\frac{I_{\text{sensor}} - 4.0}{16.0}\right) \times 100$$

A su vez, la apertura del actuador (válvula de control) de $0$ a $100\%$ se convierte a señal estándar de corriente mediante:

$$I_{\text{válvula}} = 4.0 + \left(\frac{\text{Apertura}\%}{100}\right) \times 16.0$$

---

## 🧠 Estrategias de Control Implementadas

### A. Control ON/OFF con Histéresis
Se aplica a tanques donde no se requiere modulación fina, sino mantener el volumen entre cotas seguras:
- Si el nivel actual $< 40\%$: Se abre completamente la válvula ($\text{Apertura} = 100\%$, $20\text{ mA}$).
- Si el nivel actual $> \text{SetPoint}$: Se cierra la válvula ($\text{Apertura} = 0\%$, $4\text{ mA}$).
- Entre $40\%$ y el $\text{SetPoint}$: La válvula mantiene su estado anterior evitando oscilaciones mecánicas bruscas.

### B. Control Proporcional (P)
Calcula el error instantáneo entre la consigna ($\text{SP}$) y la variable de proceso ($\text{PV}$):

$$e(t) = \text{SetPoint} - \text{Nivel Actual}$$
$$u(t) = K_p \cdot e(t)$$

Con saturación física en el actuador:
$$u(t) \in [0.0, 100.0]\%$$

---

## 🛠️ Estructura del Código Fuente
- `Tank`: Estructura que encapsula `setPoint`, `currentLevel`, `sensorLecture` (mA), `StateActuator` (%) y `valveSignal_mA`.
- `AconLecture(Tank *t)`: Realiza el escalamiento de la entrada analógica.
- `ControlONOFF(Tank *t)`: Lógica conmutada con memoria de estado.
- `ControlProp(Tank *t, float Kp)`: Lazo cerrado proporcional con cálculo de saturación.
- `SimularPlanta(...)`: Función diferencial que calcula entradas por apertura de válvula frente a pérdidas o consumo constante.

---

## 💻 Compilación y Ejecución

Para compilar con GCC:
```bash
gcc main.c -o control_nivel.exe
./control_nivel.exe
```
*(En Linux/macOS compilar con `gcc main.c -o control_nivel` y ejecutar `./control_nivel`)*.
