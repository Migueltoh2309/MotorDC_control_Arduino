// ------------------------------------------------------------------------- //
// Incluyendo librerias
#include <TimerOne.h>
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
// ------------------------------------------------------------------------- //
// Variables lectura encoder
volatile int32_t cuentas = 0;
volatile int8_t last_state = 0, current_state = 0;
float radianes = 0;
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
float count2rad(){
  noInterrupts();
  long counts = cuentas;
  interrupts();
  long rad = counts*2.0*PI*1000.0/4741.44;
  return rad;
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
  sei();

  // Encender motor para pruebas
  digitalWrite(Dir1,HIGH);
  digitalWrite(Dir2,LOW);
  digitalWrite(PWM,HIGH); // HIGH = 255 máximo = 12 V

}
// ------------------------------------------------------------------------- //
void loop() {

  // Colocar alimentación de 12 voltios

  //radianes = count2rad()/1000.0;
  Serial.println(cuentas);
  delay(100 * T0_FACTOR); // 100 ms reales

}