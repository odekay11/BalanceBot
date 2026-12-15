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
float pidLoop(float tilt, float gyroRate, float dt);

PID pid = {};

//Global Variables
float angle=0;
float gyroBiasY=0;
const int IN1=27, IN2=14, IN3=12, IN4=13, PWM1=

void setup() {
  Serial.begin(115200);

  if(!mpu.begin()){ //uses sda pin 21 and scl pin 22
    Serial.println("MPU not found");
    while(true) delay(10);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);

  
  pid.maxTilt=0.6f;
  pidiLimit=1.0f
  sensors_event_t accel, gyro, temp;
  
  for(int i=0;i<500,i++){
    mpu.getEvent(&accel,&gyro,&temp);
    gyroBiasY+=gyro.gyro.y/500; //Gather data for gyrobias
    delay(2)
  }
  angle = atan2(accel.acceleration.x, accel.acceleration.z);
  startNetwork();
  pid.time=micros()l;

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

  //PID LOOP MATH
  float gyroRate = -(gyro.gyro.y - gyroBiasY);
  float accelAngle = atan2(accel.acceleration.x, accel.acceleration.z);
  angle = 0.98f * (angle + gyroRate * dt) + 0.02f * accelAngle;

  float pidOutput = pidLoop(angle, gyroRate, dt);

  //Motor Control



  
}


/*Funcition: PID control loop
Parameters:
tilt: current angle of the robot 
gyrorate:Rate at which the gyro is chaning
dt: time difference
Return:
Null: if angle is greater than max tilt
Output: output value of control loop 
*/
float pidLoop(float tilt,float gyroRate, float dt){
  if (fbsf(tilt)>pid.maxTilt){
    pid.integral=0;
    return 0;


  }
  //calculate PID output
  float error=tiltAngle-0; //current minus desired angle
  pid.integral+=error*dt;
  pid.integral=constrain(pid.integral,-pid.iLimit,pid.iLimit);
  float dterm=((error-pid.prevError)/dt)*pid.kd;
  pid.prevError=error;
  float pterm=pid.kp * error;
  float iterm=pid.ki * pid.integral;
  float output= dterm+pterm+iterm;
  return output;
}