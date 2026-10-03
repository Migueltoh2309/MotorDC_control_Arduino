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
float Kp = 1.2;  
float Ki = 5.0;  
float Kd = 0.0;  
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
float cuentas_max = 4741.44;
bool started = false; // Bandera de inicialización
// ------------------------------------------------------------------------- //
// Referencia
float vel_ref_RPM = 0.0;  // target in RPM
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
  float rad = counts * 2.0 * PI / cuentas_max;   // convertir a radianes
  return rad;
}
// ------------------------------------------------------------------------- //
// Control ISR (every dt = 10ms)
void controlISR() {
  radianes = count2rad();
  vel = (radianes - lastRad) / dt;  // rad/s
  vel_filtered = meanFilter_rad.AddValue(vel);
  vel_RPM_filtered = vel_filtered * 60.0 / (2.0 * PI);

  // PI control
  error = vel_ref_RPM - vel_RPM_filtered;
  // Anti-windup (integración condicional): no se acumula la integral si el
  // PWM ya está saturado y el error lo empujaría más hacia la saturación
  float u_test = Kp * error + Ki * (error_sum + error * dt);
  if ((u_test < 255 || error < 0) && (u_test > 0 || error > 0)) {
    error_sum += error * dt;
  }

  float u = Kp * error + Ki * error_sum;

  // Saturate PWM
  if (u > 255) u = 255;
  if (u < 0)   u = 0;

  value_PWM = u;
  analogWrite(PWM, (int)value_PWM);

  lastRad = radianes;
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
}

// ------------------------------------------------------------------------- //
void loop() {
  // Check for serial input to set velocity
  if (Serial.available() > 0) {
    char command = Serial.read();

    if (command == 'V') {
      // Read numeric value after 'V'
      float newVel = Serial.parseFloat();
      if (newVel >= 0) {
        vel_ref_RPM = newVel;
        Serial.print("New velocity reference: ");
        Serial.print(vel_ref_RPM);
        Serial.println(" RPM");
      } else {
        Serial.println("Invalid velocity value.");
      }
    }

    // Clear any leftover input
    while (Serial.available() > 0) Serial.read();
  }

  // Always show current data
  Serial.print("Vel_ref: ");
  Serial.print(vel_ref_RPM);
  Serial.print("\tVel_RPM: ");
  Serial.print(vel_RPM_filtered);
  Serial.print("\tPWM: ");
  Serial.println(value_PWM);

  delay(100 * T0_FACTOR); // Update every 100 ms (10 Hz)
}



