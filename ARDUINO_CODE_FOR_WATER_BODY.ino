#include <Arduino.h>
#include <EEPROM.h>
#include <Wire.h>
#include "GravityTDS.h"

#define TDS_PIN A5
#define TURB_PIN A4
#define PH_PIN A3
#define DO_PIN A2
 
#define VREF 5000
#define ADC_RES 1024
#define READ_TEMP (25)
#define CAL1_V (849) //mv
#define CAL1_T (25)   //℃
#define CAL2_V (1300) //mv
#define CAL2_T (15)   //℃
 
const uint16_t DO_Table[41] = {
    14460, 14220, 13820, 13440, 13090, 12740, 12420, 12110, 11810, 11530,
    11260, 11010, 10770, 10530, 10300, 10080, 9860, 9660, 9460, 9270,
    9080, 8900, 8730, 8570, 8410, 8250, 8110, 7960, 7820, 7690,
    7560, 7430, 7300, 7180, 7070, 6950, 6840, 6730, 6630, 6530, 6410};
 
uint8_t Temperaturet;
uint16_t ADC_Raw;
uint16_t ADC_Voltage;
uint16_t DO;
int16_t readDO(uint32_t voltage_mv, uint8_t temperature_c)
{
#if TWO_POINT_CALIBRATION == 00
  uint16_t V_saturation = (uint32_t)CAL1_V + (uint32_t)35 * temperature_c - (uint32_t)CAL1_T * 35;
  return (voltage_mv * DO_Table[temperature_c] / V_saturation);
#else
  uint16_t V_saturation = (int16_t)((int8_t)temperature_c - CAL2_T) * ((uint16_t)CAL1_V - CAL2_V) / ((uint8_t)CAL1_T - CAL2_T) + CAL2_V;
  return (voltage_mv * DO_Table[temperature_c] / V_saturation);
#endif
}

GravityTDS gravityTDS;
float temperature=20;
float tds=0;
float PHcalibration_value = 21.34-9.5;
int phval = 0; 
unsigned long int avgval; 
int buffer_arr[10],temp;
float ph_act;

void setup() {
  Serial.begin(9600);
  gravityTDS.setPin(TDS_PIN);
  gravityTDS.setAref(5.0);
  gravityTDS.setAdcRange(1024);
  gravityTDS.begin();
}

void loop() {
  TDS_CONDUCT_SAL_find();
  TURB_find();
  PH_find();
  DO_find();
  delay(1000);
}

void TDS_CONDUCT_SAL_find(){
  gravityTDS.setTemperature(temperature);  // set the temperature and execute temperature compensation
  gravityTDS.update();  //sample and calculate
  tds = gravityTDS.getTdsValue();
  Serial.print("TDS: ");  // then get the value
  Serial.print(tds,0); // 0 is no of decimal values displayed
  Serial.println("ppm");
  float conductivity = tds*0.64;
  Serial.print("Conductivity: ");
  Serial.print(conductivity);
  Serial.println("muS/cm");
  float salinity = tds/1200;
  Serial.print("Salinity: ");
  Serial.print(salinity);
  Serial.println("ppt");
}

void TURB_find(){
  int sensvalue= analogRead(TURB_PIN);
  float turbidity= map(sensvalue,0,640,100,0)-20;
  Serial.print("Turbidity: ");
  Serial.print(turbidity);
  Serial.println("NTU");
}

void PH_find(){
  for (int i = 0; i < 10; i++) { 
    buffer_arr[i] = analogRead(PH_PIN);
    delay(30);
  }

  for (int i = 0; i < 9; i++) {
    for (int j = i + 1; j < 10; j++) {
      if (buffer_arr[i] > buffer_arr[j]) {
        temp = buffer_arr[i];
        buffer_arr[i] = buffer_arr[j];
        buffer_arr[j] = temp;
      }
    }
  }

  avgval = 0;
  for (int i = 2; i < 8; i++) {
    avgval += buffer_arr[i];
  }

  float volt = (float)avgval * 5.0 / 1024 / 6; 
  ph_act = -5.70 * volt + PHcalibration_value;

  Serial.print("PH: ");
  Serial.println(ph_act);
}
void DO_find(){
   Temperaturet = (uint8_t)READ_TEMP;
  ADC_Raw = analogRead(DO_PIN);
  ADC_Voltage = uint32_t(VREF) * ADC_Raw / ADC_RES;
  Serial.println("DO:\t" + String(readDO(ADC_Voltage, Temperaturet)) + "\t");
}