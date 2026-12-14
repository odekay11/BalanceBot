#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>


Adafruit_MPU6050 mpu;
struct PID{ //PID struct for PID control loop
  float kp;
  float ki;
  float kd;
  float prevError;
  float integral;
  float prevDrev;
  float time;
  float maxTilt;
  float iLimit;

};


void setup() {
  Serial.begin(115200);

  if(!mpu.begin()){ //uses sda pin 21 and scl pin 22
    Serial.println("MPU not found");
    while(true) delay(10);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);
}

void loop() {
  sensors_event_t accel, gyro, temp;
  mpu.getEvent(&accel, &gyro, &temp);
  Serial.printf("accel (m/s^2): %.2f %.2f %.2f   gyro (rad/s): %.2f %.2f %.2f\n",
                accel.acceleration.x, accel.acceleration.y, accel.acceleration.z,
                gyro.gyro.x, gyro.gyro.y, gyro.gyro.z);
  delay(100);
}

