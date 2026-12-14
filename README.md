# Sluggy Potter and the Philosopher's Slime

ECE118 final project (UC Santa Cruz, Fall 2026): an autonomous mecanum-wheeled robot built on a Digilent Uno32 (PIC32MX320F128H) and programmed in C with the Events & Services (ES) Framework as a hierarchical state machine (HSM).

---

## 1. Project Requirements

### Game objective
- Hit the stationary opponent **twice**.
- Put a ball through the **banner-marked hole** on each of the **two slime towers**.

### Environment and assumptions
- Large **tape perimeter** with a smaller **tape cross** in the center of the field.
- The robot **starts in the middle** of the field.
- The opponent's **2 kHz beacon** and the tower **track wires (24-26 kHz)** stay active for the whole round.
- Paths may be blocked by the opponent or other immovable objects.
- There is **no feedback on whether a hit or shot scored**, so shot and retry decisions rely on alignment, attempt count, timers, and remaining ammo.

### Current navigation behavior
- Laps the perimeter **counterclockwise**, left side facing the field interior.
- Follows the perimeter line using the **right-side tape sensors**.
- Enemy and tower handling is deferred for now.

### Deliverables
1. **Behavior design**: basic functions (e.g. `TurnLeft(int speed)`), events (e.g. `Left_bumper_hit`), and composite events. Must explain alignment and when to fire.
2. **Implementation** of events and services using the ES_Framework templates.
3. **Simulation** (optional, in progress): ROS 2 3D sim of the robot's CAD model driving the field, following tape from simulated tape sensors and reacting to front bumps, with the MPLAB X HSM ported into the sim.

---

## 2. Hardware

| Subsystem | Details |
|---|---|
| Controller | Digilent **Uno32** (PIC32MX320F128H, 80 MHz SYSCLK, 40 MHz peripheral bus) with the CMPE-118 **IO board** stack (ports V-Z) |
| Bootloader | ds30 |
| Drivetrain | 4 **mecanum wheels** in an X layout; each motor on an H-bridge with 2 direction inputs + 1 PWM |
| Bumpers | 4 corner bumpers (FR, FL, BR, BL), read as **analog** levels on the A/D |
| Tape sensors | IR reflective sensors, with right-side sensors (FR, MR) mounted **inboard of the wheels** |
| Actuator | **Solenoid** "punch" on PORTX pin 3, driven in 50 ms pulses |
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

**Solenoid** (`solenoidTest.c`): PORTX, PIN3.

---

## 3. Software Architecture

### Framework
ES_Framework (2nd gen) with one service (`NUM_SERVICES 1`): the top-level HSM (`TopHSM.c/.h`), posted to by timer 0 and the event checkers.

### Event checkers (`ES_Configure.h`)
```
EVENT_CHECK_LIST: TemplateCheckBattery, CHECK_TAPE_DETECTOR, CHECK_BUMPERS
```

### Events
`BATTERY_CONNECTED`, `BATTERY_DISCONNECTED`, `TAPE_DETECTED`, `TAPE_LOST`, `PERIMETER_DETECTED`, `BUMP_DETECTED`, `BUMP_LOST`, `RECOVERED`, `CROSS_DETECTED`, `LINE_DETECTED`

### Top-level HSM states (`TopHSM.c`)

```
InitPState -> DriveState
DriveState        --TAPE_DETECTED-->      ClassifyTapeState
DriveState        --BUMP_DETECTED-->      RecoveryState
ClassifyTapeState --TAPE_LOST-->          DriveState
ClassifyTapeState --PERIMETER_DETECTED--> OnPerimState
ClassifyTapeState --CROSS_DETECTED-->     OnCrossState
(any)             --BUMP_DETECTED-->      RecoveryState
```

Sub-state machines (`TemplateSubHSM`) are stubbed out and not yet implemented.

### Motion primitives (`Motor.c`)
`forward`, `backward`, `turnLeft`, `turnRight`, `strafeLeft`, `strafeRight`, `strafeForward{Left,Right}`, `strafeBackward{Left,Right}`, `stopMotors`, and `runMotor(motor, speed, direction)`. Speed is a PWM duty value of 0-1000; `MOTOR_SPEED` is 600.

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

## 6. Known Issues and TODO

- **`TopHSM.c` needs a pass before it will behave correctly:**
  - `RunTopLevelHSM` declares a **local** `HSMState_t CurrentState;`, which shadows the module-level variable. The `switch` runs on an uninitialized value, so the machine never keeps its state.
  - `DriveState` has no `break`, so it falls through into `ClassifyTapeState`.
  - The `ClassifyTapeState` block closes its inner `switch` early, leaving `PERIMETER_DETECTED`, `CROSS_DETECTED`, and `BUMP_DETECTED` outside any `case`, which will not compile.
  - `OnPerimState`, `OnCrossState`, and `RecoveryState` have no `case` bodies yet.
  - `TemplateSubHSM.h` is included, but its contents are commented out.
- Several `ES_Configure.h` event-checker names (`CHECK_TAPE_DETECTOR`, `CHECK_BUMPERS`) need matching functions with the `uint8_t (*)(void)` signature that post events via `PostTopLevelHSM`. The current bumper and tape code only prints to serial.
- `EventChecker.c` posts battery events through `PostGenericService`, which doesn't exist in this project. Change it to `PostTopLevelHSM`.
- Perimeter following regressed after the right-side tape sensors (FR, MR) were moved inboard of the wheels: the robot now spins or pivots left indefinitely. Re-tune the sensor thresholds and steering logic for the new geometry.
- `bumpers.c` includes `<ad.h>` (lowercase), which may fail on case-sensitive file systems.
- Blocking `TIMERS_*` delays in `Solenoid_Punch()` should be replaced with ES timers or a service once the HSM is running.
- Tower and opponent handling (beacon and track-wire detection, alignment, firing logic) are not yet implemented.
- ROS 2 simulation of the robot and field is planned but not started.

---

## 7. Notes

- `Motors_Init()` calls `BOARD_Init()` itself; avoid initializing the board twice in `main`.
- Timer 5 backs `timers.c` (1 ms tick), while the ES framework timers use Timer 1. Keep them from being enabled in the same build unless that is intended.
