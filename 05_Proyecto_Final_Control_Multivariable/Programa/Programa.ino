/*
 * ======================================================================================
 * CONTROL DE PROCESO TERMICO (35 C - 40 C) + MODO MANUAL + 3 PITIDOS POR CAMBIO
 * ESP32-S3-N16R8 CAM + TFT ST7796S (LovyanGFX) + Encoder KY-040 + DS18B20 (GPIO 2)
 * ======================================================================================
 */

#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <OneWire.h>
#include <DallasTemperature.h>

// ======================================================================================
// 1. PINES (ESP32-S3-N16R8 CAM)
// ======================================================================================
#define PIN_PRESION         1   // ADC1_CH0 - Transductor 0-5 BAR (Divisor 1k / 2k)
#define PIN_TEMP_T2         2   // DS18B20 activo en GPIO 2 (pull-up 4.7k a 3.3V)
#define PIN_CAUDAL          5   // YF-S201 (divisor 1k / 2k -> pulsos)
#define PIN_TRIG            6   // HC-SR04 TRIG
#define PIN_ECHO            7   // HC-SR04 ECHO (divisor 1k / 2k)

#define PIN_BOMBA           8   // Bomba 12V DC
#define PIN_VALVULA         9   // Valvula solenoide 12V DC
#define PIN_SSR_CALOR       3   // Resistencia de inmersion via SSR + TIP41C
#define PIN_BUZZER          47  // Buzzer

#define PIN_ENC_CLK         15  // Encoder KY-040 CLK
#define PIN_ENC_DT          16  // Encoder KY-040 DT
#define PIN_ENC_SW          17  // Encoder KY-040 SW

#define PIN_TFT_CS          10
#define PIN_TFT_MOSI        11
#define PIN_TFT_SCLK        12
#define PIN_TFT_DC          13
#define PIN_TFT_RST         14
#define PIN_TFT_BL          21

// ======================================================================================
// 2. PARAMETROS DEL PROCESO Y CALIBRACION
// ======================================================================================
const bool RELAY_ACTIVE_LOW = true;  // Ajusta segun la logica de tus reles de bomba/valvula
const bool SSR_ACTIVE_LOW   = false; // TIP41C low-side: HIGH enciende SSR, LOW apaga

const float TEMP_ALTA_C = 40.0f; // > 40 C: apaga resistencia y enciende bomba + valvula
const float TEMP_BAJA_C = 35.0f; // < 35 C: apaga bomba + valvula y enciende resistencia

const float DIST_TANQUE_VACIO_CM = 25.0f;
const float DIST_TANQUE_LLENO_CM = 5.0f;
const float CALIB_PRESION_VMIN   = 0.33f;
const float CALIB_PRESION_VMAX   = 3.00f;
const float FACTOR_PULSOS_YFS201 = 7.5f;

// ======================================================================================
// 3. PANTALLA LOVYANGFX Y SENSOR DE TEMPERATURA (GPIO 2)
// ======================================================================================
OneWire oneWireT2(PIN_TEMP_T2);
DallasTemperature dsT2(&oneWireT2);

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796  _panel_instance;
  lgfx::Bus_SPI       _bus_instance;
  lgfx::Light_PWM     _light_instance;

public:
  LGFX(void) {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host    = SPI3_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 10000000;
      cfg.freq_read   = 4000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = false;
      cfg.dma_channel = 0;
      cfg.pin_sclk    = PIN_TFT_SCLK;
      cfg.pin_mosi    = PIN_TFT_MOSI;
      cfg.pin_miso    = -1;
      cfg.pin_dc      = PIN_TFT_DC;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs           = PIN_TFT_CS;
      cfg.pin_rst          = PIN_TFT_RST;
      cfg.pin_busy         = -1;
      cfg.panel_width      = 320;
      cfg.panel_height     = 480;
      cfg.offset_x         = 0;
      cfg.offset_y         = 0;
      cfg.offset_rotation  = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits  = 1;
      cfg.readable         = false;
      cfg.invert           = false;
      cfg.rgb_order        = false;
      cfg.dlen_16bit       = false;
      cfg.bus_shared       = false;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl      = PIN_TFT_BL;
      cfg.invert      = false;
      cfg.freq        = 44100;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }
    setPanel(&_panel_instance);
  }
};

LGFX tft;

#define COL_BG        0x0842
#define COL_PANEL     0x18C6
#define COL_BORDER    0x31A6
#define COL_HEADER    0x01B0
#define COL_TEXT      0xFFFF
#define COL_MUTED     0x9E79
#define COL_CYAN      0x03FF
#define COL_WARM      0xFD20
#define COL_COOL      0x07FF
#define COL_GREEN     0x07E0
#define COL_SEL       0xFFE0
#define COL_OFF_TXT   0x8410

// Lecturas de sensores
float valTempC = -127.0f;
float valPresionBAR = 0.0f;
float valCaudalLPM = 0.0f;
float valDistanciaCM = -1.0f;
float valNivelPct = 0.0f;

// Modos y estados del proceso
bool procesoActivo = false; // Inicia apagado al energizar
bool modoManual = false;    // true cuando el usuario opera manualmente desde el menu
bool faseEnfriar = false;   // false = calentando (SSR ON), true = enfriando/circulando (Bomba+Valvula ON)

bool estadoBomba = false;
bool estadoValvula = false;
bool estadoCalor = false;
bool estadoBuzzerManual = false;

// Control no bloqueante de 3 pitidos rapidos por cambio de actuador
int pitidosRestantes = 0;
bool buzzerPinEnAlto = false;
unsigned long tCambioBuzzer = 0;
const unsigned long DURACION_PITIDO_MS = 55;
const unsigned long PAUSA_PITIDO_MS  = 55;

// Menu encoder
int menuSeleccion = 0;
int prevMenuSeleccion = -1;
const int TOTAL_OPCIONES = 6;

volatile unsigned long contadorPulsosCaudal = 0;
volatile int contadorEncoder = 0;
volatile unsigned long tUltimaIntEnc = 0;

// ======================================================================================
// 4. INTERRUPCIONES
// ======================================================================================
void IRAM_ATTR isrCaudal() {
  contadorPulsosCaudal++;
}

void IRAM_ATTR isrEncoder() {
  unsigned long ahora = millis();
  if (ahora - tUltimaIntEnc > 4) {
    if (digitalRead(PIN_ENC_DT) != digitalRead(PIN_ENC_CLK)) {
      contadorEncoder++;
    } else {
      contadorEncoder--;
    }
    tUltimaIntEnc = ahora;
  }
}

// ======================================================================================
// 5. BUZZER (3 PITIDOS RAPIDOS AL CAMBIAR DE ESTADO)
// ======================================================================================
void dispararTresPitidos() {
  pitidosRestantes = 3;
  buzzerPinEnAlto = true;
  tCambioBuzzer = millis();
  digitalWrite(PIN_BUZZER, HIGH);
}

void actualizarBuzzerNoBloqueante() {
  if (pitidosRestantes <= 0) {
    digitalWrite(PIN_BUZZER, estadoBuzzerManual ? HIGH : LOW);
    buzzerPinEnAlto = estadoBuzzerManual;
    return;
  }

  unsigned long ahora = millis();
  if (buzzerPinEnAlto) {
    if (ahora - tCambioBuzzer >= DURACION_PITIDO_MS) {
      digitalWrite(PIN_BUZZER, LOW);
      buzzerPinEnAlto = false;
      tCambioBuzzer = ahora;
      pitidosRestantes--;
    }
  } else {
    if (ahora - tCambioBuzzer >= PAUSA_PITIDO_MS) {
      digitalWrite(PIN_BUZZER, HIGH);
      buzzerPinEnAlto = true;
      tCambioBuzzer = ahora;
    }
  }
}

// ======================================================================================
// 6. CONTROL DE ACTUADORES Y CICLO AUTOMATICO (35 C - 40 C)
// ======================================================================================
uint8_t nivelPinRele(bool encender) {
  if (RELAY_ACTIVE_LOW) {
    return encender ? LOW : HIGH;
  }
  return encender ? HIGH : LOW;
}

bool setBomba(bool on, bool alertarCambio) {
  bool cambio = (estadoBomba != on);
  estadoBomba = on;
  digitalWrite(PIN_BOMBA, nivelPinRele(on));
  if (cambio && alertarCambio) dispararTresPitidos();
  return cambio;
}

bool setValvula(bool on, bool alertarCambio) {
  bool cambio = (estadoValvula != on);
  estadoValvula = on;
  digitalWrite(PIN_VALVULA, nivelPinRele(on));
  if (cambio && alertarCambio) dispararTresPitidos();
  return cambio;
}

bool setCalor(bool on, bool alertarCambio) {
  bool cambio = (estadoCalor != on);
  estadoCalor = on;
  digitalWrite(PIN_SSR_CALOR, SSR_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW));
  if (cambio && alertarCambio) dispararTresPitidos();
  return cambio;
}

void apagarTodosLosActuadores(bool alertarCambio) {
  bool c1 = setCalor(false, false);
  bool c2 = setBomba(false, false);
  bool c3 = setValvula(false, false);
  estadoBuzzerManual = false;
  if (alertarCambio && (c1 || c2 || c3)) {
    dispararTresPitidos();
  }
}

void ejecutarCicloProceso() {
  if (!procesoActivo || modoManual) return;
  if (valTempC <= -100.0f) return; // Ignora lectura invalida de sensor desconectado

  if (!faseEnfriar) {
    // Etapa de calentamiento: resistencia ON, bomba y valvula OFF hasta superar 40 C
    if (valTempC > TEMP_ALTA_C) {
      faseEnfriar = true;
      setCalor(false, false);
      setBomba(true, false);
      setValvula(true, false);
      dispararTresPitidos();
    } else {
      bool cCalor = setCalor(true, false);
      bool cBomba = setBomba(false, false);
      bool cValv  = setValvula(false, false);
      if (cCalor || cBomba || cValv) dispararTresPitidos();
    }
  } else {
    // Etapa de enfriamiento/recirculacion: bomba y valvula ON, resistencia OFF hasta bajar de 35 C
    if (valTempC < TEMP_BAJA_C) {
      faseEnfriar = false;
      setBomba(false, false);
      setValvula(false, false);
      setCalor(true, false);
      dispararTresPitidos();
    } else {
      bool cCalor = setCalor(false, false);
      bool cBomba = setBomba(true, false);
      bool cValv  = setValvula(true, false);
      if (cCalor || cBomba || cValv) dispararTresPitidos();
    }
  }
}

// ======================================================================================
// 7. LECTURA DE SENSORES (SOLO MONITOREO; NO INTERVIENEN EN EL PROCESO)
// ======================================================================================
void leerPresion() {
  uint32_t mv = analogReadMilliVolts(PIN_PRESION);
  float volts = (mv / 1000.0f) * 3.0f;
  float bar = ((volts - CALIB_PRESION_VMIN) / (CALIB_PRESION_VMAX - CALIB_PRESION_VMIN)) * 5.0f;
  if (bar < 0.0f) bar = 0.0f;
  if (bar > 5.0f) bar = 5.0f;
  valPresionBAR = bar;
}

void leerDistanciaYNivel() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duracion = pulseIn(PIN_ECHO, HIGH, 20000);
  if (duracion == 0) {
    valDistanciaCM = -1.0f;
    valNivelPct = 0.0f;
    return;
  }
  valDistanciaCM = (duracion * 0.0343f) / 2.0f;
  float pct = ((DIST_TANQUE_VACIO_CM - valDistanciaCM) / (DIST_TANQUE_VACIO_CM - DIST_TANQUE_LLENO_CM)) * 100.0f;
  if (pct < 0.0f) pct = 0.0f;
  if (pct > 100.0f) pct = 100.0f;
  valNivelPct = pct;
}

void leerCaudal() {
  static unsigned long tUlt = 0;
  unsigned long ahora = millis();
  unsigned long dt = ahora - tUlt;
  if (dt >= 500) {
    noInterrupts();
    unsigned long p = contadorPulsosCaudal;
    contadorPulsosCaudal = 0;
    interrupts();

    valCaudalLPM = (float)p / (FACTOR_PULSOS_YFS201 * (dt / 1000.0f));
    tUlt = ahora;
  }
}

// ======================================================================================
// 8. INTERFAZ HMI (LOVYANGFX)
// ======================================================================================
void dibujarBaseHMI() {
  tft.fillScreen(COL_BG);

  tft.fillRect(0, 0, 480, 30, COL_HEADER);
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextColor(COL_TEXT, COL_HEADER);
  tft.setTextDatum(middle_left);
  tft.drawString("CONTROL TERMICO (35-40 C) Y MODO MANUAL", 10, 15);

  tft.fillRoundRect(8, 36, 150, 74, 5, COL_PANEL);
  tft.fillRoundRect(165, 36, 150, 74, 5, COL_PANEL);
  tft.fillRoundRect(322, 36, 150, 74, 5, COL_PANEL);

  tft.fillRoundRect(8, 115, 226, 62, 5, COL_PANEL);
  tft.fillRoundRect(240, 115, 232, 62, 5, COL_PANEL);

  tft.fillRoundRect(8, 182, 464, 132, 5, COL_PANEL);
  tft.drawRoundRect(8, 182, 464, 132, 5, COL_BORDER);

  tft.setFont(&fonts::FreeSans9pt7b);
  tft.setTextColor(COL_MUTED, COL_PANEL);
  tft.drawString("TEMP (GPIO 2)", 14, 46);
  tft.drawString("PRESION (GPIO 1)", 171, 46);
  tft.drawString("CAUDAL (GPIO 5)", 328, 46);
  tft.drawString("ETAPA DEL PROCESO", 14, 125);
  tft.drawString("NIVEL / DISTANCIA", 246, 125);
}

void actualizarSensoresHMI() {
  char buf[36];
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextDatum(middle_left);

  tft.setTextPadding(136);
  if (valTempC <= -100.0f) {
    tft.setTextColor(COL_OFF_TXT, COL_PANEL);
    snprintf(buf, sizeof(buf), "SIN SENSOR");
  } else {
    tft.setTextColor(valTempC > TEMP_ALTA_C ? COL_WARM : COL_COOL, COL_PANEL);
    snprintf(buf, sizeof(buf), "%.1f C", valTempC);
  }
  tft.drawString(buf, 14, 76);

  tft.setTextPadding(136);
  tft.setTextColor(COL_CYAN, COL_PANEL);
  snprintf(buf, sizeof(buf), "%.2f bar", valPresionBAR);
  tft.drawString(buf, 171, 76);

  tft.setTextPadding(136);
  tft.setTextColor(COL_GREEN, COL_PANEL);
  snprintf(buf, sizeof(buf), "%.1f L/m", valCaudalLPM);
  tft.drawString(buf, 328, 76);

  tft.setTextPadding(212);
  if (modoManual) {
    tft.setTextColor(COL_SEL, COL_PANEL);
    snprintf(buf, sizeof(buf), "MODO MANUAL");
  } else if (!procesoActivo) {
    tft.setTextColor(COL_OFF_TXT, COL_PANEL);
    snprintf(buf, sizeof(buf), "DETENIDO (OFF)");
  } else if (faseEnfriar) {
    tft.setTextColor(COL_CYAN, COL_PANEL);
    snprintf(buf, sizeof(buf), ">40C: BOM+VAL ON");
  } else {
    tft.setTextColor(COL_WARM, COL_PANEL);
    snprintf(buf, sizeof(buf), "<35C: RESIST ON");
  }
  tft.drawString(buf, 14, 152);

  tft.setTextPadding(218);
  tft.setTextColor(COL_GREEN, COL_PANEL);
  if (valDistanciaCM < 0.0f) {
    snprintf(buf, sizeof(buf), "SIN ECO");
  } else {
    snprintf(buf, sizeof(buf), "%.0f%% (%.1fcm)", valNivelPct, valDistanciaCM);
  }
  tft.drawString(buf, 246, 152);

  tft.setTextPadding(0);
}

void dibujarRenglonMenu(int i, bool sel) {
  int y = 195 + (i * 20);
  uint16_t bg = sel ? COL_HEADER : COL_PANEL;

  tft.fillRect(12, y - 9, 456, 18, bg);
  tft.setFont(&fonts::FreeSansBold9pt7b);
  tft.setTextDatum(middle_left);

  char linea[72];
  if (i == 0) {
    tft.setTextColor(sel ? COL_SEL : (procesoActivo && !modoManual ? COL_GREEN : COL_OFF_TXT), bg);
    snprintf(linea, sizeof(linea), "%s1. Proceso Auto (35-40C): %s", sel ? "> " : "  ", (procesoActivo && !modoManual) ? "ON" : "OFF");
  } else if (i == 1) {
    tft.setTextColor(sel ? COL_SEL : (modoManual ? COL_CYAN : COL_OFF_TXT), bg);
    snprintf(linea, sizeof(linea), "%s2. Modo Manual: %s", sel ? "> " : "  ", modoManual ? "ACTIVO" : "INACTIVO");
  } else if (i == 2) {
    tft.setTextColor(sel ? COL_SEL : (estadoCalor ? COL_WARM : COL_OFF_TXT), bg);
    snprintf(linea, sizeof(linea), "%s3. Resistencia SSR (GPIO 3): %s", sel ? "> " : "  ", estadoCalor ? "ON" : "OFF");
  } else if (i == 3) {
    tft.setTextColor(sel ? COL_SEL : (estadoBomba ? COL_GREEN : COL_OFF_TXT), bg);
    snprintf(linea, sizeof(linea), "%s4. Bomba (GPIO 8): %s", sel ? "> " : "  ", estadoBomba ? "ON" : "OFF");
  } else if (i == 4) {
    tft.setTextColor(sel ? COL_SEL : (estadoValvula ? COL_GREEN : COL_OFF_TXT), bg);
    snprintf(linea, sizeof(linea), "%s5. Valvula (GPIO 9): %s", sel ? "> " : "  ", estadoValvula ? "ON" : "OFF");
  } else {
    tft.setTextColor(sel ? COL_SEL : (estadoBuzzerManual ? COL_CYAN : COL_OFF_TXT), bg);
    snprintf(linea, sizeof(linea), "%s6. Buzzer Manual (GPIO 47): %s", sel ? "> " : "  ", estadoBuzzerManual ? "ON" : "OFF");
  }

  tft.drawString(linea, 16, y);
}

void actualizarMenuHMI(bool forzarTodo) {
  if (forzarTodo || prevMenuSeleccion < 0) {
    for (int i = 0; i < TOTAL_OPCIONES; i++) {
      dibujarRenglonMenu(i, i == menuSeleccion);
    }
    prevMenuSeleccion = menuSeleccion;
    return;
  }

  if (menuSeleccion != prevMenuSeleccion) {
    dibujarRenglonMenu(prevMenuSeleccion, false);
    dibujarRenglonMenu(menuSeleccion, true);
    prevMenuSeleccion = menuSeleccion;
  }
}

// ======================================================================================
// 9. SETUP Y LOOP
// ======================================================================================
void setup() {
  // Asegurar estado APAGADO al energizar
  digitalWrite(PIN_BOMBA, nivelPinRele(false));
  digitalWrite(PIN_VALVULA, nivelPinRele(false));
  digitalWrite(PIN_SSR_CALOR, SSR_ACTIVE_LOW ? HIGH : LOW);
  digitalWrite(PIN_BUZZER, LOW);

  pinMode(PIN_BOMBA, OUTPUT);
  pinMode(PIN_VALVULA, OUTPUT);
  pinMode(PIN_SSR_CALOR, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  apagarTodosLosActuadores(false);

  analogSetPinAttenuation(PIN_PRESION, ADC_11db);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_CAUDAL, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_CAUDAL), isrCaudal, RISING);

  pinMode(PIN_ENC_CLK, INPUT_PULLUP);
  pinMode(PIN_ENC_DT, INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_CLK), isrEncoder, CHANGE);

  dsT2.begin();
  dsT2.setResolution(11);
  dsT2.setWaitForConversion(false);
  dsT2.requestTemperatures();

  tft.init();
  tft.setRotation(1);
  tft.setBrightness(255);

  dibujarBaseHMI();
  actualizarMenuHMI(true);
  actualizarSensoresHMI();
}

void loop() {
  // 1. Actualizar secuencia de 3 pitidos del buzzer sin bloquear
  actualizarBuzzerNoBloqueante();

  // 2. Giro del encoder
  static int ultPaso = 0;
  int pasoActual = contadorEncoder;
  if (pasoActual != ultPaso) {
    if (pasoActual > ultPaso) {
      menuSeleccion = (menuSeleccion + 1) % TOTAL_OPCIONES;
    } else {
      menuSeleccion = (menuSeleccion - 1 + TOTAL_OPCIONES) % TOTAL_OPCIONES;
    }
    ultPaso = pasoActual;
    actualizarMenuHMI(false);
  }

  // 3. Pulsacion del encoder SW
  static bool prevSW = HIGH;
  static unsigned long tUltSW = 0;
  bool actSW = digitalRead(PIN_ENC_SW);

  if (actSW == LOW && prevSW == HIGH && (millis() - tUltSW > 200)) {
    tUltSW = millis();
    switch (menuSeleccion) {
      case 0: // Iniciar / Detener Proceso Automatico (35 C - 40 C)
        modoManual = false;
        procesoActivo = !procesoActivo;
        if (procesoActivo) {
          faseEnfriar = (valTempC > -100.0f && valTempC > TEMP_ALTA_C);
          ejecutarCicloProceso();
          dispararTresPitidos();
        } else {
          apagarTodosLosActuadores(true);
        }
        break;

      case 1: // Alternar Modo Manual
        modoManual = !modoManual;
        if (modoManual) {
          procesoActivo = false;
          apagarTodosLosActuadores(true);
        } else {
          apagarTodosLosActuadores(true);
        }
        break;

      case 2: // Resistencia SSR manual
        modoManual = true;
        procesoActivo = false;
        setCalor(!estadoCalor, true);
        break;

      case 3: // Bomba manual
        modoManual = true;
        procesoActivo = false;
        setBomba(!estadoBomba, true);
        break;

      case 4: // Valvula manual
        modoManual = true;
        procesoActivo = false;
        setValvula(!estadoValvula, true);
        break;

      case 5: // Buzzer manual
        modoManual = true;
        procesoActivo = false;
        estadoBuzzerManual = !estadoBuzzerManual;
        pitidosRestantes = 0;
        digitalWrite(PIN_BUZZER, estadoBuzzerManual ? HIGH : LOW);
        break;
    }
    actualizarMenuHMI(true);
    actualizarSensoresHMI();
  }
  prevSW = actSW;

  // 4. Lectura periodica de sensores y evaluacion del ciclo automatico
  static unsigned long tSens = 0;
  if (millis() - tSens >= 350) {
    tSens = millis();

    valTempC = dsT2.getTempCByIndex(0);
    dsT2.requestTemperatures();

    leerPresion();
    leerDistanciaYNivel();
    leerCaudal();

    bool cAntes = estadoCalor;
    bool bAntes = estadoBomba;
    bool vAntes = estadoValvula;

    ejecutarCicloProceso();

    actualizarSensoresHMI();
    if (cAntes != estadoCalor || bAntes != estadoBomba || vAntes != estadoValvula) {
      actualizarMenuHMI(true);
    }
  }
}
