# STM32 Embedded Multi-App System

Bare-metal firmware for the **STM32L552ZE (Arm Cortex-M33)** that runs six small applications at the same time on one microcontroller: a security alarm, a calculator, a whack-a-mole game, a real-time clock, an environmental monitor and a DC motor speed controller. It's written in C and Arm assembly and doesn't use the ST HAL. Each peripheral is driven directly through its registers, using my own driver layer.

This repository holds my complete final lab project for an embedded systems / microprocessor interfacing course. It brings together everything built over the term into one firmware image.

---

## How it works

`main.c` runs a **cooperative super-loop** paced by SysTick. Every app has an `Init_*()` function, called once, and a non-blocking `Task_*()` state machine, called once per tick. The loop then services the shared drivers:

```c
while (1) {
    Task_Alarm();  Task_Calc();   Task_Game();
    Task_Clock();  Task_Enviro(); Task_Motor();

    UpdateIOExpanders();  UpdateDisplay();  ScanTouchpad();
    ServiceI2CRequests(); ServiceSPIRequests();

    WaitForSysTick();
}
```

None of the apps block. Slow things like I²C/SPI transfers, button timing and sensor conversions are queued or tracked with timestamps, and handled across many loop iterations. GPIO and timer interrupts only set flags or count pulses. All the real logic happens in the task functions.

The character LCD is split into **pages**, one per app, each with its own backlight colour. The touchpad sends key presses to whichever page is currently shown.

---

## The applications (`Src/`)

### 🚨 Alarm: `alarm.c`
A three-state security system (**DISARMED → ARMED → TRIGGERED**) built on GPIO interrupts.
- A PIR motion sensor triggers the alarm through a rising-edge interrupt.
- One push-button handles both actions. A **short press** (< 2 s) arms the system or resets it after a trigger. A **long press** (≥ 3 s) disarms it from any state. Press and release are timed with separate rise/fall edge callbacks.
- RGB LED status: green/blue alternate every second while armed, and the LED goes solid red when triggered. The LCD page changes colour (white / yellow / red) and events are logged with timestamps to the console.

### 🧮 Calculator: `calc.c` + `maths.s`
A touchpad-driven calculator. The C side runs the menu/prompt/entry/result state machine, and **every calculation is done in hand-written Cortex-M33 assembly**:

| Key | Operation | Assembly routine |
|---|---|---|
| 1 / 2 | Increment / Decrement | `Increment`, `Decrement` |
| 3 | Add, subtract, multiply, divide (with negative result handling) | `classicFour`: conditional `IT` blocks |
| 4 | Greatest common divisor | `gcd`: subtraction-based Euclid |
| 5 | Factorial | `Factorial`: iterative |
| 6 | Fibonacci | `Fibonacci`: recursive, with stack frames |
| 7 | Sort a list of up to 4 numbers | `Sort`: in-place bubble sort |
| 8 | Average of up to 4 numbers (shown to 1 decimal place) | `Average`: fixed-point ×10 |

The C/assembly interface follows the AAPCS calling convention (arguments in `r0–r3`, callee-saved registers pushed and popped).

### 🎯 Whack-a-Mole: `game.c`
A 60-second reaction game played on the LEDs and buttons of an I²C GPIO expander.
- A random LED lights up as the "mole". Pressing the matching button scores +1, and pressing the wrong one scores −1.
- Three difficulty speeds (1000 / 500 / 250 ms) can be chosen before starting.
- The final score is shown on the LCD and in binary on the LEDs, and the game can then be restarted.

### 🕒 Clock: `clock.c`
Reads the **RTC** (clocked from the 32.768 kHz LSE crystal) and shows the time and date. The time (`HHMMSS`) or date can be set by typing six digits on the touchpad. The digits are converted to ASCII and written back to the RTC in BCD.

### 🌡️ Environmental Monitor: `enviro.c`
Talks to a Bosch BME68x-style temperature/humidity sensor over **SPI** using a non-blocking state machine:
`WAIT_INIT → GET_PARAMS → WAIT_PARAMS → TRIGGER_MEAS → WAIT_STATUS → MEAS_READY`
- Initialises the sensor (soft reset, chip-ID read, register page selection, oversampling setup).
- Reads the factory calibration coefficients and unpacks the split humidity parameters.
- Starts measurements, polls the status register, and applies the datasheet compensation formulas. The result is shown as temperature and relative humidity to one decimal place.

### ⚙️ Motor Controller: `motor.c`
A DC motor speed controller with a quadrature encoder for feedback.
- **PWM** from TIM1 (prescaler, auto-reload and repetition counter configured) drives an H-bridge driver. The AI1/AI2 pins set direction and STBY enables it.
- A potentiometer read through the **ADC** sets the target speed (0 to 350 RPM).
- Encoder channels A and B are counted with GPIO edge interrupts. RPM is worked out on each timer update from the encoder resolution (11 pulses/rev × 34:1 gearbox) and the PWM update rate.
- Three modes, chosen on the touchpad:
  - **OL**: open loop, where duty cycle follows the potentiometer
  - **CL**: closed loop with a **PI controller**
  - **CLT**: closed loop with live tuning of Kp and Ki from the touchpad
- Direction (CW / CCW) can be switched from the touchpad. The LCD shows the mode, target RPM and measured RPM.

---

## Drivers (`Drivers/`)

The hardware abstraction layer the apps are built on. All of it works through direct register access:

| Driver | What it does |
|---|---|
| `gpio.c` | Pin enable/mode/read/write, EXTI interrupt callbacks on rising/falling edges, port-wide access to the I²C I/O expanders |
| `timer.c` | Timer clock enable, period setup (PSC/ARR/RCR), output-compare PWM modes, alternate-function pin mapping, update-interrupt callbacks |
| `adc.c` | ADC1 setup (clock source, voltage regulator, channel sequence) and software-triggered conversions |
| `rtc.c` | Backup-domain access, LSE clock selection, write-protection unlock, BCD time/date get and set |
| `i2c.c` / `spi.c` | Queued, non-blocking transfer engines serviced from the main loop |
| `display.c` | Multi-page character LCD with RGB backlight and `printf`-style output |
| `touchpad.c` | Keypad scanning and numeric entry |
| `systick.c` | 1 ms system tick, `TimeNow()` / `TimePassedSince()` timing helpers, system clock setup |
| `console.c`, `syscalls.c`, `sysmem.c` | `printf` retargeting and newlib support (the last two are STM32CubeIDE-generated) |

`Drivers/CMSIS/` contains Arm's and ST's standard CMSIS core and device headers (third-party, under their own licences).

---

## Repository layout

```
├── Src/                 # Application code (alarm, calc, game, clock, enviro, motor, main) + maths.s
├── Inc/                 # Application headers
├── Drivers/
│   ├── Src/, Inc/       # Peripheral drivers
│   └── CMSIS/           # Arm/ST device headers (third-party)
├── Startup/             # Vector table and reset handler (startup_stm32l552zetxq.s)
├── STM32L552ZETXQ_FLASH.ld / _RAM.ld   # Linker scripts
├── .project, .cproject, .settings/     # STM32CubeIDE project files
└── STM32_MultiApp Debug.launch          # ST-LINK debug configuration
```

## Hardware

- STM32 Nucleo board with **STM32L552ZE** (Cortex-M33, FPU enabled for the motor and sensor maths)
- Lab expansion board: character LCD with RGB backlight, touchpad, I²C GPIO expanders (LEDs and buttons)
- PIR motion sensor, push-button, RGB LED
- SPI temperature/humidity sensor
- DC gear motor with quadrature encoder, H-bridge motor driver and potentiometer

## Building & running

1. Open **STM32CubeIDE**, then go to *File → Import → Existing Projects into Workspace* and pick this folder.
2. Build the project (*Project → Build*). The output goes to `Debug/STM32_MultiApp.elf`.
3. Connect the board over ST-LINK and run the included **`STM32_MultiApp Debug`** launch configuration.
4. Console output (event logs) comes through the ST-LINK virtual COM port / SWV.

## Skills demonstrated

Bare-metal register-level programming · Arm Thumb-2 assembly and the AAPCS calling convention · interrupt-driven I/O · cooperative multitasking with state machines · I²C and SPI communication · ADC sampling · timer PWM generation · RTC configuration · PI closed-loop motor control · reading datasheets and reference manuals to implement drivers
