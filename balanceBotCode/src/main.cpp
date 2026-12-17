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
void driveMotors(float output);

PID pid = {};

//Global Variables
float angle=0;
float gyroBiasX=0;
const int IN1=27, IN2=14, IN3=33, IN4=13, PWM1= 26, PWM2=25;
const float SETPOINT=-1.2f*DEG_TO_RAD; // re-measure upright angle with the new axes

void setup() {
  Serial.begin(115200);

  if(!mpu.begin()){ //uses sda pin 21 and scl pin 22
    Serial.println("MPU not found");
    while(true) delay(10);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);

  pinMode(IN1,OUTPUT);
  pinMode(IN2,OUTPUT);
  pinMode(IN3,OUTPUT);
  pinMode(IN4,OUTPUT);
  analogWriteFrequency(PWM1,20000);
  analogWriteFrequency(PWM2,20000);
  pid.maxTilt=0.75f;
  pid.iLimit=1.0f;
  sensors_event_t accel, gyro, temp;
  
  for(int i=0;i<500;i++){
    mpu.getEvent(&accel,&gyro,&temp);
    gyroBiasX+=gyro.gyro.x/500; //Gather data for gyrobias
    delay(2);
  }
  angle = atan2(accel.acceleration.y, accel.acceleration.z);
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

  //PID LOOP MATH
  float gyroRate = gyro.gyro.x - gyroBiasX;
  float accelAngle = atan2(accel.acceleration.y, accel.acceleration.z);
  angle = 0.98f * (angle + gyroRate * dt) + 0.02f * accelAngle;
  static uint32_t lastPrint = 0;
  if (millis() - lastPrint >= 100) { // 10 times a second
    lastPrint = millis();
    Serial.printf("gyroRate=%.3f rad/s  angle=%.1f deg\n", gyroRate, angle * RAD_TO_DEG);
  }
  float pidOutput = pidLoop(angle, gyroRate, dt);

  //Motor Control
  

  driveMotors(-pidOutput); //call to motor control with PID input

  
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
  if (fabsf(tilt-SETPOINT)>pid.maxTilt){
    pid.integral=0;
    return 0;


  }
  //calculate PID output
  float error=tilt-SETPOINT; //current minus desired angle
  pid.integral+=error*dt;
  pid.integral=constrain(pid.integral,-pid.iLimit,pid.iLimit);
  float dterm=gyroRate*pid.kd;
  pid.prevError=error;
  float pterm=pid.kp * error;
  float iterm=pid.ki * pid.integral;
  float output= dterm+pterm+iterm;
  return output;
}
/*
Funciton: driveMotors 
Sets the direction and speed of the motors 
Parameters:
output: the value returned by the control loop
*/
void driveMotors(float output){
    const int MIN_PWM=140; // smallest PWM that turns the wheels, replace with your measured value
    float mag=fabsf(output);
    int speed = mag<1 ? 0 : constrain((int)(MIN_PWM + mag*(255-MIN_PWM)/255.0f),0,255);
    digitalWrite(IN1, output>0);
    digitalWrite(IN2, output<0);
    digitalWrite(IN3,output>0);
    digitalWrite(IN4,output<0);
    analogWrite(PWM1,speed);
    analogWrite(PWM2,speed);
  

  }