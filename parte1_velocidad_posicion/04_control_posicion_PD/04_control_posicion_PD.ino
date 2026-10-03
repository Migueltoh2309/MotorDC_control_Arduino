// ------------------------------------------------------------------------- //
// Incluyendo librerias
#include <TimerOne.h>
#include "MeanFilterLib.h"
MeanFilter<float> meanFilter_rad(5);
// ------------------------------------------------------------------------- //
// Declaraciones de pines
const uint8_t Pin_encoder_A = 2;
const uint8_t Pin_encoder_B = 3;
const uint8_t Dir1 = 4;
const uint8_t Dir2 = 5;
const uint8_t PWM = 6;
// ------------------------------------------------------------------------- //
// Declaración de constantes
#define PI 3.1415926535897932384626433832795
// Al cambiar el prescaler de Timer0 (TCCR0B) para subir el PWM de D5/D6 a
// 7.8 kHz, delay() y millis() corren 8 veces más rápido. Se compensa así:
const uint16_t T0_FACTOR = 8;
const float dt = 0.01;          // tiempo de muestreo (s)
const float V_supply = 12.0;    // alimentación del motor
// ------------------------------------------------------------------------- //
// Ganacias del PID
float Kp = 195.0;  
float Ki = 0.0;  
float Kd = 10.0;  
// ------------------------------------------------------------------------- //
// Variables del motor
volatile int32_t cuentas = 0;
volatile int8_t last_state = 0, current_state = 0;
float radianes = 0;
float lastRad = 0; // última posición angular en radianes
float vel = 0; // velocidad angular en rad/s
float vel_filtered = 0; // velocidad angular filtrada en rad/s
float vel_RPM_filtered = 0; // velocidad angular filtrada en RPM
float value_PWM = 255;
float duty = 0;
bool started = false; // Bandera de inicialización
// ------------------------------------------------------------------------- //
// Referencia
float pos_ref_rad = 0.0;  // reference position [rad]
float error = 0, error_sum = 0;
// ------------------------------------------------------------------------- //
// Interrupciones para lectura de encoder
void lectura_encoder()
{    
    if(digitalRead(Pin_encoder_A)==1)
      bitSet(current_state,1);
    else
      bitClear(current_state,1);
     
    if(digitalRead(Pin_encoder_B)==1)
      bitSet(current_state,0);
    else
      bitClear(current_state,0);
  
    if(last_state==3 && current_state==1)
      cuentas++;
    if(last_state==1 && current_state==0) 
      cuentas++;
    if(last_state==0 && current_state==2)
      cuentas++;
    if(last_state==2 && current_state==3)
      cuentas++;   
       
    if(last_state==3 && current_state==2)
      cuentas--;
    if(last_state==2 && current_state==0)
      cuentas--;
    if(last_state==0 && current_state==1)
      cuentas--;
    if(last_state==1 && current_state==3)
      cuentas--;
      
    last_state = current_state; 
}
// ------------------------------------------------------------------------- //
// Cuentas a posición en radianes
float count2rad() {
  noInterrupts();
  long counts = cuentas;
  interrupts();
  float rad = counts * 2.0 * PI / 4741.44;   // convertir a radianes
  return rad;
}
// ------------------------------------------------------------------------- //
// Control ISR (every dt = 10 ms)
void controlISR() {
  // --- Encoder readings ---
  radianes = count2rad();
  vel = (radianes - lastRad) / dt;     // rad/s
  vel_filtered = meanFilter_rad.AddValue(vel);
  lastRad = radianes;

  // --- PD Position Control ---
  error = pos_ref_rad - radianes;      // Position error [rad]

  // PD law: u = Kp * error - Kd * velocity
  float u = Kp * error - Kd * vel_filtered;

  // --- Saturate and Apply Direction ---
  if (u > 255) u = 255;
  if (u < -255) u = -255;

  if (u >= 0) {
    digitalWrite(Dir1, HIGH);
    digitalWrite(Dir2, LOW);
  } else {
    digitalWrite(Dir1, LOW);
    digitalWrite(Dir2, HIGH);
  }

  value_PWM = fabs(u);
  analogWrite(PWM, (int)value_PWM);
}

// ------------------------------------------------------------------------- //
void setup() {
  // Inicializando la comunicación
  Serial.begin(115200);

  // Inicialización de salidas
  pinMode(Dir1, OUTPUT);  
  pinMode(Dir2, OUTPUT);  
  pinMode(PWM, OUTPUT);

  // Inicialización de entradas
	pinMode(Pin_encoder_A,INPUT_PULLUP); 
	pinMode(Pin_encoder_B,INPUT_PULLUP);  

  TCCR0B = TCCR0B & B11111000 | B00000010;   // Set PWM frequency of 7812.50 Hz for D5 & D6  

  cli();
  // Inicialización de interrupciones
	attachInterrupt(digitalPinToInterrupt(Pin_encoder_A), lectura_encoder, CHANGE);
	attachInterrupt(digitalPinToInterrupt(Pin_encoder_B), lectura_encoder, CHANGE);
  // Inicializar Timer1
  Timer1.initialize(10000); // Fire An Interrupt Every 10ms
  Timer1.attachInterrupt(controlISR);
  sei();

  // Configuración de dirección del motor
  digitalWrite(Dir1, HIGH);
  digitalWrite(Dir2, LOW);
  
  // analogWrite(PWM,value_PWM);
}

// ------------------------------------------------------------------------- //
void loop() {
  // Check for serial input to set position reference
  if (Serial.available() > 0) {
    char command = Serial.read();

    if (command == 'P') {
      // Read numeric value after 'P'
      float newPos = Serial.parseFloat();
      // If you prefer degrees, convert to radians:
      newPos = newPos * PI / 180.0; // comment this line if you want to input radians directly

      Serial.print("New position reference: ");
      Serial.print(newPos);
      Serial.println(" rad");
      pos_ref_rad = newPos;
    }

    // Clear any leftover input
    while (Serial.available() > 0) Serial.read();
  }

  // Always show current position and control output
  Serial.print("Pos_ref: ");
  Serial.print(pos_ref_rad);
  Serial.print("\tPos_rad: ");
  Serial.print(radianes);
  Serial.print("\tPWM: ");
  Serial.println(value_PWM);

  delay(100 * T0_FACTOR); // Update every 100 ms (10 Hz)
}













