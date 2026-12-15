#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "gains_link.h"


//Struct and Function Defintions 
Adafruit_MPU6050 mpu;
struct PID{ //PID struct for PID control loop
  float kp;
  float ki;
  float kd;
  float prevError;
  float integral;
  uint32_t time;
  float maxTilt;
  float iLimit;

};
void pidLoop()

PID pid = {};

//Global Variables
float angle=0;
float gyroBiasY=0;


void setup() {
  Serial.begin(115200);

  if(!mpu.begin()){ //uses sda pin 21 and scl pin 22
    Serial.println("MPU not found");
    while(true) delay(10);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);

  startNetwork();
  pid.time=micros();
}

void loop() {
  uint32_t now=micros();//initlalize timer
  if(now-pid.time<5000)return;
  float dt=(now-pid.time)*1e-6f;
  pid.time=now;

  Gains gains;
  if(takeGains(gains)){ //new values from the GUI
    pid.kp = gains.kp;
    pid.ki = gains.ki;
    pid.kd = gains.kd;
    pid.integral = 0; //don't carry windup over to the new gains
    Serial.printf("gains: kp=%g ki=%g kd=%g\n", pid.kp, pid.ki, pid.kd);
  }

  sensors_event_t accel, gyro, temp;
  mpu.getEvent(&accel, &gyro, &temp);
  acX=accel.acceleration.x
  axZ=accel.accelation.y
  Serial.printf("accel (m/s^2): %.2f %.2f %.2f   gyro (rad/s): %.2f %.2f %.2f\n",
                accel.acceleration.x, accel.acceleration.y, accel.acceleration.z,
                gyro.gyro.x, gyro.gyro.y, gyro.gyro.z);
              
  //Calculate tilt angle from accelerometer data
  float pidOutput=pidLoop(acX,axZ,dt);
  if (pidLoop = NULL){
    break;
  }
  


  
}


/*Funcition: PID control loop
Parameters:
x: the x acceleratoin 
z: the z accleration
dt: time difference
Return:
Null: if angle is greater than max tilt
Output: output value of control loop 
*/
void pidLoop(x,z,dt){
  float tiltAngle=atan2(a);
  if (tiltAngle>=pid.maxTilt){
    return null;

  }
  //calculate PID output
  float error=tiltAngle-0; //current minus desired angle
  pid.integral+=error*dt;
  float dterm=((error-pid.prevError)/dt)*pid.kd;
  float pid.prevError=error;
  float pterm=pid.kp * error;
  float iterm=pid.ki * pid.integral;
  float output= dterm+pterm+iterm;
  return output;
}