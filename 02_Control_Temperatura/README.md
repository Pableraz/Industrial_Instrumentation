# Actividad 2: Sistema de Control Automático de Temperatura Industrial

## 📖 Descripción General
Esta práctica implementa la regulación automática multizona para un proceso térmico industrial compuesto por tres etapas:
1. **Zona de Precalentamiento:** Sensor NTC (Termistor), rango $0\text{ a }100\ ^\circ\text{C}$, consigna en $75.0\ ^\circ\text{C}$, control Proporcional (P).
2. **Zona de Secado Principal:** Sensor Termopar Tipo K, rango $0\text{ a }200\ ^\circ\text{C}$, consigna en $135.0\ ^\circ\text{C}$, control Proporcional (P).
3. **Cámara de Enfriamiento:** Sensor RTD PT100, rango $0\text{ a }100\ ^\circ\text{C}$, consigna en $40.0\ ^\circ\text{C}$, control Todo/Nada (**ON/OFF**) con banda de histéresis de $\pm 2.0\ ^\circ\text{C}$.

---

## ⚙️ Principios de Instrumentación

### Transmisión Analógica 4–20 mA
Cada sensor de temperatura está conectado a un transmisor que convierte el valor físico en corriente eléctrica:
$$I(mA) = 4.0 + \left( \frac{T - T_{\min}}{T_{\max} - T_{\min}} \right) \times 16.0$$

Donde:
- $T_{\min}$: Rango mínimo calibrado ($4\text{ mA}$).
- $T_{\max}$: Rango máximo calibrado ($20\text{ mA}$).

### Señal de Actuación
El porcentaje de potencia o modulación PWM ($0\text{ a }100\%$) se convierte a señal estándar de control:
$$I_{\text{actuador}}(mA) = 4.0 + \left(\frac{PWM}{100.0}\right) \times 16.0$$

---

## 🧠 Estrategias de Control

### 1. Control Proporcional (P) en Zonas de Calentamiento
Ajusta la potencia entregada a la resistencia calefactora de acuerdo con el error térmico instantáneo:
$$e(t) = T_{\text{setPoint}} - T_{\text{medida}}$$
$$u(t) = \text{sat}_{[0, 100]}(K_p \cdot e(t))$$

### 2. Control ON/OFF con Histéresis en Enfriamiento
Para evitar el desgaste y fatiga del ventilador o compresor de enfriamiento:
- Si $T > (SP + 2.0\ ^\circ\text{C})$: Encender ventilador al $100\%$.
- Si $T < (SP - 2.0\ ^\circ\text{C})$: Apagar ventilador ($0\%$).
- Dentro de $[SP - 2.0, SP + 2.0]\ ^\circ\text{C}$: Mantener el estado previo del actuador.

---

## 💻 Compilación y Ejecución

```bash
gcc main.c -o control_temp.exe
./control_temp.exe
```
