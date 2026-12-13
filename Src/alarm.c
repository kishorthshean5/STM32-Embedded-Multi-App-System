#include <stdio.h>
#include "alarm.h"
#include "systick.h"
#include "gpio.h"
#include "display.h"
static const Pin_t BlueLED = {GPIOB, 7}; //GPIO pin for blue LED
static const Pin_t RedLED = {GPIOA, 9}; //GPIO pin for red LED
static const Pin_t GreenLED = {GPIOC, 7}; //GPIO pin for green LED
static const Pin_t Button = {GPIOB, 2}; //GPIO pin for E-STOP push-button
static const Pin_t motionSensor = {GPIOB, 9}; //GPIO pin for motion sensor
static const Pin_t buzzer = {GPIOA, 0}; // GPIO pin for buzzer
static enum {DISARMED, ARMED, TRIGGERED} state;
#define SECOND 1000U //second is 1000 milliseconds
static int motionDetected = 0;
static int shortPress = 0;
static unsigned int buttonPressTime = 0;
static unsigned int prevLED = 0;
static int green = 1;
static int buzzerStarted = 0;
// Declare interrupt callback functions
static void CallbackMotionDetect();
static void CallbackButtonPress();
static void CallbackButtonRelease();
// Initialization code
void Init_Alarm (void) {
	// enabling and settings all relevant components
	GPIO_Enable(BlueLED);
	GPIO_Enable(RedLED);
	GPIO_Enable(GreenLED);
	GPIO_Enable(Button);
	GPIO_Enable(motionSensor);
	//GPIO_Enable(buzzer);
	GPIO_Mode(RedLED, OUTPUT);
	GPIO_Mode(GreenLED, OUTPUT);
	GPIO_Mode(BlueLED, OUTPUT);
	GPIO_Mode(buzzer, OUTPUT);
	GPIO_Mode(motionSensor, INPUT);
	GPIO_Mode(Button, INPUT);
	GPIO_Output(BlueLED, LOW);
	GPIO_Output(GreenLED, LOW);
	GPIO_Output(RedLED, LOW);
	GPIO_Output(buzzer, LOW);
	state = DISARMED;
	DisplayEnable();
	DisplayColor(ALARM, WHITE);
	DisplayPrint(ALARM, 0, "DISARMED");
	motionDetected = 0;
	shortPress = 0;
	buttonPressTime = 0;
	prevLED = TimeNow();
	green = 1;
	GPIO_Callback(motionSensor, CallbackMotionDetect, RISE);
	GPIO_Callback(Button, CallbackButtonPress, RISE);
	GPIO_Callback(Button, CallbackButtonRelease, FALL);
}
// Task code (state machine)/ long press logic
void Task_Alarm (void) {
	unsigned int t = TimeNow();
	if (GPIO_Input(Button)) {
		if ((t - buttonPressTime) >= 3*SECOND) {
			if (state != DISARMED) {
				state = DISARMED;
				motionDetected = 0;
				shortPress = 0;
				GPIO_Output(BlueLED, LOW);
				GPIO_Output(GreenLED, LOW);
				GPIO_Output(RedLED, LOW);
				GPIO_Output(buzzer, LOW);
				DisplayColor(ALARM, WHITE);
				DisplayPrint(ALARM, 0, "DISARMED");
				printf("Disarmed at time %u from long press\n", t);
			}
		}
	}
	// states 
	switch (state) {
		case DISARMED:
			GPIO_Output(BlueLED, LOW);
			GPIO_Output(GreenLED, LOW);
			GPIO_Output(RedLED, LOW);
			GPIO_Output(buzzer, LOW);
			motionDetected = 0;
			// short press process 
			if (shortPress) {
				shortPress = 0;
				state = ARMED;
				green = 1;
				prevLED = t;
				GPIO_Output(BlueLED, LOW);
				GPIO_Output(GreenLED, HIGH);
				GPIO_Output(RedLED, LOW);
				DisplayColor(ALARM, YELLOW);
				DisplayPrint(ALARM, 0, "ARMED");
			}
			break;
		case ARMED:
			// motion detection process
			if (motionDetected) {
				motionDetected = 0;
				state = TRIGGERED;
				GPIO_Output(BlueLED, LOW);
				GPIO_Output(GreenLED, LOW);
				GPIO_Output(RedLED, HIGH);
				//GPIO_Output(buzzer, HIGH);
				DisplayColor(ALARM, RED);
				DisplayPrint(ALARM, 0, "TRIGGERED");
				printf("Triggered at time %u from motion detected\n", t);
			}
			// colour switching logic when idling on armed state
			if ((t - prevLED) >= SECOND) {
				prevLED = t;
				if (green) {
					GPIO_Output(BlueLED, HIGH);
					GPIO_Output(GreenLED, LOW);
					green = 0;
				}
				else {
					GPIO_Output(BlueLED, LOW);
					GPIO_Output(GreenLED, HIGH);
					green = 1;
				}
			}
			shortPress = 0;
			break;
		case TRIGGERED:
			GPIO_Output(RedLED, HIGH);
			GPIO_Output(BlueLED, LOW);
			GPIO_Output(GreenLED, LOW);
			buzzerStarted = t;
			// buzzer enablement 
			//if (TimePassedSince(buzzerStarted) < SECOND/1000)
				//GPIO_Output(buzzer, HIGH);
			//else
				//GPIO_Output(buzzer, LOW);
			// short press logic 
			if (shortPress) {
				shortPress = 0;
				state = ARMED;
				green = 1;
				prevLED = t;
				GPIO_Output(RedLED, LOW);
				GPIO_Output(BlueLED, LOW);
				GPIO_Output(buzzer, LOW);
				GPIO_Output(GreenLED, HIGH);
				DisplayColor(ALARM, YELLOW);
				DisplayPrint(ALARM, 0, "ARMED");
				printf("Armed at time %u from short press\n", t);
			}
			// reset motion detection
			motionDetected = 0;
			break;
	}
}
// interrupts 
void CallbackMotionDetect (void) {
	motionDetected = 1;
}
void CallbackButtonPress (void) {
	buttonPressTime = TimeNow();
}
void CallbackButtonRelease (void) {
	unsigned int t = TimeNow();
	// another instiant for short press to be enabled
	if ((t - buttonPressTime) < 2*SECOND)
		shortPress = 1;
}
