# ECE118 Intro to Mechatronics Final Project (UCSC Fall 2026)
# Sluggy Potter and the Philosopher's Slime
 An autonomous mecanum-wheeled robot built on a Digilent Uno32 (PIC32MX320F128H) and programmed in C using MPLAB X IDE with the Events & Services Framework as a hierarchical state machine (HSM).

---

## 1. Project Requirements

### Game objective
- Starting from the center of the field, it navigates the arena using tape sensors, laps the perimeter counterclockwise, and uses its bumpers to detect and recover from obstacles.
- Locate and Hit a stationary opponent **twice**.
- Put a ball through the **banner-marked hole** on **two of the three** of the towers.

### Environment and assumptions
- Large **tape perimeter** with a smaller **tape cross** in the center of the field.
- The robot **starts in the middle** of the field.
- The opponent's **2 kHz Infrared beacon** 
- Paths may be blocked by the opponent or other immovable objects.
- There is **no feedback on whether a hit or shot scored**, so shot and retry decisions rely on alignment, shot count, and timers.
- **Opponent** (blue), **our robot** (red), **obstacle** (black), and tower positions on the edges are randomly generated

### Randomly generated field examples
![Alt text](random_field_examples/Field_0.png)
![Alt text](random_field_examples/Field_1.png)

### Navigation behavior
- Starting from the center of the field, it navigates the arena using tape sensors,  and uses its bumpers to detect and recover from obstacles. 
- It laps the perimeter counterclockwise, and when it detects a tower, it strafes to the right and fires a ping pong ball into a hoop.
- After shooting two towers, the robot moves to the middle and spins around to find the enemy
- After locating the enemys beacon, the robot drives forward until it bumps the enemy and starts shooting it. 

### Deliverables
1. **Behavior design**: basic functions (e.g. `TurnLeft(int speed)`), events (e.g. `Left_bumper_hit`), and composite events. Must explain alignment and when to fire.
2. **Implementation** of events and services using the ES_Framework templates.
3. **Simulation** ROS 2 3D sim of the robot's CAD model driving the field, following tape from simulated tape sensors and reacting to front bumps, with the MPLAB X HSM ported into the sim.
4. **Hiearchal State Machine** HSM of the robots behavior

---

## 2. Hardware

| Subsystem | Details |
|---|---|
| Controller | Digilent **Uno32** (PIC32MX320F128H, 80 MHz SYSCLK, 40 MHz peripheral bus) with the CMPE-118 **IO board** stack (ports V-Z) |
| Bootloader | ds30 |
|Beacon Detector | Ir phototransistor connected to a voltage divider, comparator, peak detector, Amplifier, 6th order band pass filter, and 2 10-1 amplidiers|
| Drivetrain | 4 **mecanum wheels** in an X layout; each motor on an H-bridge with 2 direction inputs + 1 PWM |
| Bumpers | 4 corner bumpers (FR, FL, BR, BL), read as **analog** levels on the A/D |
| Tape sensors | IR reflective sensors, with right-side sensors (FR, MR) mounted **inboard of the wheels** |
| Solenoid |  driven in 50 ms pulses to push ping pong balls into towers|
| Power | Battery monitored through the A/D (`BAT_VOLTAGE`) |

### Pin map (from source)

**Motors** (`Motor.c`)

| Motor | PWM pin | Direction port | Direction pins |
|---|---|---|---|
| 1, front left | `PWM_PORTZ06` | PORTZ | PIN3, PIN5 |
| 2, front right | `PWM_PORTY10` | PORTZ | PIN7, PIN9 |
| 3, back left | `PWM_PORTX11` | PORTY | PIN3, PIN5 |
| 4, back right | `PWM_PORTY04` | PORTY | PIN7, PIN9 |

> `PWM_PORTY12` is noted in the source as not working.

**Bumpers** (`bumpers.c`)

| Bumper | A/D pin |
|---|---|
| Front right | `AD_PORTW6` |
| Front left | `AD_PORTW5` |
| Back right | `AD_PORTW7` |
| Back left | `AD_PORTW8` |

Pressed when the reading is above 700; released below 300; 10-count debounce.


---

## 3. Software Architecture

### Framework
ES_Framework (2nd gen) with one service (`NUM_SERVICES 1`): the top-level HSM (`TopHSM.c/.h`), posted to by timer 0 and the event checkers.

### Event checkers (`ES_Configure.h`)
```
EVENT_CHECK_LIST: TemplateCheckBattery, CHECK_TAPE_DETECTOR, CHECK_BUMPERS
```

### Events
`BATTERY_CONNECTED`, `BATTERY_DISCONNECTED`, `FR_TAPE_DETECTED`,`FL_TAPE_DETECTED`,`MR_TAPE_DETECTED`, `FR_TAPE_LOST`,`FL_TAPE_LOST`,`MR_TAPE_LOST`,`CROSS_DETECTED`, `TOWER_DETECTED`, `BUMP_DETECTED`, `BUMP_LOST`, `RECOVERED`, `CROSS_DETECTED`, `LINE_DETECTED`,`OPP_DETECTED`,`ES_TIMEOUT`, `ES_EXIT`, `ES_ENTRY`, 

### Top-level HSM states (`TopHSM.c`)
![Alt text](statemachine/Top_Level.png)
```
InitPState -> DriveState
DriveState        --TAPE_DETECTED-->      OnLineState
OnLineState --CROSS_DETECTED-->          
DriveState
OnLineState --shot two towers -->
FindOppState
(any)             --BUMP_DETECTED-->      BumpedState
```
## On Line State
![Alt text](statemachine/Top_Level.png)
## Bumped State
![Alt text](statemachine/Bumped.png)
## Find Opp State
![Alt text](statemachine/Find_Opp.png)

### Motion primitives (`Motor.c`)
`forward`, `backward`, `turnLeft`, `turnRight`, `strafeLeft`, `strafeRight`, `strafeForward{Left,Right}`, `strafeBackward{Left,Right}`, `stopMotors`, and `runMotor(motor, speed, direction)`. Speed is a PWM duty value of 0-1000; 

---

## 4. Repository Layout

| File | Purpose |
|---|---|
| `newmainXC16.c` | Bring-up `main()` for hardware tests (bumpers and IR sensors, motor tests commented out) |
| `TopHSM.c / .h` | Top-level HSM |
| `TemplateSubHSM.c / .h`, `TemplateFSM.c / .h`, `TemplateService.c / .h` | Course templates (commented out) |
| `EventChecker.c / .h` | Event checker template and battery checker, plus test harness |
| `ES_Configure.h` | Events, event checker list, timers, services |
| `ES_Framework.c`, `ES_CheckEvents.c`, `ES_Queue.c`, `ES_Timers.c`, `ES_PostList.c`, `ES_TattleTale.c`, `ES_KeyboardInput.c`, `TemplateES_Main.c` | Framework internals and template main (mostly commented out) |
| `Motor.c` | Mecanum drive primitives |
| `bumpers.c` | Analog bumper reading and debouncing |
| `solenoidTest.c` | Solenoid init and punch |
| `tape_detector.*` | Tape/IR sensor module (not included in the files provided) |
| `AD.c`, `pwm.c`, `timers.c`, `serial.c`, `IO_Ports.c`, `LED.c`, `BOARD.c` | CMPE-118 hardware abstraction library |
| `roach.c` | Lab reference code for the Roach robot (not used by this project) |

---

## 5. Build and Run

**Tools:** MPLAB X IDE with the XC32 compiler. The sources include `xc.h` and `sys/attribs.h`.

1. Create or open the MPLAB X project for the PIC32MX320F128H (Uno32).
2. Add all `.c` files and include directories for the course libraries.
3. For **ES_Framework** runs, use a `main` that calls `BOARD_Init()`, your hardware init functions, `ES_Initialize()`, and `ES_Run()` (see `TemplateES_Main.c`).
4. For **hardware bring-up**, use `newmainXC16.c`. Only one `main()` may exist in the project at a time.
5. Program through the ds30 bootloader.
6. Open a serial terminal at **115200 baud** for `printf` output.

Bring-up test harnesses are enabled by defining `EVENTCHECKER_TEST`, `AD_TEST`, `PWM_TEST`, `LED_TEST`, `IO_PORTS_TEST`, `SERIAL_TEST`, `TIMERS_TEST`, or `ROACH_TEST` (each defines its own `main`).

---