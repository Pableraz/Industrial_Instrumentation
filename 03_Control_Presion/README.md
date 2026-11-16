# Actividad 3: Sistema de Control de Presión en Red Neumática Industrial

## 📖 Descripción General
Esta actividad corresponde a la unidad de **Variables de Proceso: Presión**. Modela una estación de generación y distribución de aire comprimido con tres zonas críticas:
1. **Línea de Suministro Principal:** Sensor Piezorresistivo ($0 - 10\text{ bar}$), consigna en $7.5\text{ bar}$, control Todo/Nada (**ON/OFF**) entre $6.0$ y $8.0\text{ bar}$.
2. **Tanque Acumulador:** Sensor Piezoeléctrico ($0 - 10\text{ bar}$), consigna en $7.5\text{ bar}$, control Todo/Nada (**ON/OFF**) entre $6.0$ y $8.0\text{ bar}$.
3. **Línea de Actuadores Robóticos:** Sensor Diferencial ($0 - 10\text{ bar}$), consigna estricta en $6.0\text{ bar}$, control Proporcional (**P**) con $K_p = 25.0$.

---

## 📷 Diagrama Electrónico del Sistema
En esta carpeta se encuentra el diagrama esquemático de interconexión eléctrica e instrumentación:
- Archivo: `Diagrama_Electronico.jpeg`

---

## ⚙️ Principios de Instrumentación

### Acondicionamiento Analógico 4–20 mA
La ecuación de calibración del transmisor de presión es:
$$I_{\text{transmisor}}(mA) = 4.0 + \left( \frac{P - P_{\min}}{P_{\max} - P_{\min}} \right) \times 16.0$$

Donde $P_{\min} = 0.0\text{ bar}$ y $P_{\max} = 10.0\text{ bar}$.

### Control de Actuadores
El uso del compresor o válvula moduladora proporcional ($0 - 100\%$) se envía a lazo de corriente mediante:
$$I_{\text{actuador}}(mA) = 4.0 + \left(\frac{\text{Uso}\%}{100.0}\right) \times 16.0$$

---

## 📊 Interfaz Visual HMI
Además de los valores numéricos tabulados, el programa genera una gráfica horizontal ASCII en tiempo real:
- **`|`**: Posición de SetPoint exacto.
- **`====>`**: Sobrepresión respecto al SetPoint (desviación a la derecha).
- **`<====`**: Subpresión respecto al SetPoint (desviación a la izquierda).

---

## 💻 Compilación y Ejecución

```bash
gcc main.c -o control_presion.exe
./control_presion.exe
```
