/* ============================================================
   ZAPPER CLARK / RIFE — Arduino Nano (ATmega328P)  v5.9.4
   - FIX: Reloj a 16 MHz (frecuencias exactas)
   - FIX: Límite de 1 MHz (permite barridos de virus de 600-700kHz)
   - NUEVO: Lógica de Relé en Pin D7 (PWM primero, Relé después)
   ============================================================ */

#include <LiquidCrystal.h>

// ============================================================
// 1. DEFINICIÓN DE PINES
// ============================================================
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);
const uint8_t PIN_SALIDA = 9;   // OC1A - Timer1 (PWM)
const uint8_t PIN_BUZZER = 8;   // Buzzer activo 5V
const uint8_t PIN_RELE   = 7;   // Relé de salida

// ============================================================
// 2. ESTRUCTURAS Y CLASES
// ============================================================
class Boton {
  private:
    uint8_t pin;
    bool estadoActual, estadoAnterior, repitiendo;
    unsigned long tiempoUltimoCambio, tiempoPresionado;
    static const unsigned long DEBOUNCE_MS = 50; 
    static const unsigned long REPEAT_DELAY_MS = 400;
    static const unsigned long REPEAT_RATE_MS = 100;

  public:
    Boton(uint8_t p) : pin(p), estadoActual(HIGH), estadoAnterior(HIGH), repitiendo(false),
                       tiempoUltimoCambio(0), tiempoPresionado(0) {}
    void iniciar() { pinMode(pin, INPUT_PULLUP); }
    bool presionado() {
      bool lectura = digitalRead(pin);
      unsigned long ahora = millis();
      if (lectura != estadoAnterior) tiempoUltimoCambio = ahora;
      if ((ahora - tiempoUltimoCambio) > DEBOUNCE_MS) {
        if (lectura != estadoActual) {
          estadoActual = lectura;
          if (estadoActual == LOW) {
            tiempoPresionado = ahora; repitiendo = false; estadoAnterior = lectura; return true;
          }
        }
      }
      if (estadoActual == LOW) {
        unsigned long duracion = ahora - tiempoPresionado;
        if (!repitiendo && duracion > REPEAT_DELAY_MS) { repitiendo = true; tiempoPresionado = ahora; return true; }
        if (repitiendo && duracion > REPEAT_RATE_MS) { tiempoPresionado = ahora; return true; }
      }
      estadoAnterior = lectura; return false;
    }
};

struct ProtocoloRAM {
  uint32_t freqInicio;
  uint32_t freqFin;
  uint8_t  minutosON;
  uint8_t  minutosOFF;
  uint8_t  repeticiones;
};

struct Protocolo {
  const char* nombre;
  uint32_t freqInicio;
  uint32_t freqFin;
  uint8_t  minutosON;
  uint8_t  minutosOFF;
  uint8_t  repeticiones;
};

struct LineaScroll {
  char buffer[40];
  uint8_t len, offset;
  unsigned long ultimoPaso, tiempoPausa;
  bool enPausaInicial, enPausaFinal;
};

// ============================================================
// 3. VARIABLES GLOBALES
// ============================================================
Boton btnSelect(A0), btnUp(A1), btnDown(A2), btnLeft(A3), btnRight(A4), btnBack(A5);

const Protocolo programas[] = {
  {"1. Clark Clasico",       30000UL,       0UL, 7, 20, 3},
  {"2. Frec Base Clark",      2500UL,       0UL, 7, 20, 3},
  {"3. Mantenimiento",       30000UL,       0UL, 7,  0, 1},
  {"4. Barrido Parasitos",  100000UL,  500000UL, 20, 0, 1},
  {"5. Barrido Gusanos",    350000UL,  450000UL, 20, 0, 1},
  {"6. Fasciolopsis",       434000UL,       0UL, 10, 0, 1},
  {"7. Protocolo Lyme",     378000UL,  382000UL, 15, 0, 1},
  {"8. Adenovirus",         393000UL,       0UL, 5,  0, 1},
  {"9. Barrido Bacterias",  300000UL,  500000UL, 20, 0, 1},
  {"10. Barrido Virus",     600000UL,  700000UL, 20, 0, 1},
  {"11. Barrido Hongos",     80000UL,  140000UL, 20, 0, 1},
  {"12. Estreptococo",         880UL,       0UL, 5,  0, 1},
  {"13. Estafilococo",         728UL,       0UL, 5,  0, 1},
  {"14. Candida",              416UL,       0UL, 10, 0, 1},
  {"15. Curalotodo",           800UL,       0UL, 10, 0, 1},
  {"16. Limpieza General",   30000UL,  500000UL, 22, 0, 1},
  {"17. Cancer Base Clark", 434000UL,       0UL, 7, 20, 3},
  {"18. Barrido Cancer",      2128UL,   10000UL, 30, 0, 1},
  {"19. Carcinoma BX",        2128UL,       0UL, 20, 0, 1},
  {"20. Linfoma Hodgkin",      632UL,       0UL, 30, 0, 1},
  {"21. Sarcoma Rife",        2008UL,       0UL, 20, 0, 1},
  {"22. Leucemia Rife",       1120UL,       0UL, 20, 0, 1},
  {"23. Melanoma Rife",        727UL,       0UL, 20, 0, 1},
  {"24. Colicos Digest",        72UL,       0UL, 5,  0, 1},
  {"25. Dolor Garganta",       880UL,       0UL, 5,  0, 1},
  {"26. Sinusitis/Cabeza",     784UL,       0UL, 5,  0, 1},
  {"27. Metales Pesados",    10000UL,   20000UL, 15, 0, 1},
  {"28. Inflamacion Rife",    2720UL,       0UL, 10, 0, 1},
  {"29. Artritis Rife",      10000UL,       0UL, 10, 0, 1},
  {"30. Dolor General",       3000UL,       0UL, 10, 0, 1}
};

const uint8_t TOTAL_PROGRAMAS = sizeof(programas) / sizeof(programas[0]);
const uint8_t TOTAL_ITEMS     = TOTAL_PROGRAMAS + 1;

LineaScroll ls0;
char linea1[20];
const unsigned long SCROLL_INTERVALO  = 350;
const unsigned long PAUSA_INICIAL_MS  = 1500;
const unsigned long PAUSA_FINAL_MS    = 1500;

unsigned int beepsRestantes = 0;
unsigned long duracionBeep = 0, duracionPausa = 300, tiempoCambioBuzzer = 0;
bool estadoBuzzer = LOW;
unsigned long tiempoUltimoClick = 0;

enum Estado { MENU, EJECUTANDO, MODO_MANUAL, MANUAL_EJECUTANDO };
Estado estadoActual = MENU;
enum FaseEjecucion { FASE_ON, FASE_OFF, FASE_TERMINADO };
FaseEjecucion faseActual = FASE_ON;

uint8_t indiceMenu = 0, programaSeleccionado = 0, cicloActual = 0;
int8_t  ultimoIndiceDibujado = -1;
int8_t  ultimoCampoDibujado = -1;
ProtocoloRAM protoActual;

unsigned long tiempoInicioFase = 0, duracionFaseMs = 0;
unsigned long tiempoInicioBarrido = 0, duracionBarridoMs = 0;
unsigned long ultimoDibujoManual = 0;

uint32_t freqActual = 0, freqObjetivoInicio = 0, freqObjetivoFin = 0;
uint32_t manualFreq = 30000UL;
uint8_t  manualMinutos = 10, campoManual = 0;
uint8_t  indicePaso = 1; 
unsigned long ultimaActualizacionLCD = 0;

// ============================================================
// 4. FUNCIONES AUXILIARES
// ============================================================
void leerNombre(uint8_t idx, char* destino) {
  if (idx < TOTAL_PROGRAMAS) strcpy(destino, programas[idx].nombre);
  else strcpy(destino, "31. Modo Manual");
}

void leerProtocolo(uint8_t idx, ProtocoloRAM &p) {
  p.freqInicio   = programas[idx].freqInicio;
  p.freqFin      = programas[idx].freqFin;
  p.minutosON    = programas[idx].minutosON;
  p.minutosOFF   = programas[idx].minutosOFF;
  p.repeticiones = programas[idx].repeticiones;
}

void sonarBeeps(unsigned int cantidad, unsigned long duracion) {
  if (cantidad == 0) return;
  beepsRestantes = cantidad; duracionBeep = duracion;
  digitalWrite(PIN_BUZZER, HIGH); estadoBuzzer = HIGH; tiempoCambioBuzzer = millis();
}

void sonarClick() {
  if (millis() - tiempoUltimoClick >= 200) {
    tiempoUltimoClick = millis();
    if (beepsRestantes == 0 && estadoBuzzer == LOW) {
      digitalWrite(PIN_BUZZER, HIGH); estadoBuzzer = HIGH;
      duracionBeep = 30; beepsRestantes = 0; tiempoCambioBuzzer = millis();
    }
  }
}

void actualizarBuzzer() {
  if (beepsRestantes == 0 && estadoBuzzer == LOW) return;
  unsigned long ahora = millis();
  if (estadoBuzzer == HIGH) {
    if (ahora - tiempoCambioBuzzer >= duracionBeep) {
      digitalWrite(PIN_BUZZER, LOW); estadoBuzzer = LOW; tiempoCambioBuzzer = ahora;
      if (beepsRestantes > 0) beepsRestantes--;
    }
  } else {
    if (beepsRestantes > 0) {
      if (ahora - tiempoCambioBuzzer >= duracionPausa) {
        digitalWrite(PIN_BUZZER, HIGH); estadoBuzzer = HIGH; tiempoCambioBuzzer = ahora;
      }
    }
  }
}

// ============================================================
// 5. TIMER1 (16 MHZ, LÍMITE 1 MHZ)
// ============================================================
void configurarTimer1() {
  pinMode(PIN_SALIDA, OUTPUT);
  TCCR1A = _BV(COM1A1) | _BV(WGM11);
  TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS10);
}

void setFrecuencia(uint32_t freqHz) {
  if (freqHz < 1) freqHz = 1;
  if (freqHz > 1000000UL) freqHz = 1000000UL;

  uint16_t prescaler = 1;
  uint8_t  csBits = _BV(CS10);

  if      (freqHz < 122)   { prescaler = 1024; csBits = _BV(CS12) | _BV(CS10); }
  else if (freqHz < 977)   { prescaler = 256;  csBits = _BV(CS12); }
  else if (freqHz < 3907)  { prescaler = 64;   csBits = _BV(CS11) | _BV(CS10); }
  else if (freqHz < 15625) { prescaler = 8;    csBits = _BV(CS11); }

  uint32_t reloj = 16000000UL / prescaler; 
  uint32_t icr = (reloj / freqHz) - 1;
  
  if (icr < 3) icr = 3;
  if (icr > 65535) icr = 65535;

  TCCR1B = (TCCR1B & 0xF8) | csBits;
  ICR1  = (uint16_t)icr;
  OCR1A = ICR1 / 2;
  freqActual = freqHz;
}

void detenerSalida() {
  TCCR1A = 0; TCCR1B = 0;
  digitalWrite(PIN_SALIDA, LOW); pinMode(PIN_SALIDA, OUTPUT);
}

// ============================================================
// 6. MENÚ Y SCROLL
// ============================================================
void prepararBuffersMenu() {
  char nombre0[32]; leerNombre(indiceMenu, nombre0);
  ls0.buffer[0] = '>'; strcpy(&ls0.buffer[1], nombre0); strcat(ls0.buffer, "   ");
  ls0.len = strlen(ls0.buffer); ls0.offset = 0;
  ls0.ultimoPaso = millis(); ls0.tiempoPausa = millis();
  ls0.enPausaInicial = true; ls0.enPausaFinal = false;

  char nombre1[32]; uint8_t sig = (indiceMenu + 1) % TOTAL_ITEMS;
  leerNombre(sig, nombre1);
  linea1[0] = ' '; strncpy(&linea1[1], nombre1, 18); linea1[19] = '\0';
  uint8_t l = strlen(linea1); while (l < 16) linea1[l++] = ' '; linea1[16] = '\0';
}

bool actualizarScroll(LineaScroll &ls) {
  if (ls.len <= 16) return false;
  unsigned long ahora = millis();
  if (ahora - ls.ultimoPaso < SCROLL_INTERVALO) return false;
  ls.ultimoPaso = ahora;
  if (ls.enPausaInicial) {
    if (ahora - ls.tiempoPausa >= PAUSA_INICIAL_MS) { ls.enPausaInicial = false; ls.offset++; return true; }
    return false;
  }
  if (ls.enPausaFinal) {
    if (ahora - ls.tiempoPausa >= PAUSA_FINAL_MS) { ls.offset = 0; ls.enPausaInicial = true; ls.enPausaFinal = false; ls.tiempoPausa = ahora; return true; }
    return false;
  }
  ls.offset++;
  if (ls.offset + 16 >= ls.len) { ls.enPausaFinal = true; ls.tiempoPausa = ahora; }
  return true;
}

void dibujarLineaConScroll(const LineaScroll &ls, uint8_t fila) {
  lcd.setCursor(0, fila);
  for (uint8_t i = 0; i < 16; i++) {
    uint8_t idx = ls.offset + i;
    lcd.print(idx < ls.len ? ls.buffer[idx] : ' ');
  }
}

void dibujarLineaEstatica(const char* txt, uint8_t fila) {
  lcd.setCursor(0, fila);
  for (uint8_t i = 0; i < 16; i++) lcd.print(txt[i] ? txt[i] : ' ');
}

// ============================================================
// 7. EJECUCIÓN DE PROTOCOLOS (CON LÓGICA DE RELÉ)
// ============================================================
void iniciarProtocolo(uint8_t idx) {
  leerProtocolo(idx, protoActual);
  cicloActual = 0; faseActual = FASE_ON;
  tiempoInicioFase = millis();
  duracionFaseMs = (unsigned long)protoActual.minutosON * 60000UL;
  sonarBeeps(1, 1000); 

  // 1° PRENDEMOS EL PWM
  if (protoActual.freqFin > protoActual.freqInicio && protoActual.freqFin != 0) {
    freqObjetivoInicio = protoActual.freqInicio;
    freqObjetivoFin = protoActual.freqFin;
    duracionBarridoMs = duracionFaseMs;
    tiempoInicioBarrido = millis();
    configurarTimer1();
    setFrecuencia(protoActual.freqInicio);
  } else {
    freqObjetivoInicio = protoActual.freqInicio; 
    freqObjetivoFin = 0;
    configurarTimer1();
    setFrecuencia(protoActual.freqInicio);
  }

  // 2° ESPERAMOS 20ms A QUE SE ESTABILICE
  delay(20);

  // 3° CERRAMOS EL RELÉ
  digitalWrite(PIN_RELE, HIGH);
}

void actualizarLCDEjecucion() {
  if (millis() - ultimaActualizacionLCD < 500) return;
  ultimaActualizacionLCD = millis();
  lcd.clear(); lcd.setCursor(0, 0);

  if (faseActual == FASE_TERMINADO) {
    lcd.print("PROTOCOLO OK"); lcd.setCursor(0, 1); lcd.print("Presione BACK"); return;
  }

  lcd.print("F:");
  if (freqActual >= 1000) {
    lcd.print(freqActual / 1000);
    lcd.print("kHz");
  } else {
    lcd.print(freqActual);
    lcd.print("Hz");
  }
  lcd.print(" ");
  lcd.print(faseActual == FASE_ON ? "ON " : "OFF");

  lcd.setCursor(0, 1);
  lcd.print("C:"); lcd.print(cicloActual + 1); lcd.print("/"); lcd.print(protoActual.repeticiones); lcd.print(" ");

  unsigned long transcurrido = millis() - tiempoInicioFase;
  unsigned long restante = (duracionFaseMs > transcurrido) ? (duracionFaseMs - transcurrido) / 1000 : 0;
  lcd.print(restante / 60); lcd.print("m"); lcd.print(restante % 60); lcd.print("s");
}

void actualizarEjecucion() {
  unsigned long ahora = millis();

  if (freqObjetivoFin > freqObjetivoInicio && faseActual == FASE_ON) {
    unsigned long transcurrido = ahora - tiempoInicioBarrido;
    if (transcurrido >= duracionBarridoMs) { 
      setFrecuencia(freqObjetivoFin); 
    } else {
      uint32_t delta = freqObjetivoFin - freqObjetivoInicio;
      uint32_t paso = (uint32_t)(((uint64_t)delta * transcurrido) / duracionBarridoMs);
      setFrecuencia(freqObjetivoInicio + paso);
    }
  }

  unsigned long tiempoEnFase = ahora - tiempoInicioFase;

  if (faseActual == FASE_ON) {
    if (tiempoEnFase >= duracionFaseMs) {
      if (protoActual.minutosOFF > 0 && cicloActual + 1 < protoActual.repeticiones) {
        // SECUENCIA DE APAGADO SEGURA
        digitalWrite(PIN_RELE, LOW);   // 1° Abrimos el relé
        delay(10);                     // 2° Esperamos
        detenerSalida();               // 3° Apagamos el PWM
        
        sonarBeeps(cicloActual + 1, 500); 
        faseActual = FASE_OFF; tiempoInicioFase = ahora;
        duracionFaseMs = (unsigned long)protoActual.minutosOFF * 60000UL;
      } else {
        // FIN DE PROTOCOLO
        digitalWrite(PIN_RELE, LOW);   
        delay(10);
        detenerSalida();               
        
        sonarBeeps(cicloActual, 500); faseActual = FASE_TERMINADO;
      }
    }
  }
  else if (faseActual == FASE_OFF) {
    if (tiempoEnFase >= duracionFaseMs) {
      cicloActual++; faseActual = FASE_ON; tiempoInicioFase = ahora;
      duracionFaseMs = (unsigned long)protoActual.minutosON * 60000UL;
      sonarBeeps(cicloActual + 1, 1000); 
      
      // 1° PRENDEMOS EL PWM
      if (freqObjetivoFin > freqObjetivoInicio) { tiempoInicioBarrido = ahora; }
      configurarTimer1(); setFrecuencia(freqObjetivoInicio); 
      
      // 2° ESPERAMOS Y CERRAMOS EL RELÉ
      delay(20); 
      digitalWrite(PIN_RELE, HIGH); 
    }
  }
  actualizarLCDEjecucion();
}

// ============================================================
// 8. MODO MANUAL
// ============================================================
void dibujarManual() {
  lcd.clear(); lcd.setCursor(0, 0);
  lcd.print("M ");
  lcd.print(campoManual == 0 ? "[F]" : " F ");
  lcd.print(campoManual == 1 ? "[T]" : " T ");
  lcd.print(campoManual == 2 ? "[S]" : " S ");

  lcd.setCursor(0, 1);
  if (manualFreq >= 1000) { 
    lcd.print(manualFreq / 1000); 
    lcd.print("."); 
    uint16_t resto = (manualFreq % 1000) / 10;
    if (resto < 10) lcd.print("0");
    lcd.print(resto); 
    lcd.print("k"); 
  } else { 
    lcd.print(manualFreq); 
    lcd.print("Hz "); 
  }
  
  lcd.print(" ");
  lcd.print(manualMinutos);
  lcd.print("m ");
  
  if (indicePaso == 0) lcd.print(" 10");
  else if (indicePaso == 1) lcd.print("100");
  else if (indicePaso == 2) lcd.print(" 1k");
  else if (indicePaso == 3) lcd.print("10k");
}

void iniciarManual() {
  cicloActual = 0; faseActual = FASE_ON; tiempoInicioFase = millis();
  duracionFaseMs = (unsigned long)manualMinutos * 60000UL; freqObjetivoFin = 0;
  freqObjetivoInicio = manualFreq;
  
  beepsRestantes = 0; digitalWrite(PIN_BUZZER, LOW); estadoBuzzer = LOW;
  sonarBeeps(1, 1000); 
  
  // 1° PRENDEMOS EL PWM
  configurarTimer1(); setFrecuencia(manualFreq);
  
  // 2° ESPERAMOS Y CERRAMOS EL RELÉ
  delay(20); 
  digitalWrite(PIN_RELE, HIGH); 
}

void actualizarLCDManualEjecucion() {
  if (millis() - ultimaActualizacionLCD < 500) return;
  ultimaActualizacionLCD = millis();
  lcd.clear(); lcd.setCursor(0, 0);
  if (faseActual == FASE_TERMINADO) { lcd.print("MANUAL OK"); lcd.setCursor(0, 1); lcd.print("Presione BACK"); return; }
  lcd.print("F:");
  if (freqActual >= 1000) { lcd.print(freqActual / 1000); lcd.print("kHz"); }
  else { lcd.print(freqActual); lcd.print("Hz"); }
  lcd.print(" ON");
  lcd.setCursor(0, 1); lcd.print("T:");
  unsigned long transcurrido = millis() - tiempoInicioFase;
  unsigned long restante = (duracionFaseMs > transcurrido) ? (duracionFaseMs - transcurrido) / 1000 : 0;
  lcd.print(restante / 60); lcd.print("m"); lcd.print(restante % 60); lcd.print("s");
}

void actualizarEjecucionManual() {
  if (faseActual == FASE_ON) {
    if (millis() - tiempoInicioFase >= duracionFaseMs) {
      digitalWrite(PIN_RELE, LOW); 
      delay(10);
      detenerSalida(); 
      sonarBeeps(2, 500); faseActual = FASE_TERMINADO;
    }
  }
  actualizarLCDManualEjecucion();
}

// ============================================================
// 9. SETUP
// ============================================================
void setup() {
  pinMode(2, OUTPUT); digitalWrite(2, LOW); pinMode(3, OUTPUT); digitalWrite(3, LOW);
  pinMode(4, OUTPUT); digitalWrite(4, LOW); pinMode(5, OUTPUT); digitalWrite(5, LOW);
  pinMode(11, OUTPUT); digitalWrite(11, LOW); pinMode(12, OUTPUT); digitalWrite(12, LOW);
  pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW);
  
  pinMode(PIN_RELE, OUTPUT); 
  digitalWrite(PIN_RELE, LOW); // Relé abierto al inicio

  delay(300); lcd.begin(16, 2); delay(100); lcd.begin(16, 2); delay(50); lcd.clear(); delay(50);
  lcd.setCursor(0, 0); lcd.print(" ZAPPER v5.9.4  ");
  lcd.setCursor(0, 1); lcd.print(" Clark / Rife   ");
  
  sonarBeeps(2, 100); delay(1500); lcd.clear();

  btnSelect.iniciar(); btnUp.iniciar(); btnDown.iniciar();
  btnLeft.iniciar(); btnRight.iniciar(); btnBack.iniciar();

  configurarTimer1(); detenerSalida();
  prepararBuffersMenu();
  lcd.clear(); dibujarLineaConScroll(ls0, 0); dibujarLineaEstatica(linea1, 1);
  ultimoIndiceDibujado = 0;
}

// ============================================================
// 10. LOOP
// ============================================================
void loop() {
  actualizarBuzzer();
  bool select = btnSelect.presionado(), up = btnUp.presionado(), down = btnDown.presionado();
  bool left = btnLeft.presionado(), right = btnRight.presionado(), back = btnBack.presionado();

  switch (estadoActual) {
    case MENU: {
      if (up)   { if (indiceMenu == 0) indiceMenu = TOTAL_ITEMS - 1; else indiceMenu--; sonarClick(); }
      if (down) { if (indiceMenu >= TOTAL_ITEMS - 1) indiceMenu = 0; else indiceMenu++; sonarClick(); }
      if (select) {
        sonarClick();
        if (indiceMenu < TOTAL_PROGRAMAS) {
          programaSeleccionado = indiceMenu; iniciarProtocolo(programaSeleccionado);
          ultimaActualizacionLCD = 0; estadoActual = EJECUTANDO;
        } else {
          campoManual = 0; ultimoCampoDibujado = -1; estadoActual = MODO_MANUAL;
        }
      } else {
        if ((int8_t)indiceMenu != ultimoIndiceDibujado) {
          prepararBuffersMenu(); lcd.clear();
          dibujarLineaConScroll(ls0, 0); dibujarLineaEstatica(linea1, 1);
          ultimoIndiceDibujado = indiceMenu;
        } else {
          if (actualizarScroll(ls0)) dibujarLineaConScroll(ls0, 0);
        }
      }
      break;
    }

    case EJECUTANDO: {
      actualizarEjecucion();
      if (back || faseActual == FASE_TERMINADO) {
        if (back) {
          digitalWrite(PIN_RELE, LOW); 
          delay(10);
          detenerSalida();
          sonarBeeps(1, 100); 
        }
        faseActual = FASE_ON; cicloActual = 0;
        estadoActual = MENU; ultimoIndiceDibujado = -1;
      }
      break;
    }

    case MODO_MANUAL: {
      bool cambio = false;
      if (left && !right)  { if (campoManual == 0) campoManual = 2; else campoManual--; cambio = true; }
      if (right && !left)  { if (campoManual == 2) campoManual = 0; else campoManual++; cambio = true; }
      
      if (up) {
        if (campoManual == 0) { 
          uint32_t paso = 10;
          if (indicePaso == 1) paso = 100;
          else if (indicePaso == 2) paso = 1000;
          else if (indicePaso == 3) paso = 10000;
          manualFreq += paso; if (manualFreq > 1000000UL) manualFreq = 1000000UL;
        }
        else if (campoManual == 1) { if (manualMinutos < 60) manualMinutos++; }
        else if (campoManual == 2) { if (indicePaso < 3) indicePaso++; }
        cambio = true;
      }
      
      if (down) {
        if (campoManual == 0) {
          uint32_t paso = 10;
          if (indicePaso == 1) paso = 100;
          else if (indicePaso == 2) paso = 1000;
          else if (indicePaso == 3) paso = 10000;
          if (manualFreq > paso) manualFreq -= paso; else manualFreq = 1;
        }
        else if (campoManual == 1) { if (manualMinutos > 1) manualMinutos--; }
        else if (campoManual == 2) { if (indicePaso > 0) indicePaso--; }
        cambio = true;
      }
      
      if (select) { 
        iniciarManual(); ultimaActualizacionLCD = 0; estadoActual = MANUAL_EJECUTANDO; cambio = false;
      }
      else if (back) { 
        estadoActual = MENU; ultimoIndiceDibujado = -1; cambio = false;
      }
      
      if ((cambio || campoManual != ultimoCampoDibujado) && (millis() - ultimoDibujoManual > 100)) {
        dibujarManual(); ultimoDibujoManual = millis(); ultimoCampoDibujado = campoManual;
      }
      break;
    }

    case MANUAL_EJECUTANDO: {
      actualizarEjecucionManual();
      if (back || faseActual == FASE_TERMINADO) {
        if (back) { 
          digitalWrite(PIN_RELE, LOW); 
          delay(10);
          detenerSalida(); 
          sonarBeeps(1, 100); 
          faseActual = FASE_ON; 
        }
        estadoActual = MODO_MANUAL; ultimoCampoDibujado = -1; ultimoDibujoManual = 0; 
      }
      break;
    }
  }
}