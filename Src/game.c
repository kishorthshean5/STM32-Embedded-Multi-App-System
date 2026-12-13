#include "game.h"
#include "gpio.h"
#include "systick.h"
#include <stdlib.h>
#include "display.h"

static int speed = 1000;
static Time_t startTime;
static Time_t startScreen;
static Time_t timeElapsed; // Time of mole
static int position = 0; // Current position of illuminated LED
static int points = 0;
static int hit = 0;
static enum {
    START_FIRST,
	START_SECOND,
    PLAY,
	END
} state;

void Init_Game (void) {
	state = START_FIRST;
	GPIO_PortEnable(GPIOX);
	points = 1;
	timeElapsed = TimeNow();
	DisplayColor(GAME, ORANGE);
	DisplayPrint(GAME, 0, "SW4 to start");
	DisplayPrint(GAME, 1, "SW5 to sel spd");
	srand(TimeNow());
	startTime = TimeNow();
	startScreen = TimeNow();
}

void moveMole() {
	// Move LED position randomly
	position = rand() % 8 + 1;
	GPIO_PortOutput(GPIOX, 1 << position); // Update LEDs
	timeElapsed = TimeNow();
}

void Task_Game (void) {
	switch(state) {
	case START_FIRST:
		Init_Game();
		state = START_SECOND;
		break;
	case START_SECOND:
			if ((TimePassedSince(startScreen) >= 4*speed)) {
				moveMole();
				startScreen = TimeNow();
			}
			if (GPIO_PortInput(GPIOX) & (1U << 11))
				state = PLAY;
			else if (GPIO_PortInput(GPIOX) & (1U << 12)) {
				if (speed == 1000)
					speed = 500;
				else if (speed == 500)
					speed = 250;
				else
					speed = 1000;
			}
			break;
	case PLAY:
		DisplayPrint(GAME, 0, "%d", points);
		DisplayPrint(GAME, 1, "");
		if (hit == 1 && TimePassedSince(timeElapsed) >= speed) {
			hit = 0;
			moveMole();
		}
		if ((TimePassedSince(timeElapsed) >= 4*speed))
			moveMole();
		// Hit mole if button next to illuminated LED is pressed
		if ((GPIO_PortInput(GPIOX) & 1 << (position + 8)) && hit == 0) {
			points++;
			hit = 1;
			moveMole();
		}
		else if (GPIO_PortInput(GPIOX) & ~(1 << (position + 8)) && hit == 0) {
			points--;
			hit = 1;
			moveMole();
		}
		if (TimePassedSince(startTime) >= 60000)
			state = END;
		break;
	case END:
		DisplayPrint(GAME, 0, "Game Over");
		DisplayPrint(GAME, 1, "Final score: %d", points);
		GPIO_PortOutput(GPIOX, (uint8_t)points);
		if (GPIO_PortInput(GPIOX) && TimePassedSince(startTime) >= 63000)
			state = START_FIRST;
		break;
	}
}
