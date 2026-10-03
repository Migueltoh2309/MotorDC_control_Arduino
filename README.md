# DC Motor Control

Control de un motorreductor DC con encoder en cuadratura, desde la lectura del
sensor hasta los lazos cerrados de velocidad, posición y corriente. Cada paso es
un sketch independiente y el proyecto avanza por partes:

| Parte | Contenido | Plataforma | Estado |
|---|---|---|---|
| [**1. Velocidad y posición**](parte1_velocidad_posicion) | Lectura del encoder, identificación de la planta, control PI de velocidad y PD de posición | Arduino UNO / Nano | ✅ |
| [**2. Corriente**](parte2_corriente) | Control de corriente (torque) del motor | Arduino | 🚧 en desarrollo |
| 3. Migración a ESP32 | Los lazos de control portados a ESP32 | ESP32 | 📋 planeado |

```text
 Referencia ──► Controlador ──► PWM + dirección ──► Driver puente H ──► Motor DC
 (por serial)   (PI / PD)          (D4, D5, D6)                           │
      ▲                                                               Encoder A/B
      └──────────── posición / velocidad ◄── interrupciones (D2, D3) ◄────┘
```

## Hardware

| Componente | Detalle |
|---|---|
| Microcontrolador | Arduino UNO / Nano (ATmega328P) |
| Motor | Motorreductor DC de 12 V con encoder en cuadratura (4741.44 cuentas por vuelta del eje de salida, decodificación x4) |
| Driver | Puente H con dos pines de dirección y uno de PWM (tipo L298N) |
| Fuente | 12 V para el motor |

| Señal | Pin |
|---|---|
| Encoder A / B | D2 / D3 (interrupciones externas) |
| Dirección 1 / 2 | D4 / D5 |
| PWM | D6 (~7.8 kHz) |

## Librerías

Se instalan desde el Library Manager del Arduino IDE:

- **TimerOne**: interrupción periódica de 10 ms para los lazos de control
- **MeanFilterLib**: filtro de media móvil para la velocidad

> En Linux o macOS, MeanFilterLib 1.0.0 no compila porque incluye `arduino.h`
> en minúsculas. Se arregla cambiándolo a `Arduino.h` en `MeanFilterLib.h`. En
> Windows funciona tal cual.

## Autor

MiTo Olórtegui Huamán — UTEC
