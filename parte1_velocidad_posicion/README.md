# Parte 1 — Control de velocidad y posición

Cuatro pasos en orden. Cada carpeta es un sketch que se abre directamente en el
Arduino IDE.

## 01 · Lectura del encoder

`01_lectura_encoder/01_lectura_encoder.ino`

Decodifica el encoder en cuadratura por interrupciones en ambos canales (x4).
Una máquina de estados con las transiciones A/B suma o resta cuentas según el
sentido de giro. El motor gira a 12 V y las cuentas se imprimen cada 100 ms,
para verificar el sentido y la resolución (4741.44 cuentas por vuelta).

## 02 · Identificación de la planta

`02_identificacion_planta/`

| Archivo | Rol |
|---|---|
| `02_identificacion_planta.ino` | Muestrea a 100 Hz con Timer1 y envía `velocidad_RPM,voltaje` por serial. El motor está quieto hasta recibir `S` (escalón de 12 V) y se detiene con `X` |
| `adquisicion_datos.mlx` | Live script de MATLAB: abre el puerto, manda `S`, registra 6 s de datos, manda `X` y grafica velocidad y voltaje |

La respuesta al escalón sirve para estimar el modelo de primer orden del motor
(ganancia y constante de tiempo) para sintonizar los controladores. En MATLAB
hay que cambiar `port = "COM29"` por el puerto de tu placa.

## 03 · Control de velocidad PI

`03_control_velocidad_PI/03_control_velocidad_PI.ino`

- Lazo a **100 Hz** con interrupción de Timer1 (`dt = 10 ms`)
- Velocidad por diferencias finitas de la posición, filtrada con media móvil de 5 muestras
- Ley de control: `u = Kp·e + Ki·∫e dt`, con `Kp = 1.2`, `Ki = 5.0`, saturada a 0–255
- Anti-windup por integración condicional: la integral no crece mientras el PWM está saturado
- Sentido de giro único (referencia ≥ 0)

**Uso** (Monitor Serie a 115200 baudios): enviar `V<rpm>`, p. ej. `V60`.
Se imprime la referencia, la velocidad medida y el PWM cada 100 ms.

## 04 · Control de posición PD

`04_control_posicion_PD/04_control_posicion_PD.ino`

- Lazo a **100 Hz** con Timer1
- Ley de control: `u = Kp·e − Kd·ω`, con `Kp = 195`, `Kd = 10`. La derivada se
  toma sobre la velocidad medida y no sobre el error, para evitar picos al
  cambiar la referencia.
- Saturación a ±255 y cambio de sentido de giro según el signo de `u`

**Uso** (Monitor Serie a 115200 baudios): enviar `P<grados>`, p. ej. `P90`.
Se imprime la referencia, la posición medida y el PWM cada 100 ms.

## Nota sobre `delay()` y el PWM

Todos los sketches cambian el prescaler de Timer0 (`TCCR0B`) para subir el PWM
de D5/D6 a 7.8 kHz, por encima del rango audible. Como efecto secundario,
`delay()` y `millis()` corren 8 veces más rápido. Por eso los tiempos críticos
(muestreo y control) usan Timer1, y los `delay()` de impresión se multiplican
por `T0_FACTOR = 8`.
