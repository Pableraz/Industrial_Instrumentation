/**
 * @file main.c
 * @brief Sistema de Monitoreo y Control Automático de Flujo Hidráulico Industrial.
 * @details Modela tres líneas hidráulicas en una planta de alimentos/bebidas:
 *          - Línea A: Agua de proceso (Fluido Newtoniano ligero, control ON/OFF con histéresis).
 *          - Línea B: Jarabe viscoso (Fluido no Newtoniano de alta fricción, control ON/OFF con histéresis).
 *          - Línea C: Retorno CIP (Clean-in-Place, control modulado Proporcional P para VFD).
 *          Integra algoritmos de control, acondicionamiento de señales 4-20 mA, dinámica hidrodinámica
 *          en tiempo real y un panel HMI con colores ANSI en consola.
 * 
 * @institution Universidad Politécnica de Sinaloa (UPSIN)
 * @career Ingeniería Mecatrónica
 * @course Instrumentación Industrial - Corte 2 (Actividad 4)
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

// Códigos de escape ANSI para interfaz visual en consola
#define RESET   "\x1b[0m"
#define BOLD    "\x1b[1m"
#define CYAN    "\x1b[36m"
#define GREEN   "\x1b[32m"
#define YELLOW  "\x1b[33m"
#define RED     "\x1b[31m"

/**
 * @brief Estructura de datos para almacenar el estado físico y variables de una línea de flujo.
 */
typedef struct {
    float flujo;         /**< Flujo volumétrico actual medido (L/min) */
    float setPoint;      /**< Flujo de consigna deseado (L/min) */
    float minFlujo;      /**< Rango mínimo calibrado del flujómetro (0.0 L/min) -> 4.0 mA */
    float maxFlujo;      /**< Rango máximo calibrado del flujómetro (100.0 L/min) -> 20.0 mA */
    float senal_mA;      /**< Señal analógica de corriente generada por el transmisor (4.0 - 20.0 mA) */
    float error;         /**< Desviación: error = setPoint - flujo (L/min) */
    float salidaBomba;   /**< Porcentaje de trabajo de la bomba o variador de frecuencia (0.0% a 100.0%) */
} LineaFlujo;

/**
 * @brief Escala el caudal medido (L/min) a lazo de corriente estándar industrial (4-20 mA).
 * @param l Puntero a la línea de flujo.
 * @return float Corriente generada por el transmisor de flujo en mA.
 */
float flujo_a_mA(LineaFlujo *l) {
    return 4.0f + ((l->flujo - l->minFlujo) / (l->maxFlujo - l->minFlujo)) * 16.0f;
}

/**
 * @brief Escala el porcentaje de trabajo del actuador (0-100%) a señal analógica de control (4-20 mA).
 * @param salida Porcentaje de velocidad o apertura (0.0% - 100.0%).
 * @return float Señal de corriente en mA.
 */
float salida_a_mA(float salida) {
    return 4.0f + (salida * 16.0f / 100.0f);
}

/**
 * @brief Algoritmo de Control ON/OFF con Banda Muerta (Histéresis) para bombeo simple.
 * @param l Puntero a la línea de flujo.
 * @details
 *  - Si el caudal supera los 65.0 L/min, se apaga la bomba (0%).
 *  - Si el caudal cae por debajo de 55.0 L/min, se enciende la bomba al 100%.
 *  - En el rango intermedio [55.0, 65.0], preserva su estado previo.
 */
void controlSencillo(LineaFlujo *l) {
    if (l->flujo > 65.0f) {
        l->salidaBomba = 0.0f;   // Apagar bomba
    } else if (l->flujo < 55.0f) {
        l->salidaBomba = 100.0f; // Encender bomba al 100%
    }
}

/**
 * @brief Algoritmo de Control Proporcional (P) continuo para Variador de Frecuencia (VFD).
 * @param l Puntero a la línea de flujo.
 * @param Kp Constante o ganancia proporcional.
 */
void controlProporcional(LineaFlujo *l, float Kp) {
    l->error = l->setPoint - l->flujo;
    l->salidaBomba = Kp * l->error;

    // Saturación física del variador de frecuencia (0 - 100%)
    if (l->salidaBomba > 100.0f) l->salidaBomba = 100.0f;
    if (l->salidaBomba < 0.0f)   l->salidaBomba = 0.0f;
}

int main(void) {
    // Configuración inicial de las tres líneas de flujo de la planta:
    // Formato: {flujo, setPoint, minFlujo, maxFlujo, senal_mA, error, salidaBomba}
    LineaFlujo lineaA = {20.0f, 60.0f, 0.0f, 100.0f, 4.0f, 0.0f, 0.0f}; // Agua de proceso
    LineaFlujo lineaB = {20.0f, 60.0f, 0.0f, 100.0f, 4.0f, 0.0f, 0.0f}; // Jarabe viscoso
    LineaFlujo lineaC = {20.0f, 60.0f, 0.0f, 100.0f, 4.0f, 0.0f, 0.0f}; // Retorno CIP

    float Kp_avanzado = 10.0f; // Ganancia para control proporcional en Retorno CIP

    printf("========================================================================================\n");
    printf("        SISTEMA DE CONTROL DE FLUJO INDUSTRIAL (SIMULACION CONTINUA - 500 ms)           \n");
    printf("========================================================================================\n\n");

    while (1) {
        // 1. Ejecución de los Algoritmos de Control
        controlSencillo(&lineaA);                  // Control ON/OFF para Línea A
        controlSencillo(&lineaB);                  // Control ON/OFF para Línea B
        controlProporcional(&lineaC, Kp_avanzado); // Control Proporcional para Línea C

        // 2. Conversión a Señales Analógicas (4-20 mA)
        lineaA.senal_mA = flujo_a_mA(&lineaA);
        lineaB.senal_mA = flujo_a_mA(&lineaB);
        lineaC.senal_mA = flujo_a_mA(&lineaC);

        // 3. Panel de Monitoreo HMI con Secuencias de Color ANSI
        printf(CYAN BOLD "========================================================================================\n" RESET);
        printf(CYAN BOLD "        SISTEMA DE CONTROL DE FLUJO INDUSTRIAL (SIMULACION CONTINUA - 500 ms)           \n" RESET);
        printf(CYAN BOLD "========================================================================================\n\n" RESET);

        printf(YELLOW "--- PANEL DE MONITOREO HMI ---\n" RESET);
        printf(BOLD "%-18s | %-13s | %-13s | %-10s | %-14s\n" RESET,
               "LINEA", "SETPOINT", "FLUJO (L/min)", "SENAL (mA)", "BOMBA (%)");
        printf("----------------------------------------------------------------------------------------\n");

        // Línea A (Agua)
        printf("%-18s | %13.1f | " GREEN "%13.2f" RESET " | %10.2f | ", 
               "Linea A (Agua)", lineaA.setPoint, lineaA.flujo, lineaA.senal_mA);
        if (lineaA.salidaBomba > 0.0f) printf(GREEN "%14.1f (ON)\n" RESET, lineaA.salidaBomba);
        else printf(RED "%14.1f (OFF)\n" RESET, lineaA.salidaBomba);

        // Línea B (Jarabe)
        printf("%-18s | %13.1f | " GREEN "%13.2f" RESET " | %10.2f | ", 
               "Linea B (Jarabe)", lineaB.setPoint, lineaB.flujo, lineaB.senal_mA);
        if (lineaB.salidaBomba > 0.0f) printf(GREEN "%14.1f (ON)\n" RESET, lineaB.salidaBomba);
        else printf(RED "%14.1f (OFF)\n" RESET, lineaB.salidaBomba);

        // Línea C (Retorno CIP Proporcional)
        printf("%-18s | %13.1f | " GREEN "%13.2f" RESET " | %10.2f | ", 
               "Linea C (CIP)", lineaC.setPoint, lineaC.flujo, lineaC.senal_mA);
        if (lineaC.salidaBomba > 80.0f)      printf(RED "%14.1f (MAX)\n" RESET, lineaC.salidaBomba);
        else if (lineaC.salidaBomba > 10.0f) printf(YELLOW "%14.1f (MID)\n" RESET, lineaC.salidaBomba);
        else                                 printf(GREEN "%14.1f (MIN)\n" RESET, lineaC.salidaBomba);

        printf("----------------------------------------------------------------------------------------\n\n");

        // 4. Simulación de la Dinámica Hidráulica de la Planta
        // Línea A: Agua de proceso (baja viscosidad, aceleración rápida)
        if (lineaA.salidaBomba > 0.0f) lineaA.flujo += 4.5f;
        lineaA.flujo -= 2.0f; // Pérdida de carga natural por fricción
        if (lineaA.flujo < 0.0f) lineaA.flujo = 0.0f;

        // Línea B: Jarabe viscoso (alta fricción, pérdida acelerada de flujo al parar la bomba)
        if (lineaB.salidaBomba > 0.0f) lineaB.flujo += 4.5f;
        lineaB.flujo -= 2.5f; 
        if (lineaB.flujo < 0.0f) lineaB.flujo = 0.0f;

        // Línea C: Retorno CIP (Bomba gobernada por VFD proporcional continuo)
        lineaC.flujo += (lineaC.salidaBomba * 0.05f); 
        lineaC.flujo -= 2.5f;
        if (lineaC.flujo < 0.0f) lineaC.flujo = 0.0f;

        SLEEP_MS(500); // Retardo periódico de 500 ms
    }

    return 0;
}
