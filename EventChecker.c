/*
 * File:   TemplateEventChecker.c
 * Author: Gabriel Hugh Elkaim
 *
 * Template file to set up typical EventCheckers for the  Events and Services
 * Framework (ES_Framework) on the Uno32 for the CMPE-118/L class. Note that
 * this file will need to be modified to fit your exact needs, and most of the
 * names will have to be changed to match your code.
 *
 * This EventCheckers file will work with both FSM's and HSM's.
 *
 * Remember that EventCheckers should only return TRUE when an event has occured,
 * and that the event is a TRANSITION between two detectable differences. They
 * should also be atomic and run as fast as possible for good results.
 *
 * This file includes a test harness that will run the event detectors listed in the
 * ES_Configure file in the project, and will conditionally compile main if the macro
 * EVENTCHECKER_TEST is defined (either in the project or in the file). This will allow
 * you to check you event detectors in their own project, and then leave them untouched
 * for your project unless you need to alter their post functions.
 *
 * Created on September 27, 2013, 8:37 AM
 */

/*******************************************************************************
 * MODULE #INCLUDE                                                             *
 ******************************************************************************/

#include "ES_Configure.h"
#include "EventChecker.h"
#include "ES_Events.h"
#include "serial.h"
#include "AD.h"
#include "tape_detector.h"
#include "bumpers.h"
#include "TemplateService.h"
#include "stdio.h"

#include "ES_Timers.h"
/*******************************************************************************
 * MODULE #DEFINES                                                             *
 ******************************************************************************/
#define BATTERY_DISCONNECT_THRESHOLD 175 //was 175
#define IR_SENSOR_PIN_FL AD_PORTV3 
#define IR_SENSOR_PIN_BANNER AD_PORTV4
#define IR_SENSOR_PIN_BL AD_PORTV6
#define IR_SENSOR_PIN_FR AD_PORTV5
#define IR_SENSOR_PIN_BR AD_PORTV7
#define IR_SENSOR_PIN_MR AD_PORTV8
//#define IR_SENSOR_PIN_M AD_PORTW3

#define IR_THRESH_HIGH 700   // must reach this to count as "above"
#define IR_THRESH_LOW   300   // must drop below this to count as "below"
#define IR_MAX_PINS      8
#define DEBOUNCE_MS 20

#define FR_BUMPER_PIN AD_PORTW5
#define FL_BUMPER_PIN AD_PORTW7
#define BR_BUMPER_PIN AD_PORTW6
#define BL_BUMPER_PIN AD_PORTW8

#define ARM_RISE  40 
#define BEACON_SAMPLES  5
#define PEAK_MIN      100   // ignore "peaks" in the noise floor
#define PEAK_DROP      15 
#define SWEEP_MS      10000   // tune: time for the robot to spin >= 360 degrees at your turn speed
#define PEAK_TOL        5  
#define BEACON_PIN AD_PORTW4
#define CLOSE_THRESHOLD   570
#define CLOSE_HYST         30   


#define BUMPER_HIGH 1000
#define BUMPER_LOW 300

/*******************************************************************************
 * EVENTCHECKER_TEST SPECIFIC CODE                                                             *
 ******************************************************************************/

//#define EVENTCHECKER_TEST
#ifdef EVENTCHECKER_TEST
#include <stdio.h>
#define SaveEvent(x) do {eventName=__func__; storedEvent=x;} while (0)

static const char *eventName;
static ES_Event storedEvent;
#endif

/*******************************************************************************
 * PRIVATE FUNCTION PROTOTYPES                                                 *
 ******************************************************************************/
/* Prototypes for private functions for this EventChecker. They should be functions
  relevant to the behavior of this particular event checker */
/*******************************************************************************
 * PRIVATE MODULE VARIABLES                                                    *
 ******************************************************************************/

/* Any private module level variable that you might need for keeping track of
  events would be placed here. Private variables should be STATIC so that they
  are limited in scope to this module. */


/*******************************************************************************
 * PUBLIC FUNCTIONS                                                            *
 ******************************************************************************/

/**
 * @Function TemplateCheckBattery(void)
 * @param none
 * @return TRUE or FALSE
 * @brief This function is a prototype event checker that checks the battery voltage
 *        against a fixed threshold (#defined in the .c file). Note that you need to
 *        keep track of previous history, and that the actual battery voltage is checked
 *        only once at the beginning of the function. The function will post an event
 *        of either BATTERY_CONNECTED or BATTERY_DISCONNECTED if the power switch is turned
 *        on or off with the USB cord plugged into the Uno32. Returns TRUE if there was an 
 *        event, FALSE otherwise.
 * @note Use this code as a template for your other event checkers, and modify as necessary.
 * @author Gabriel H Elkaim, 2013.09.27 09:18
 * @modified Gabriel H Elkaim/Max Dunne, 2016.09.12 20:08 */
uint8_t TemplateCheckBattery(void) {
    static ES_EventTyp_t lastEvent = BATTERY_DISCONNECTED;
    ES_EventTyp_t curEvent;
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;
    uint16_t batVoltage = AD_ReadADPin(BAT_VOLTAGE); // read the battery voltage

    if (batVoltage > BATTERY_DISCONNECT_THRESHOLD) { // is battery connected?
        curEvent = BATTERY_CONNECTED;
    } else {
        curEvent = BATTERY_DISCONNECTED;
    }
    if (curEvent != lastEvent) { // check for change from last time
        thisEvent.EventType = curEvent;
        thisEvent.EventParam = batVoltage;
        returnVal = TRUE;
        lastEvent = curEvent; // update history
#ifndef EVENTCHECKER_TEST           // keep this as is for test harness
        //PostGenericService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif   
    }
    return (returnVal);
}

uint8_t IR_Changed_FL(void) {
    static unsigned char onTape = 0; // assume off tape at boot
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    unsigned int irCurr = AD_ReadADPin(IR_SENSOR_PIN_FL);
    if (irCurr > 1023) return FALSE; // ERROR (pin not active)

    if (!onTape && irCurr >= IR_THRESH_HIGH) {
        onTape = 1;
        thisEvent.EventType = FL_TAPE;
        printf("Threshhigh\n");
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    } else if (onTape && irCurr < IR_THRESH_LOW) {
        onTape = 0;
        thisEvent.EventType = FL_TAPE_LOST;
        printf("Threshlow\n");
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    }

    return returnVal;
}

uint8_t IR_Changed_ML(void) {
    static unsigned char onTape = 0; // assume off tape at boot
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    unsigned int irCurr = AD_ReadADPin(IR_SENSOR_PIN_BANNER);
    if (irCurr > 1023) return FALSE; // ERROR (pin not active)
    //printf("BAnner ADC %d \n", irCurr);

    if (!onTape && irCurr >= IR_THRESH_HIGH + 100) {
        onTape = 1;
        thisEvent.EventType = TOWER_DETECTED;

        returnVal = TRUE;

#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    } else if (onTape && irCurr < IR_THRESH_LOW) {
        onTape = 0;
        thisEvent.EventType = TOWER_LOST;

        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    }

    return returnVal;
}

uint8_t IR_Changed_BL(void) {
    static unsigned char onTape = 0; // assume off tape at boot
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    unsigned int irCurr = AD_ReadADPin(IR_SENSOR_PIN_BL);
    if (irCurr > 1023) return FALSE; // ERROR (pin not active)

    if (!onTape && irCurr >= IR_THRESH_HIGH) {
        onTape = 1;
        thisEvent.EventType = BL_TAPE;
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    } else if (onTape && irCurr < IR_THRESH_LOW) {
        onTape = 0;
        thisEvent.EventType = BL_TAPE_LOST;
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    }

    return returnVal;
}

uint8_t IR_Changed_FR(void) {

    static unsigned char onTape = 0; // assume off tape at boot
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    unsigned int irCurr = AD_ReadADPin(IR_SENSOR_PIN_FR);
    if (irCurr > 1023) return FALSE; // ERROR (pin not active)

    if (!onTape && irCurr >= IR_THRESH_HIGH) {
        onTape = 1;
        thisEvent.EventType = FR_TAPE;
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);

#else
        SaveEvent(thisEvent);
#endif
    } else if (onTape && irCurr < IR_THRESH_LOW) {
        onTape = 0;
        thisEvent.EventType = FR_TAPE_LOST;
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    }

    return returnVal;
}

uint8_t IR_Changed_MR(void) {
    static unsigned char onTape = 0; // assume off tape at boot
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    unsigned int irCurr = AD_ReadADPin(IR_SENSOR_PIN_MR);
    if (irCurr > 1023) return FALSE; // ERROR (pin not active)

    if (!onTape && irCurr >= IR_THRESH_HIGH) {
        onTape = 1;
        thisEvent.EventType = MR_TAPE;
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    } else if (onTape && irCurr < IR_THRESH_LOW) {
        onTape = 0;
        thisEvent.EventType = MR_TAPE_LOST;

        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    }

    return returnVal;
}

uint8_t IR_Changed_BR(void) {
    static unsigned char onTape = 0; // assume off tape at boot
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    unsigned int irCurr = AD_ReadADPin(IR_SENSOR_PIN_BR);
    if (irCurr > 1023) return FALSE; // ERROR (pin not active)

    if (!onTape && irCurr >= IR_THRESH_HIGH) {
        onTape = 1;
        thisEvent.EventType = BR_TAPE;
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    } else if (onTape && irCurr < IR_THRESH_LOW) {
        onTape = 0;
        thisEvent.EventType = BR_TAPE_LOST;
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    }

    return returnVal;
}
//
//uint8_t IR_Changed_Center(void) {
//    static unsigned char onTape = 0; // assume off tape at boot
//    ES_Event thisEvent;
//    uint8_t returnVal = FALSE;
//
//    unsigned int irCurr = AD_ReadADPin(IR_SENSOR_PIN_M);
//    if (irCurr > 1023) return FALSE; // ERROR (pin not active)
//
//    if (!onTape && irCurr >= IR_THRESH_HIGH) {
//        onTape = 1;
//        thisEvent.EventType = CENTER_TAPE;
//        returnVal = TRUE;
//#ifndef EVENTCHECKER_TEST
//        PostTemplateService(thisEvent);
//#else
//        SaveEvent(thisEvent);
//#endif
//    } else if (onTape && irCurr < IR_THRESH_LOW) {
//        onTape = 0;
//        thisEvent.EventType = CENTER_TAPE_LOST;
//
//        returnVal = TRUE;
//#ifndef EVENTCHECKER_TEST
//        PostTemplateService(thisEvent);
//#else
//        SaveEvent(thisEvent);
//#endif
//    }
//
//    return returnVal;
//}

uint8_t FR_Bumper(void) {
    static int prev = 0;
    static int count = 0;
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    int curr = (int) AD_ReadADPin(FR_BUMPER_PIN) > BUMPER_HIGH;
    static uint8_t armed = 0;
    if (!armed) {
        if (!curr) armed = 1; // seen released at least once
        return FALSE;
    }

    if (curr == prev) {
        count = 0;
    } else {
        count++;
        if (count >= DEBOUNCE_MS) {
            prev = curr;
            count = 0;
            if (curr) {
                thisEvent.EventType = BUMP_DETECTED;

                returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
                PostTemplateService(thisEvent);
#else
                SaveEvent(thisEvent);
#endif
            } else {
                thisEvent.EventType = BUMP_LOST;

                returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
                PostTemplateService(thisEvent);
#else
                SaveEvent(thisEvent);
#endif
            }

        }
    }
    return returnVal;
}

uint8_t FL_Bumper(void) {
    static int prev = 0;
    static int count = 0;
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    int curr = (int) AD_ReadADPin(FL_BUMPER_PIN) > BUMPER_HIGH;
    static uint8_t armed = 0;
    if (!armed) {
        if (!curr) armed = 1; // seen released at least once
        return FALSE;
    }

    if (curr == prev) {
        count = 0;
    } else {
        count++;
        if (count >= DEBOUNCE_MS) {
            prev = curr;
            count = 0;
            if (curr) {
                thisEvent.EventType = BUMP_DETECTED;

                returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
                PostTemplateService(thisEvent);
#else
                SaveEvent(thisEvent);
#endif
            } else {
                thisEvent.EventType = BUMP_LOST;

                returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
                PostTemplateService(thisEvent);
#else
                SaveEvent(thisEvent);
#endif
            }

        }
    }
    return returnVal;
}

uint8_t BR_Bumper(void) {
    static int prev = 0;
    static int count = 0;
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    int curr = (int) AD_ReadADPin(BR_BUMPER_PIN) > BUMPER_HIGH;
    static uint8_t armed = 0;
    if (!armed) {
        if (!curr) armed = 1; // seen released at least once
        return FALSE;
    }

    if (curr == prev) {
        count = 0;
    } else {
        count++;
        if (count >= DEBOUNCE_MS) {
            prev = curr;
            count = 0;
            if (curr) {
                thisEvent.EventType = BUMP_DETECTED;
                returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
                PostTemplateService(thisEvent);
#else
                SaveEvent(thisEvent);
#endif

            } else {
                thisEvent.EventType = BUMP_LOST;

                returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
                PostTemplateService(thisEvent);
#else
                SaveEvent(thisEvent);
#endif
            }

        }
    }
    return returnVal;
}

uint8_t BL_Bumper(void) {
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;
    static int prev = 0;
    static int count = 0;
    int curr = (int) AD_ReadADPin(BL_BUMPER_PIN) > BUMPER_HIGH;
    static uint8_t armed = 0;
    if (!armed) {
        if (!curr) armed = 1; // seen released at least once
        return FALSE;
    }

    if (curr == prev) {
        count = 0;
    } else {
        count++;
        if (count >= DEBOUNCE_MS) {
            prev = curr;
            count = 0;
            if (curr) {
                thisEvent.EventType = BUMP_DETECTED;
                returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
                PostTemplateService(thisEvent);
#else
                SaveEvent(thisEvent);
#endif
            } else {
                thisEvent.EventType = BUMP_LOST;
                returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
                PostTemplateService(thisEvent);
#else
                SaveEvent(thisEvent);
#endif
            }

        }
    }
    return returnVal;
}

uint8_t Beacon_Detector2(void) {
    static int samples[BEACON_SAMPLES];
    static uint8_t index = 0;
    static uint8_t initialized = FALSE;
    static uint8_t isClose = FALSE; // latch: one event per crossing
    ES_Event thisEvent;
    uint8_t returnVal = FALSE;

    int raw = (int) AD_ReadADPin(BEACON_PIN);

    if (!initialized) { // fill the filter on first call
        for (int i = 0; i < BEACON_SAMPLES; i++) samples[i] = raw;
        initialized = TRUE;
    }

    samples[index] = raw;
    index = (index + 1) % BEACON_SAMPLES;
    int sum = 0;
    for (int i = 0; i < BEACON_SAMPLES; i++) sum += samples[i];
    int currAvg = sum / BEACON_SAMPLES;

    if (!isClose && currAvg >= CLOSE_THRESHOLD) {
        isClose = TRUE; // rising edge
        thisEvent.EventType = CLOSE_ENOUGH;
        returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);
#else
        SaveEvent(thisEvent);
#endif
    } else if (isClose && currAvg < (CLOSE_THRESHOLD - CLOSE_HYST)) {
        isClose = FALSE; // fell back out, re-arm
    }

    return returnVal;
}
static uint8_t scanning = FALSE;
static uint8_t scanReset = TRUE;

// Call with TRUE on entry to the spin state, FALSE on exit.

void Beacon_SetScanning(uint8_t on) {
    scanning = on;
    scanReset = TRUE;
}
uint8_t Beacon_Detector(void) {
    static int samples[BEACON_SAMPLES] = {0};
    static uint8_t index = 0;
    static int bestMax = 0;
    static uint32_t sweepStart = 0;
    static uint8_t sweeping = TRUE, peakPosted = FALSE, armed = FALSE;
    ES_Event thisEvent;

    int raw = (int) AD_ReadADPin(BEACON_PIN);

    if (scanReset) {
        for (int i = 0; i < BEACON_SAMPLES; i++) samples[i] = raw;
        bestMax = 0;
        sweepStart = ES_Timer_GetTime();
        sweeping = TRUE;
        peakPosted = FALSE;
        armed = FALSE;              // new
        scanReset = FALSE;
    }

    samples[index] = raw;
    index = (index + 1) % BEACON_SAMPLES;
    int sum = 0;
    for (int i = 0; i < BEACON_SAMPLES; i++) sum += samples[i];
    int currAvg = sum / BEACON_SAMPLES;

    if (!scanning || peakPosted) return FALSE;
    
    // Phase 1: sweep
    if (sweeping) {
        if (currAvg > bestMax) bestMax = currAvg;
        if ((ES_Timer_GetTime() - sweepStart) >= SWEEP_MS) {
            if (bestMax < PEAK_MIN) {       // saw nothing, sweep again
                bestMax = 0;
                sweepStart = ES_Timer_GetTime();
            } else {
                sweeping = FALSE;
            }
        }
        return FALSE;
    }

    // Phase 2a: wait until we've rotated off the peak
    if (!armed) {
        if (currAvg < (bestMax - ARM_RISE)) armed = TRUE;
        return FALSE;
    }

    // Phase 2b: fire when the average climbs back to the max
    if (currAvg >= (bestMax - PEAK_TOL)) {
        peakPosted = TRUE;
        thisEvent.EventType = IR_PEAK;
        thisEvent.EventParam = currAvg;
#ifndef EVENTCHECKER_TEST
        PostTemplateService(thisEvent);     // not PostTemplateService
#else
        SaveEvent(thisEvent);
#endif
        return TRUE;
    }
    return FALSE;
}

uint8_t Beacon_OffCourseDetector(void) {
    static int samples[BEACON_SAMPLES];
    static uint8_t index = 0;
    static uint8_t initialized = FALSE;
    static int prevAvg = 0;
    static uint8_t dropping = FALSE; // latch: one event per drop
    ES_Event thisEvent;

    int raw = (int) AD_ReadADPin(BEACON_PIN);

    if (!initialized) { // fill the filter on first call
        for (int i = 0; i < BEACON_SAMPLES; i++) samples[i] = raw;
        prevAvg = raw;
        initialized = TRUE;
        return FALSE;
    }

    samples[index] = raw;
    index = (index + 1) % BEACON_SAMPLES;
    int sum = 0;
    for (int i = 0; i < BEACON_SAMPLES; i++) sum += samples[i];
    int currAvg = sum / BEACON_SAMPLES;

    uint8_t returnVal = FALSE;

    if (currAvg < (prevAvg - 15)) {
        if (!dropping) { // only post on the transition into "dropping"
            dropping = TRUE;
            thisEvent.EventType = OFF_COURSE;
            returnVal = TRUE;
#ifndef EVENTCHECKER_TEST
            PostTemplateService(thisEvent);
#else
            SaveEvent(thisEvent);
#endif
        }
    } else {
        dropping = FALSE; // reading steady or rising again, re-arm
    }

    prevAvg = currAvg;
    return returnVal;
}
/* 
 * The Test Harness for the event checkers is conditionally compiled using
 * the EVENTCHECKER_TEST macro (defined either in the file or at the project level).
 * No other main() can exist within the project.
 * 
 * It requires a valid ES_Configure.h file in the project with the correct events in 
 * the enum, and the correct list of event checkers in the EVENT_CHECK_LIST.
 * 
 * The test harness will run each of your event detectors identically to the way the
 * ES_Framework will call them, and if an event is detected it will print out the function
 * name, event, and event parameter. Use this to test your event checking code and
 * ensure that it is fully functional.
 * 
 * If you are locking up the output, most likely you are generating too many events.
 * Remember that events are detectable changes, not a state in itself.
 * 
 * Once you have fully tested your event checking code, you can leave it in its own
 * project and point to it from your other projects. If the EVENTCHECKER_TEST marco is
 * defined in the project, no changes are necessary for your event checkers to work
 * with your other projects.
 */
#ifdef EVENTCHECKER_TEST
#include <stdio.h>
static uint8_t(*EventList[])(void) = {EVENT_CHECK_LIST};

void PrintEvent(void);

void main(void) {
    BOARD_Init();
    /* user initialization code goes here */

    // Do not alter anything below this line
    int i;

    printf("\r\nEvent checking test harness for %s", __FILE__);

    while (1) {
        if (IsTransmitEmpty()) {
            for (i = 0; i< sizeof (EventList) >> 2; i++) {
                if (EventList[i]() == TRUE) {
                    PrintEvent();
                    break;
                }

            }
        }
    }
}

void PrintEvent(void) {
    printf("\r\nFunc: %s\tEvent: %s\tParam: 0x%X", eventName,
            EventNames[storedEvent.EventType], storedEvent.EventParam);
}
#endif