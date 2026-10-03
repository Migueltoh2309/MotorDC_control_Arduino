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
const float dt = 0.01;          // tiempo de muestreo (s)
const float V_supply = 12.0;    // alimentación del motor
// ------------------------------------------------------------------------- //
// Variables lectura encoder
volatile int32_t cuentas = 0;
volatile int8_t last_state = 0, current_state = 0;
float radianes = 0;
float lastRad = 0; // última posición angular en radianes
float vel = 0; // velocidad angular en rad/s
float vel_filtered = 0; // velocidad angular filtrada en rad/s
float vel_RPM_filtered = 0; // velocidad angular filtrada en RPM
float value_PWM = 255;
float duty = 0;
volatile bool started = false;
volatile bool new_sample = false; // la ISR avisa al loop que hay un dato nuevo
volatile float V_applied = 0;     // voltaje aplicado en la última muestra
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
// Muestreo (cada dt = 10 ms, por Timer1). No se usa delay() porque el cambio
// de prescaler de Timer0 (TCCR0B) hace que corra 8 veces más rápido.
void samplingISR() {
  radianes = count2rad();
  vel = (radianes - lastRad) / dt;
  vel_filtered = meanFilter_rad.AddValue(vel);
  vel_RPM_filtered = vel_filtered * 60.0 / (2.0 * PI);
  lastRad = radianes;

  duty = started ? value_PWM * 100.0 / 255.0 : 0;
  V_applied = (duty / 100.0) * V_supply; // Calcular voltaje aplicado
  new_sample = true;
}
// ------------------------------------------------------------------------- //
void setup() {
  Serial.begin(115200); // Start serial at 115200 baud

  // Inicialización de salidas
  pinMode(Dir1,OUTPUT);  
  pinMode(Dir2,OUTPUT);  
  pinMode(PWM,OUTPUT);
  TCCR0B = TCCR0B & B11111000 | B00000010;   // Set PWM frequency of 7812.50 Hz for D5 & D6  


  // Inicialización de entradas
	pinMode(Pin_encoder_A,INPUT_PULLUP); 
	pinMode(Pin_encoder_B,INPUT_PULLUP);   

  
  // Inicialización de interrupciones
  cli();
	attachInterrupt(digitalPinToInterrupt(Pin_encoder_A), lectura_encoder, CHANGE);
	attachInterrupt(digitalPinToInterrupt(Pin_encoder_B), lectura_encoder, CHANGE);
  Timer1.initialize(10000); // Interrupción cada 10 ms
  Timer1.attachInterrupt(samplingISR);
  sei();

  // Motor detenido hasta recibir 'S' desde MATLAB
  digitalWrite(Dir1,HIGH);
  digitalWrite(Dir2,LOW);
  analogWrite(PWM, 0);

}
// ------------------------------------------------------------------------- //

void loop() {
  // Revisión de comandos desde MATLAB
  if (Serial.available() > 0) {
    char command = Serial.read();
    if (command == 'S') {         // Start: escalón de voltaje
      digitalWrite(Dir1, HIGH);
      digitalWrite(Dir2, LOW);
      analogWrite(PWM, value_PWM);
      started = true;
    }
    else if (command == 'X') {    // Stop
      analogWrite(PWM, 0);
      started = false;
    }
  }

  // Enviar a MATLAB cada muestra nueva (100 Hz)
  if (new_sample) {
    noInterrupts();
    float rpm = vel_RPM_filtered;
    float volts = V_applied;
    new_sample = false;
    interrupts();

    Serial.print(rpm);
    Serial.print(",");
    Serial.println(volts);
  }
}
