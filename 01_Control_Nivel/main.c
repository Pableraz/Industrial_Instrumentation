/**
 * @file main.c
 * @brief Sistema de Monitoreo y Control Automático de Nivel para Tanques Industriales.
 * @details Implementación de algoritmos de control industrial (ON/OFF y Proporcional P)
 *          con acondicionamiento de señales en estándar analógico 4-20 mA y simulación 
 *          dinámica de llenado y vaciado en tiempo real.
 * 
 * @institution Universidad Politécnica de Sinaloa (UPSIN)
 * @career Ingeniería Mecatrónica
 * @course Instrumentación Industrial - Corte 2 (Actividad 1)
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
 * @brief Estructura de datos que representa un tanque industrial y su instrumentación asociada.
 */
typedef struct {
    float setPoint;       /**< Nivel de consigna o deseado (% de llenado: 0.0 - 100.0%) */
    float currentLevel;   /**< Nivel actual medido y escalado (% de llenado: 0.0 - 100.0%) */
    float sensorLecture;  /**< Lectura analógica de corriente del transmisor de nivel (4.0 - 20.0 mA) */
    float StateActuator;  /**< Estado de apertura de la válvula de control (0.0% = Cerrada, 100.0% = Abierta) */
    float valveSignal_mA; /**< Señal de control enviada al actuador en corriente estándar (4.0 - 20.0 mA) */
} Tank;

/**
 * @brief Realiza la conversión y acondicionamiento de señal analógica (4-20 mA) a variable física (0-100%).
 * @param t Puntero a la estructura Tank que contiene la lectura en mA.
 * @details Utiliza la ecuación de recta de interpolación lineal estándar:
 *          \f$ \text{Nivel}(\%) = \left(\frac{I_{\text{sensor}} - 4\,\text{mA}}{16\,\text{mA}}\right) \times 100\% \f$
 */
void AconLecture(Tank *t) {
    t->currentLevel = ((t->sensorLecture - 4.0f) / 16.0f) * 100.0f;
}

/**
 * @brief Algoritmo de control todo/nada (ON/OFF) con histeresis para llenado de tanque.
 * @param t Puntero a la estructura Tank a controlar.
 * @details
 *  - Si el nivel cae por debajo del 40.0%, la válvula se abre al 100% (20.0 mA).
 *  - Si el nivel supera el SetPoint, la válvula se cierra al 0% (4.0 mA).
 *  - Dentro de la banda intermedia [40.0%, SetPoint], mantiene su estado previo para evitar conmutaciones excesivas.
 */
void ControlONOFF(Tank *t) {
    if (t->currentLevel < 40.0f) {
        t->StateActuator = 100.0f;  // Apertura completa
        t->valveSignal_mA = 20.0f;  // 20 mA = Válvula 100% abierta
    } else if (t->currentLevel > t->setPoint) {
        t->StateActuator = 0.0f;    // Cierre completo
        t->valveSignal_mA = 4.0f;   // 4 mA = Válvula 0% abierta
    }
}

/**
 * @brief Algoritmo de Control Proporcional (P) continuo para modulación de válvula.
 * @param t Puntero a la estructura Tank a regular.
 * @param Kp Ganancia proporcional del lazo.
 * @details Calcula la desviación (error = SetPoint - Nivel Actual), calcula la salida
 *          proporcional, aplica saturación física (0 - 100%) y escala la señal de control a 4-20 mA:
 *          \f$ I_{\text{válvula}} = 4.0 + \left(\frac{\text{Apertura}\%}{100}\right) \times 16.0 \f$
 */
void ControlProp(Tank *t, float Kp) {
    float error = t->setPoint - t->currentLevel;
    float salida_p = Kp * error;

    // Límites de saturación del actuador (válvula física)
    if (salida_p > 100.0f) salida_p = 100.0f;
    if (salida_p < 0.0f)   salida_p = 0.0f;

    t->StateActuator = salida_p;
    // Conversión lineal de apertura (0-100%) a señal estándar de 4 a 20 mA
    t->valveSignal_mA = 4.0f + (salida_p * 16.0f / 100.0f);
}

/**
 * @brief Modela la dinámica física del proceso (balance de materia) y la lectura del sensor.
 * @param t Puntero a la estructura Tank.
 * @param velocidadLlenado Coeficiente de caudal de entrada a máxima apertura.
 * @param tasaVaciado Tasa de consumo o descarga constante del tanque.
 */
void SimularPlanta(Tank *t, float velocidadLlenado, float tasaVaciado) {
    float entrada = (t->StateActuator / 100.0f) * velocidadLlenado;
    t->sensorLecture += (entrada - tasaVaciado);

    // Límites físicos del transmisor analógico
    if (t->sensorLecture < 4.0f)  t->sensorLecture = 4.0f;
    if (t->sensorLecture > 20.0f) t->sensorLecture = 20.0f;
}

int main(void) {
    // Definición de las 3 unidades de proceso en la planta
    Tank MixTank;    // Tanque de Mezcla (Control Proporcional P)
    Tank Storage;    // Tanque de Almacenamiento (Control ON/OFF)
    Tank Dosage;     // Tanque de Dosificación (Control ON/OFF)

    // Configuración de SetPoints (% deseado)
    MixTank.setPoint = 70.0f;
    Storage.setPoint = 85.0f;
    Dosage.setPoint  = 50.0f;

    // Condiciones iniciales: Tanques vacíos (Sensor en 4.0 mA = 0.0%)
    MixTank.sensorLecture = 4.0f;
    Storage.sensorLecture = 4.0f;
    Dosage.sensorLecture  = 4.0f;

    MixTank.StateActuator = 0.0f;
    Storage.StateActuator = 0.0f;
    Dosage.StateActuator  = 0.0f;

    MixTank.valveSignal_mA = 4.0f;
    Storage.valveSignal_mA = 4.0f;
    Dosage.valveSignal_mA  = 4.0f;

    printf("========================================================================\n");
    printf(" SISTEMA SCADA / MONITOREO DE NIVEL INDUSTRIAL (SIMULACION CONTINUA)    \n");
    printf("========================================================================\n");

    while (1) {
        // 1. Lectura y acondicionamiento de transmisores
        AconLecture(&MixTank);
        AconLecture(&Storage);
        AconLecture(&Dosage);

        // 2. Ejecución de algoritmos de control
        ControlProp(&MixTank, 2.5f); // Ganancia Kp = 2.5
        ControlONOFF(&Storage);
        ControlONOFF(&Dosage);

        // 3. Despliegue HMI en consola
        printf("\n==================== MONITOREO DE PLANTA (HMI) ====================\n");
        printf("1. Tanque de Mezcla         -> Nivel: %5.1f%% | Valvula: %5.1f%% (%5.2f mA)\n",
               MixTank.currentLevel, MixTank.StateActuator, MixTank.valveSignal_mA);
        printf("2. Tanque de Almacenamiento -> Nivel: %5.1f%% | Valvula: %5.1f%% (%5.2f mA)\n",
               Storage.currentLevel, Storage.StateActuator, Storage.valveSignal_mA);
        printf("3. Tanque de Dosificacion   -> Nivel: %5.1f%% | Valvula: %5.1f%% (%5.2f mA)\n",
               Dosage.currentLevel, Dosage.StateActuator, Dosage.valveSignal_mA);
        printf("===================================================================\n");

        // 4. Dinámica de la planta
        SimularPlanta(&MixTank, 0.8f, 0.2f);
        SimularPlanta(&Storage, 1.0f, 0.3f);
        SimularPlanta(&Dosage,  0.7f, 0.2f);

        SLEEP_MS(500); // Muestreo cada 500 ms
    }

    return 0;
}
