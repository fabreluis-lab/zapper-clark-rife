# Zapper Clark / Rife - Edición Nano

Generador de frecuencias de bioresonancia basado en Arduino Nano, con 30 protocolos predefinidos basados en las teorías de la Dra. Hulda Clark y Royal Rife, y modo manual. Diseñado para ser económico, reproducible y de código abierto.

## ⚠️ ADVERTENCIA IMPORTANTE
**Este dispositivo NO es un producto sanitario.** No ha sido evaluado ni aprobado por ninguna autoridad regulatoria (ANMAT, FDA, CE, etc.). No existe evidencia científica sólida que demuestre que los zappers eliminen patógenos del cuerpo humano. La información sobre frecuencias es de carácter histórico y experimental. **No reemplaza ningún tratamiento médico.** Consultá siempre a un profesional de la salud.

## Características Principales
- **30 Protocolos Preestablecidos:** Basados en tablas históricas de Hulda Clark y Royal Rife.
- **Modo Manual de Alta Precisión:** Selector de paso (10Hz, 100Hz, 1kHz, 10kHz) con pantalla de 2 decimales para ajustar frecuencias exactas (ej. 43.50 kHz).
- **Reloj Calibrado a 16 MHz:** Frecuencias exactas y verificadas con osciloscopio.
- **Aislamiento de Salida con Relé:** Lógica segura (PWM -> 20ms -> Relé) para evitar la "mordida" de corriente continua en la piel cuando el equipo está en reposo.
- **Interfaz de Usuario Amigable:** LCD 16x2, menú circular, scroll en nombres largos y avisos sonoros (buzzer) para no tener que mirar la pantalla.
- **Barridos de Frecuencia Reales:** Límite de hasta 1 MHz para cubrir los barridos de virus (600-700 kHz).

## Hardware Necesario
- Arduino Nano V3 (ATmega328P)
- LCD 16x2 (paralelo o I2C)
- 6 Pulsadores (con pull-up interna)
- Módulo de Relé de 5V (1 canal)
- Buzzer Activo de 5V
- Driver Totem-Pole (BD139, 2SA1357) + MOSFET de Canal N (recuperado de VRM)
- Fuente de 12V / 1A

## Conexionado Rápido (Pinout)
- **D9:** Salida PWM (Señal al Totem-Pole)
- **D8:** Buzzer
- **D7:** Control de Relé
- **A0-A5:** Botonera (SELECT, UP, DOWN, LEFT, RIGHT, BACK)
- **D12, D11, D5, D4, D3, D2:** Conexión LCD

## Licencia
Este proyecto se distribuye bajo tres licencias según el tipo de contenido:
- **Firmware** (código fuente): [GPL v3](LICENSE)
- **Hardware** (esquemáticos, PCB, BOM): [CERN-OHL-S v2](LICENSE-hardware)
- **Documentación** (manuales, guías): [CC BY-SA 4.0](LICENSE-docs)

### En resumen:
✅ Podés usar, modificar y vender el proyecto. 
⚠️ Si lo mejorás y lo distribuís, tenés que liberar tus cambios bajo la misma licencia y citar al autor original.
❌ No hay ninguna garantía.

## Créditos
- **Hulda Clark** (1928-2009) y **Royal Rife** (1888-1971) - Por la investigación y publicación de las frecuencias.
- **Comunidad Arduino y Open Hardware** - Por el entorno de desarrollo y las ideas compartidas.


## Autor
[Luis Alberto Fabre] - [Año 2026]
