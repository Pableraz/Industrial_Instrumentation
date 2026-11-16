# Actividad 4: Sistema de Monitoreo y Control de Flujo Hidráulico Industrial

## 📖 Descripción General
Esta práctica aborda la unidad de **Variables de Proceso: Flujo / Caudal**. Simula una red de distribución en una planta industrial procesadora de bebidas con tres líneas de características hidrodinámicas diferenciadas:
1. **Línea A (Agua de Proceso):** Fluido ligero de baja viscosidad; control **ON/OFF** con histéresis.
2. **Línea B (Jarabe Viscoso):** Fluido de alta densidad y resistencia por fricción en tubería; control **ON/OFF** con histéresis.
3. **Línea C (Retorno CIP - Clean-In-Place):** Línea crítica con bomba modulada por Variador de Frecuencia (**VFD**); control **Proporcional (P)** continuo con $K_p = 10.0$.

---

## ⚙️ Principios de Instrumentación

### Acondicionamiento Analógico 4–20 mA
Los flujómetros electromagnéticos o de turbina entregan una señal lineal:
$$I_{\text{sensor}}(mA) = 4.0 + \left( \frac{Q - Q_{\min}}{Q_{\max} - Q_{\min}} \right) \times 16.0$$

Con $Q_{\min} = 0.0\text{ L/min}$ y $Q_{\max} = 100.0\text{ L/min}$.

### Señal de Salida al Variador (VFD)
El porcentaje de velocidad del motor ($0 - 100\%$) se convierte a señal estándar de control:
$$I_{\text{bomba}}(mA) = 4.0 + \left(\frac{\text{Velocidad}\%}{100.0}\right) \times 16.0$$

---

## 🧠 Algoritmos de Control

### 1. Control ON/OFF con Banda Muerta (Líneas A y B)
- Si $Q > 65.0\text{ L/min} \implies \text{Bomba OFF} (0\%)$
- Si $Q < 55.0\text{ L/min} \implies \text{Bomba ON} (100\%)$
- Zona intermedia $[55.0, 65.0]\text{ L/min}$: Se conserva el estado anterior para proteger el arrancador eléctrico del motor.

### 2. Control Proporcional P para VFD (Línea C)
$$e(t) = Q_{\text{SetPoint}} - Q_{\text{actual}}$$
$$\text{Velocidad}_{\text{bomba}}\% = \text{sat}_{[0, 100]}(K_p \cdot e(t))$$

---

## 🖥️ Interfaz HMI en Consola
El monitoreo incorpora códigos de escape **ANSI** para colorear el estado del proceso en tiempo real:
- **Verde:** Estado normal, bomba encendida o nivel mínimo.
- **Rojo:** Bomba apagada o saturación máxima.
- **Amarillo:** Nivel intermedio de modulación.

---

## 💻 Compilación y Ejecución

```bash
gcc main.c -o control_flujo.exe
./control_flujo.exe
```
