#include <stdio.h>

//Header files for drivers
#include "systick.h"
#include "i2c.h"
#include "display.h"
#include "touchpad.h"
#include "gpio.h"
#include "spi.h"

// Header files for apps
#include "calc.h"
#include "game.h"
#include "alarm.h"
#include "clock.h"
#include "enviro.h"
#include "motor.h"

int main()
{
	ConfigureSysClk();

	printf("Welcome to %c%c%c%d!\n", 67, 69, 71, 0xC40);

	// Initialize apps
	Init_Alarm();
	Init_Calc();
	Init_Game();
	Init_Clock();
	Init_Enviro();
    Init_Motor();

	StartSysTick();

	while (1) {
		// Run apps
		Task_Alarm();
		Task_Calc();
		Task_Game();
		Task_Clock();
		Task_Enviro();
        Task_Motor();

		UpdateIOExpanders();
		UpdateDisplay();
		ScanTouchpad();
		ServiceI2CRequests();
		ServiceSPIRequests();

		WaitForSysTick();
	}
}
