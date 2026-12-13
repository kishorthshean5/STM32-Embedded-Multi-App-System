// Calculator app

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "calc.h"
#include "display.h"
#include "touchpad.h"

#define NMAX 4 // Maximum number of operands

static Press_t operation;       // Selected operation
static Entry_t operand[NMAX];   // Numeric operands
static bool done;               // Operand entry complete
static int count;               // Number of operands received
static int required;            // Number of operands needed
static bool needListSize;       // Waiting for Sort/Average list size
static int sortIndex;           // Current position in sorted array
static Entry_t result;          // Calculation result
static bool multiple;
static bool negativeR;
static enum {
    MENU,
    PROMPT,
    ENTRY,
    RUN,
    SHOW,
    WAIT
} state;

// Assembly subroutines to be called as functions
uint32_t Increment(uint32_t n);
uint32_t Decrement(uint32_t n);
int32_t classicFour(uint32_t op, int32_t num1, int32_t num2);
uint32_t gcd(uint32_t num1, uint32_t num2);
uint32_t Factorial(uint32_t num);
uint32_t Fibonacci(uint32_t num);
uint32_t Sort(uint32_t *A, uint32_t n);
uint32_t Average(uint32_t *nums, uint32_t count);

// Initialization
void Init_Calc(void) {
    DisplayEnable();
    TouchEnable();
}

// Runtime
void Task_Calc(void) {
    switch (state) {

    case MENU:
        // Prepare for a new operation.
        operation = NONE;

        for (int i = 0; i < NMAX; i++) {
            operand[i] = 0;
        }

        count = 0;
        required = 0;
        needListSize = false;
        sortIndex = 0;
        result = 0;
        multiple = false;
        negativeR = false;

        // Display menu.
        DisplayPrint(CALC, 0, "1:I 2:D 3:CF 4:G");
        DisplayPrint(CALC, 1, "5:F 6:FI 7:S 8:A");

        state = PROMPT;
        break;

    case PROMPT:
        // Select an operation if one has not been selected yet.
        if (operation == NONE) {
            operation = TouchInput(CALC);

            switch ((int)operation) {

            case 1: // Increment
            case 2: // Decrement
            case 5: // Factorial
            case 6: // Fibonacci
                required = 1;
                break;

            case 4: // GCD
                required = 2;
                break;

            case 3: // Classic Four
                // Operation code, first number, second number.
                required = 3;
                break;

            case 7: // Sort
            case 8: // Average
                // Ask for the list size before collecting values.
            	multiple = true;
                needListSize = true;
                break;

            default:
                operation = NONE;
                break;
            }
        }

        if (operation != NONE) {
            if (needListSize) {
            	DisplayPrint(CALC, 0, "How many? 1-4");
                operand[0] = 0;
                state = ENTRY;
            }
            else if (count < required) {
            	if (count == 0 && multiple)
            		DisplayPrint(CALC, 0, "Enter a number1:");
            	else if (count == 1 && multiple)
            		DisplayPrint(CALC, 0, "Enter a number2:");
            	else if (count == 2 && multiple)
            		DisplayPrint(CALC, 0, "Enter a number3:");
            	else if (count == 3 && multiple)
            	    DisplayPrint(CALC, 0, "Enter a number4:");
            	if (required == 1)
            		DisplayPrint(CALC, 0, "Enter a number:");
            	else {
            		if (count == 0 && required == 3 && !multiple)
            			DisplayPrint(CALC, 0, "1:SM 2:S 3:M 4:D");
            		if (count == 1 && required == 3 && !multiple)
            			DisplayPrint(CALC, 0, "Enter a number1:");
            		else if (count == 2 && required == 3 && !multiple)
            			DisplayPrint(CALC, 0, "Enter a number2:");

            		if (required == 2) {
            			if (count == 0)
            				DisplayPrint(CALC, 0, "Enter a number1:");
            			else if (count == 1)
            				DisplayPrint(CALC, 0, "Enter a number2:");
            		}
            	}
                state = ENTRY;
            }
            else {
                state = RUN;
            }
        }
        break;

    case ENTRY:
        done = TouchEntry(CALC, &operand[count]);
        DisplayPrint(CALC, 1, "%u", operand[count]);

        if (done) {
            if (needListSize) {
                if (operand[0] >= 1 && operand[0] <= NMAX) {
                    required = operand[0];
                    operand[0] = 0;
                    needListSize = false;
                }
                else {
                	DisplayPrint(CALC, 0, "Use 1 to 4");
                    operand[0] = 0;
                }
            }
            else {
                count++;
            }

            state = PROMPT;
        }
        break;

    case RUN:
        DisplayPrint(CALC, 0, "Calculating...");
        DisplayPrint(CALC, 1, "");

        state = SHOW;

        switch ((int)operation) {

        case 1:
            result = Increment(operand[0]);
            break;

        case 2:
            result = Decrement(operand[0]);
            break;

        case 3:
        	if (operand[1] < operand[2]){
        		negativeR = true;
        		break;
        	}
            result = classicFour(
                operand[0],
                operand[1],
                operand[2]
            );
            break;

        case 4:
            result = gcd(operand[0], operand[1]);
            break;

        case 5:
            result = Factorial(operand[0]);
            break;

        case 6:
            result = Fibonacci(operand[0]-1);
            break;

        case 7:
            Sort(operand, count);
            sortIndex = 0;
            break;

        case 8:
            result = Average(operand, count);
            break;

        default:
            break;
        }
        break;

    case SHOW:
        if ((int)operation == 7) {
            // Show one sorted value at a time.
            DisplayPrint(
                CALC,
                0,
                "Sorted %d/%d",
                sortIndex + 1,
                count
            );
            DisplayPrint(CALC, 1, "%u", operand[sortIndex]);
        }
        else if ((int) operation == 8){
        	DisplayPrint(CALC, 0, "Average: ");
        	DisplayPrint(CALC, 1, "%u.%u", (result/10), (result%10));
        }
        else if (negativeR){
        	DisplayPrint(CALC, 0, "Result:");
        	result = operand[2] - operand[1];
        	DisplayPrint(CALC, 1, "-%u", result);
        }
        else {
            // Other operations have one result.
            DisplayPrint(CALC, 0, "Result:");
            DisplayPrint(CALC, 1, "%u", result);
        }

        state = WAIT;
        break;

    case WAIT:
        if ((int)operation == 7) {
            // NEXT advances to the next sorted value.
            if (TouchInput(CALC) == NEXT) {
                sortIndex++;

                if (sortIndex < count) {
                    state = SHOW;
                }
                else {
                    // The last value has already been shown.
                    state = MENU;
                }
            }
        }
        else {
            // For other operations, any pad returns to the menu.
            if (TouchInput(CALC) != NONE) {
                state = MENU;
            }
        }
        break;
    }
}
