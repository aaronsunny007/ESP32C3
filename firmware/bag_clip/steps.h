// Steps. Normally the phone counts them (the app sends "steps=" with every update) and
// the clip just shows them. With STEP_SENSOR 1 in config.h and an MPU6050 motion sensor
// wired to the same two I2C pins, the clip counts its own steps and the phone's number is
// ignored (see PROJECT.md, "Step counter on the clip"). Either way the panda dances when
// you reach the day's goal (settings.stepGoal).
#pragma once
#include <Arduino.h>

void     stepsBegin();
void     stepsUpdate();              // call from loop(): reads the sensor, resets at midnight
void     stepsFromPhone(uint32_t n); // the app's count for today
uint32_t stepsToday();
bool     stepsHaveCount();
bool     stepsSensorFitted();        // STEP_SENSOR is on and the sensor answered
// True once a day, the moment the goal is reached: the panda dances.
bool     stepsGoalJustReached();
bool     stepsGoalDoneToday();
