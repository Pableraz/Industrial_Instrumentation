/**
 * @file main.c
 * @brief Sistema de Monitoreo y Control Automático de Presión en Redes Neumáticas Industriales.
 * @details Modela tres zonas de una red de aire comprimido (Línea de Suministro Principal con sensor
 *          piezorresistivo, Tanque Acumulador con sensor piezoeléctrico y Línea de Robótica con sensor diferencial).
 *          Integra algoritmos de control ON/OFF, control Proporcional P, transmisión analógica 4-20 mA
 *          y una interfaz de consola con visualización gráfica horizontal de la desviación respecto al SetPoint.
 * 
 * @institution Universidad Politécnica de Sinaloa (UPSIN)
 * @career Ingeniería Mecatrónica
 * @course Instrumentación Industrial - Corte 2 (Actividad 3)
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
 * @brief Estructura de datos para almacenar el estado físico y variables de instrumentación por zona neumática.
 */
typedef struct {
    float presion;       /**< Presión actual medida en la línea (bar) */
    float setPoint;      /**< Presión de consigna o deseada (bar) */
    float minPres;       /**< Rango inferior del sensor (0.0 bar) -> 4.0 mA */
    float maxPres;       /**< Rango superior del sensor (10.0 bar) -> 20.0 mA */
    float senal_mA;      /**< Señal analógica de corriente generada por el transmisor (4.0 - 20.0 mA) */
    float error;         /**< Desviación respecto al SetPoint: error = setPoint - presion (bar) */
    float usoCompresor;  /**< Salida de control del actuador o compresor (0.0% a 100.0%) */
} ZonaPresion;

/**
 * @brief Escala la presión física medida (bar) a corriente industrial (4-20 mA).
 * @param z Puntero a la zona neumática.
 * @return float Corriente en mA.
 */
float pres_a_mA(ZonaPresion *z) {
    return 4.0f + ((z->presion - z->minPres) / (z->maxPres - z->minPres)) * 16.0f;
}

/**
 * @brief Escala el porcentaje de modulación del actuador (0-100%) a corriente de control (4-20 mA).
 * @param uso Porcentaje de capacidad del compresor/válvula.
 * @return float Señal analógica en mA.
 */
float uso_a_mA(float uso) {
    return 4.0f + (uso * 16.0f / 100.0f);
}

/**
 * @brief Genera una barra gráfica en caracteres ASCII para mostrar visualmente la desviación respecto a la consigna.
 * @param z Puntero a la zona evaluada.
 * @param cadenaGrafica Arreglo donde se escribe la representación textual.
 * @param anchoTotal Ancho en caracteres de la gráfica horizontal.
 */
void graficarVariacion(ZonaPresion *z, char *cadenaGrafica, int anchoTotal) {
    int centro = anchoTotal / 2;          // Centro correspondiente al SetPoint '|'
    float dif = z->presion - z->setPoint; // > 0 hacia la derecha, < 0 hacia la izquierda
    float maxDif = 2.5f;                  // Desviación máxima representada a fondo de escala (bar)

    int pos = (int)((dif / maxDif) * centro);
    if (pos > centro)  pos = centro;
    if (pos < -centro) pos = -centro;

    for (int i = 0; i < anchoTotal; i++) {
        cadenaGrafica[i] = ' ';
    }
    cadenaGrafica[anchoTotal] = '\0';

    int target = centro + pos;

    if (pos > 0) { // Sobrepresión: desplazamiento hacia la derecha
        for (int i = centro; i < target; i++) {
            cadenaGrafica[i] = '=';
        }
        cadenaGrafica[target] = '>';
        cadenaGrafica[centro] = '|';
    } else if (pos < 0) { // Subpresión: desplazamiento hacia la izquierda
        for (int i = target + 1; i <= centro; i++) {
            cadenaGrafica[i] = '=';
        }
        cadenaGrafica[target] = '<';
        cadenaGrafica[centro] = '|';
    } else { // Presión exacta en el SetPoint
        cadenaGrafica[centro] = '|';
    }
}

/**
 * @brief Control ON/OFF con histéresis para compresores principales y tanques acumuladores.
 * @param z Puntero a la zona neumática.
 * @param limiteInferior Presión mínima para arranque del compresor (100%).
 * @param limiteSuperior Presión máxima de paro del compresor (0%).
 */
void controlOnOff(ZonaPresion *z, float limiteInferior, float limiteSuperior) {
    if (z->presion < limiteInferior) z->usoCompresor = 100.0f;
    if (z->presion > limiteSuperior) z->usoCompresor = 0.0f;
}

/**
 * @brief Control Proporcional (P) Puro para líneas neumáticas de alta precisión (Robótica).
 * @param z Puntero a la zona neumática.
 * @param Kp Ganancia proporcional.
 */
void controlProporcional(ZonaPresion *z, float Kp) {
    z->error = z->setPoint - z->presion;
    z->usoCompresor = Kp * z->error;

    // Saturación del elemento final de control
    if (z->usoCompresor > 100.0f) z->usoCompresor = 100.0f;
    if (z->usoCompresor < 0.0f)   z->usoCompresor = 0.0f;
}

int main(void) {
    // Configuración de las 3 zonas del sistema neumático:
    // Formato: {presion, setPoint, minPres, maxPres, senal_mA, error, usoCompresor}
    ZonaPresion zonaA = {0.0f, 7.5f, 0.0f, 10.0f, 4.0f, 0.0f, 0.0f}; // Suministro Principal (Piezorresistivo)
    ZonaPresion zonaB = {0.0f, 7.5f, 0.0f, 10.0f, 4.0f, 0.0f, 0.0f}; // Tanque de Almacenamiento (Piezoeléctrico)
    ZonaPresion zonaC = {0.0f, 6.0f, 0.0f, 10.0f, 4.0f, 0.0f, 0.0f}; // Línea de Robots (Diferencial)

    float Kp_zonaC = 25.0f; // Ganancia para control proporcional en robots

    printf("=====================================================================================================================\n");
    printf("        SISTEMA DE CONTROL DE PRESION INDUSTRIAL (SIMULACION CONTINUA - 500 ms)                                      \n");
    printf("=====================================================================================================================\n\n");

    while (1) {
        // 1. Ejecución de los Algoritmos de Control
        controlOnOff(&zonaA, 6.0f, 8.0f);       // Rango On-Off entre 6.0 bar y 8.0 bar
        controlOnOff(&zonaB, 6.0f, 8.0f);       // Rango On-Off entre 6.0 bar y 8.0 bar
        controlProporcional(&zonaC, Kp_zonaC); // Regulación modulada

        // 2. Conversión a señales estándar 4-20 mA
        zonaA.senal_mA = pres_a_mA(&zonaA);
        zonaB.senal_mA = pres_a_mA(&zonaB);
        zonaC.senal_mA = pres_a_mA(&zonaC);

        // 3. Impresión tabular en HMI
        printf("--- CICLO DE CONTROL DE PRESION ---\n");
        printf("%-18s | %-15s | %-14s | %-13s | %-10s | %-14s | %-13s\n",
               "ZONA", "SENSOR", "SETPOINT (bar)", "PRESION (bar)", "SENAL (mA)", "USO COMP. (%)", "ACTUADOR (mA)");
        printf("---------------------------------------------------------------------------------------------------------------------\n");

        printf("%-18s | %-15s | %14.1f | %13.2f | %10.2f | %14.1f | %13.2f\n",
               "Suministro Princ.", "Piezorresistivo", zonaA.setPoint, zonaA.presion, zonaA.senal_mA, zonaA.usoCompresor, uso_a_mA(zonaA.usoCompresor));

        printf("%-18s | %-15s | %14.1f | %13.2f | %10.2f | %14.1f | %13.2f\n",
               "Tanque Almacen.", "Piezoelectrico", zonaB.setPoint, zonaB.presion, zonaB.senal_mA, zonaB.usoCompresor, uso_a_mA(zonaB.usoCompresor));

        printf("%-18s | %-15s | %14.1f | %13.2f | %10.2f | %14.1f | %13.2f\n",
               "Linea Robots", "Diferencial", zonaC.setPoint, zonaC.presion, zonaC.senal_mA, zonaC.usoCompresor, uso_a_mA(zonaC.usoCompresor));

        printf("---------------------------------------------------------------------------------------------------------------------\n");

        // 4. Despliegue de barras horizontales de desviación
        char grafA[25], grafB[25], grafC[25];
        graficarVariacion(&zonaA, grafA, 21);
        graficarVariacion(&zonaB, grafB, 21);
        graficarVariacion(&zonaC, grafC, 21);

        printf("\n--- VARIACIONES DE PRESION RESPECTO AL SETPOINT ---\n");
        printf("%-18s [%-21s] (Presion: %5.2f / SP: %4.1f bar)\n", "Suministro Princ:", grafA, zonaA.presion, zonaA.setPoint);
        printf("%-18s [%-21s] (Presion: %5.2f / SP: %4.1f bar)\n", "Tanque Almacen.:",   grafB, zonaB.presion, zonaB.setPoint);
        printf("%-18s [%-21s] (Presion: %5.2f / SP: %4.1f bar)\n", "Linea Robots:",      grafC, zonaC.presion, zonaC.setPoint);
        printf("---------------------------------------------------------------------------------------------------------------------\n\n");

        // 5. Modelo dinámico de presurización y consumo neumático
        if (zonaA.usoCompresor > 0.0f) zonaA.presion += 0.8f;
        zonaA.presion -= 0.3f; // Fuga/Consumo de red
        if (zonaA.presion < 0.0f) zonaA.presion = 0.0f;

        if (zonaB.usoCompresor > 0.0f) zonaB.presion += 0.8f;
        zonaB.presion -= 0.3f;
        if (zonaB.presion < 0.0f) zonaB.presion = 0.0f;

        zonaC.presion += (zonaC.usoCompresor * 0.015f);
        zonaC.presion -= 0.2f; // Consumo continuo en herramentales robóticos
        if (zonaC.presion < 0.0f) zonaC.presion = 0.0f;

        SLEEP_MS(500); // Muestreo cada 500 ms
    }

    return 0;
}
