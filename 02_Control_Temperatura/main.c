/**
 * @file main.c
 * @brief Sistema de Monitoreo y Control Automático Térmico Multizona.
 * @details Modela tres zonas térmicas de procesos industriales (Precalentamiento con NTC, 
 *          Secado con Termopar K y Enfriamiento con RTD PT100), implementando control 
 *          proporcional analógico, control todo/nada con histéresis y escalamiento a 4-20 mA.
 * 
 * @institution Universidad Politécnica de Sinaloa (UPSIN)
 * @career Ingeniería Mecatrónica
 * @course Instrumentación Industrial - Corte 2 (Actividad 2)
 */

#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
    #include <windows.h>
    #define SLEEP_MS(ms) Sleep(ms)
#else
    #include <unistd.h>
    #define SLEEP_MS(ms) usleep((ms) * 1000)
#endif

/**
 * @brief Estructura de datos para modelar variables térmicas y señales asociadas a cada zona.
 */
typedef struct {
    float temp;        /**< Temperatura actual del proceso (°C) */
    float sp;          /**< SetPoint / Temperatura de consigna (°C) */
    float minTemp;     /**< Límite inferior del rango de medición del sensor (°C) -> 4.0 mA */
    float maxTemp;     /**< Límite superior del rango de medición del sensor (°C) -> 20.0 mA */
    float mA;          /**< Corriente analógica leída desde el transmisor (4.0 - 20.0 mA) */
    float pwm;         /**< Porcentaje de modulación entregado al actuador (0.0 - 100.0%) */
} ZonaTermica;

/**
 * @brief Escala la temperatura física (°C) al lazo de corriente estándar (4-20 mA).
 * @param z Puntero a la zona térmica evaluada.
 * @return float Corriente generada por el transmisor en mA.
 * @details Ecuación de la recta:
 *          \f$ I(mA) = 4.0 + \left( \frac{T - T_{\min}}{T_{\max} - T_{\min}} \right) \times 16.0 \f$
 */
float temp_a_mA(ZonaTermica *z) {
    return 4.0f + ((z->temp - z->minTemp) / (z->maxTemp - z->minTemp)) * 16.0f;
}

/**
 * @brief Escala el porcentaje de potencia del actuador (0-100%) a señal analógica de control (4-20 mA).
 * @param pwm Porcentaje de trabajo del elemento calefactor o ventilador.
 * @return float Señal analógica de control en mA.
 */
float pwm_a_mA(float pwm) {
    return 4.0f + (pwm * 16.0f / 100.0f);
}

/**
 * @brief Algoritmo de Control Proporcional (P) Puro para calentamiento.
 * @param z Puntero a la zona térmica.
 * @param Kp Ganancia proporcional del lazo.
 * @return float Salida modulada saturada en el rango [0.0, 100.0]%.
 */
float controlP(ZonaTermica *z, float Kp) {
    float error = z->sp - z->temp;
    float salida = Kp * error;

    // Límites de saturación del actuador
    if (salida > 100.0f) salida = 100.0f;
    if (salida < 0.0f)   salida = 0.0f;

    return salida;
}

/**
 * @brief Algoritmo de Control ON/OFF con Histéresis para cámara de enfriamiento.
 * @param z Puntero a la zona de enfriamiento.
 * @param histeresis Margen de tolerancia respecto al SetPoint (°C).
 * @return float Porcentaje de salida (100.0% para activar ventilador, 0.0% para apagar).
 */
float controlOnOff(ZonaTermica *z, float histeresis) {
    if (z->temp > (z->sp + histeresis)) {
        return 100.0f; // Activa ventilador al 100%
    }
    if (z->temp < (z->sp - histeresis)) {
        return 0.0f;   // Desactiva ventilador
    }
    return z->pwm;     // Conserva estado anterior en la zona muerta
}

/**
 * @brief Modela la dinámica térmica de una zona con calefactor resistivo.
 * @param z Puntero a la zona térmica.
 * @param tasaCalor Incremento térmico máximo por ciclo a 100% de PWM.
 * @param tasaPerdida Disipación natural hacia el ambiente por ciclo.
 */
void simularCalentamiento(ZonaTermica *z, float tasaCalor, float tasaPerdida) {
    float ganancia = (z->pwm / 100.0f) * tasaCalor;
    z->temp += (ganancia - tasaPerdida);
    if (z->temp < 25.0f) z->temp = 25.0f; // Temperatura ambiente mínima considerada
}

/**
 * @brief Modela la dinámica térmica de una cámara con ventilación forzada.
 * @param z Puntero a la zona térmica.
 * @param tasaEnfriamiento Tasa máxima de extracción de calor por convección forzada.
 * @param tasaCalentamiento Ganancia térmica por carga o convección pasiva.
 */
void simularEnfriamiento(ZonaTermica *z, float tasaEnfriamiento, float tasaCalentamiento) {
    float extraccion = (z->pwm / 100.0f) * tasaEnfriamiento;
    z->temp -= (extraccion - tasaCalentamiento);
    if (z->temp < 25.0f) z->temp = 25.0f;
}

int main(void) {
    // Definición de las tres zonas térmicas de la planta industrial:
    // Formato: {tempInicial, SetPoint, minTemp, maxTemp, mA_actual, pwm_actual}
    ZonaTermica preCal       = {25.0f, 75.0f,  0.0f, 100.0f, 4.0f, 0.0f}; // Sensor: NTC
    ZonaTermica secado       = {25.0f, 135.0f, 0.0f, 200.0f, 4.0f, 0.0f}; // Sensor: Termopar Tipo K
    ZonaTermica enfriamiento = {80.0f, 40.0f,  0.0f, 100.0f, 4.0f, 0.0f}; // Sensor: RTD PT100

    float Kp = 25.0f;

    printf("=====================================================================================================\n");
    printf("        SISTEMA DE CONTROL DE TEMPERATURA INDUSTRIAL (SIMULACION CONTINUA - 500 ms)                   \n");
    printf("=====================================================================================================\n\n");

    while (1) {
        // 1. Algoritmos de Control
        preCal.pwm = controlP(&preCal, Kp);
        secado.pwm = controlP(&secado, Kp);
        enfriamiento.pwm = controlOnOff(&enfriamiento, 2.0f); // Histéresis de +- 2.0 °C

        // 2. Conversión de Variables de Proceso a Señales Analógicas (4-20 mA)
        preCal.mA = temp_a_mA(&preCal);
        secado.mA = temp_a_mA(&secado);
        enfriamiento.mA = temp_a_mA(&enfriamiento);

        // 3. Despliegue HMI Estructurado en Consola
        printf("--- CICLO DE CONTROL ---\n");
        printf("%-18s | %-12s | %-13s | %-10s | %-12s | %-10s | %-13s\n",
               "ZONA", "SENSOR", "SETPOINT (C)", "TEMP (C)", "ENTRADA (mA)", "SALIDA (%)", "ACTUADOR (mA)");
        printf("-----------------------------------------------------------------------------------------------------\n");

        printf("%-18s | %-12s | %13.1f | %10.1f | %12.2f | %10.1f | %13.2f\n",
               "Precalentamiento", "NTC", preCal.sp, preCal.temp, preCal.mA, preCal.pwm, pwm_a_mA(preCal.pwm));

        printf("%-18s | %-12s | %13.1f | %10.1f | %12.2f | %10.1f | %13.2f\n",
               "Secado Principal", "Termopar K", secado.sp, secado.temp, secado.mA, secado.pwm, pwm_a_mA(secado.pwm));

        printf("%-18s | %-12s | %13.1f | %10.1f | %12.2f | %10.1f | %13.2f\n",
               "Enfriamiento", "PT100", enfriamiento.sp, enfriamiento.temp, enfriamiento.mA, enfriamiento.pwm, pwm_a_mA(enfriamiento.pwm));

        printf("-----------------------------------------------------------------------------------------------------\n\n");

        // 4. Dinámica de la planta térmica
        simularCalentamiento(&preCal, 3.0f, 0.5f);
        simularCalentamiento(&secado, 5.0f, 0.8f);
        simularEnfriamiento(&enfriamiento, 1.25f, 0.5f);

        SLEEP_MS(500); // Muestreo periódico cada 500 ms
    }

    return 0;
}
