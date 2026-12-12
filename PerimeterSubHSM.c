/*
 * File: TemplateSubHSM.c
 * Author: J. Edward Carryer
 * Modified: Gabriel H Elkaim
 *
 * Template file to set up a Heirarchical State Machine to work with the Events and
 * Services Framework (ES_Framework) on the Uno32 for the CMPE-118/L class. Note that
 * this file will need to be modified to fit your exact needs, and most of the names
 * will have to be changed to match your code.
 *
 * There is for a substate machine. Make sure it has a unique name
 *
 * This is provided as an example and a good place to start.
 *
 * History
 * When           Who     What/Why
 * -------------- ---     --------
 * 09/13/13 15:17 ghe      added tattletail functionality and recursive calls
 * 01/15/12 11:12 jec      revisions for Gen2 framework
 * 11/07/11 11:26 jec      made the queue static
 * 10/30/11 17:59 jec      fixed references to CurrentEvent in RunTemplateSM()
 * 10/23/11 18:20 jec      began conversion from SMTemplate.c (02/20/07 rev)
 */


/*******************************************************************************
 * MODULE #INCLUDE                                                             *
 ******************************************************************************/

#include "ES_Configure.h"
#include "ES_Framework.h"
#include "BOARD.h"
#include "TopHSM.h"
#include "PerimeterSubHSM.h"
#include "Motor.h"
#include "AD.h"
#include "solenoidTest.h"
//Ryan added
#include "EventChecker.h"

/*******************************************************************************
 * MODULE #DEFINES                                                             *
 ******************************************************************************/
//#define TURN_MS 3000
//

#define ADJUST_LONG_MS 1000   // Adjust turn longer than this = corner
#define CORNER_MAX_MS  2000   // Corner pivot fallback if MR_TAPE never fires

typedef enum {
    InitPSubState,
    Aligned,
    FollowPerimeter,
    Adjust,
    Corner,

    ShootTower,
    AfterShot,
    ShotTwice,

} PerimeterSubHSMState_t;
static const char *StateNames[] = {
    "InitPSubState",
    "Aligned",
    "FollowPerimeter",
    "Adjust",
    "Corner",

    "ShootTower",
    "AfterShot",
    "ShotTwice"
};



/*******************************************************************************
 * PRIVATE FUNCTION PROTOTYPES                                                 *
 ******************************************************************************/
/* Prototypes for private functions for this machine. They should be functions
   relevant to the behavior of this state machine */

/*******************************************************************************
 * PRIVATE MODULE VARIABLES                                                            *
 ******************************************************************************/
/* You will need MyPriority and the state variable; you may need others as well.
 * The type of state variable should match that of enum in header file. */

static PerimeterSubHSMState_t CurrentState = InitPSubState; // <- change name to match ENUM
static uint8_t MyPriority;


/*******************************************************************************
 * PUBLIC FUNCTIONS                                                            *
 ******************************************************************************/
static uint8_t longTurn = FALSE; // add with your other module variables
static uint8_t reallyLongTurn = FALSE;
static uint8_t onLineForALongTime = FALSE;
static uint8_t flOn = FALSE;
static uint8_t mrOn = FALSE;
static uint8_t frOn = FALSE;
static uint8_t armed = FALSE; // Seek: TRUE once we're past the cross
static int towersShot = 0;
// before the switch:

/**
 * @Function InitTemplateSubHSM(uint8_t Priority)
 * @param Priority - internal variable to track which event queue to use
 * @return TRUE or FALSE
 * @brief This will get called by the framework at the beginning of the code
 *        execution. It will post an ES_INIT event to the appropriate event
 *        queue, which will be handled inside RunTemplateFSM function. Remember
 *        to rename this to something appropriate.
 *        Returns TRUE if successful, FALSE otherwise
 * @author J. Edward Carryer, 2011.10.23 19:25 */
uint8_t InitPerimeterSubHSM(void) {
    ES_Event returnEvent;

    CurrentState = InitPSubState;
    returnEvent = RunPerimeterSubHSM(INIT_EVENT);
    towersShot = 0;
    if (returnEvent.EventType == ES_NO_EVENT) {
        return TRUE;
    }
    return FALSE;
}

/**
 * @Function RunTemplateSubHSM(ES_Event ThisEvent)
 * @param ThisEvent - the event (type and param) to be responded.
 * @return Event - return event (type and param), in general should be ES_NO_EVENT
 * @brief This function is where you implement the whole of the heirarchical state
 *        machine, as this is called any time a new event is passed to the event
 *        queue. This function will be called recursively to implement the correct
 *        order for a state transition to be: exit current state -> enter next state
 *        using the ES_EXIT and ES_ENTRY events.
 * @note Remember to rename to something appropriate.
 *       The lower level state machines are run first, to see if the event is dealt
 *       with there rather than at the current level. ES_EXIT and ES_ENTRY events are
 *       not consumed as these need to pass pack to the higher level state machine.
 * @author J. Edward Carryer, 2011.10.23 19:25
 * @author Gabriel H Elkaim, 2011.10.23 19:25 */
ES_Event RunPerimeterSubHSM(ES_Event ThisEvent) {
    uint8_t makeTransition = FALSE; // use to flag transition
    PerimeterSubHSMState_t nextState; // <- change type to correct enum
    ES_Tattle(); // trace call stack

    if (ThisEvent.EventType == FL_TAPE) flOn = TRUE;
    else if (ThisEvent.EventType == FL_TAPE_LOST) flOn = FALSE;
    if (ThisEvent.EventType == MR_TAPE) mrOn = TRUE;
    else if (ThisEvent.EventType == MR_TAPE_LOST) mrOn = FALSE;
    if (ThisEvent.EventType == FR_TAPE) frOn = TRUE;
    else if (ThisEvent.EventType == FR_TAPE_LOST) frOn = FALSE;

    switch (CurrentState) {
        case InitPSubState: // If current state is initial Psedudo State
            if (ThisEvent.EventType == ES_INIT)// only respond to ES_Init
            {
                // this is where you would put any actions associated with the
                // transition from the initial pseudo-state into the actual
                // initial state

                // now put the machine into the actual initial state
                nextState = Aligned;
                towersShot = 0;
                makeTransition = TRUE;
                ThisEvent.EventType = ES_NO_EVENT;

            }

            break;
        case Aligned:
            switch (ThisEvent.EventType) {

                case ES_ENTRY:

                    forwardRightBias(1000, 800);
                    break;
                case FR_TAPE_LOST:

                    nextState = Adjust;
                    makeTransition = TRUE;
                    ThisEvent.EventType = ES_NO_EVENT;
                    //                    }
                    break;


                case TOWER_DETECTED:
                    nextState = ShootTower;
                    makeTransition = TRUE;
                    ThisEvent.EventType = ES_NO_EVENT;
                    break;
                default:
                    break;


            }
            break;
        case Adjust: // try right first, briefly
            switch (ThisEvent.EventType) {
                case ES_ENTRY:
                    reallyLongTurn = FALSE;
                    longTurn = FALSE;
                    turnLeft(850);
                    ES_Timer_InitTimer(ADJUST_TIMER, 500);

                    ES_Timer_InitTimer(TURN_TIMER, 2500);
                    break;
                case FR_TAPE: // found it going right

                    if (longTurn == FALSE) {
                        nextState = Aligned;
                        makeTransition = TRUE;
                        ThisEvent.EventType = ES_NO_EVENT;
                        break;
                    }

                    //                    if (longTurn == TRUE && !mrOn) {
                    if (longTurn == TRUE) {
                        nextState = Corner;

                        makeTransition = TRUE;
                        ThisEvent.EventType = ES_NO_EVENT;
                        break;
                    }

                    break;
                case TOWER_DETECTED:
                    nextState = ShootTower;
                    makeTransition = TRUE;
                    ThisEvent.EventType = ES_NO_EVENT;
                    break;

                case ES_TIMEOUT:
                    switch (ThisEvent.EventParam) {

                        case ADJUST_TIMER:
                            longTurn = TRUE;
                            break;

                        case TURN_TIMER:
                            reallyLongTurn = TRUE;
                            onLineForALongTime = TRUE;
                            ThisEvent.EventType = SHOT;
                            break;

                        default:
                            break;
                    }
                    break;

                case ES_EXIT:

                    ES_Timer_StopTimer(ADJUST_TIMER); // no stale timeout later
                    ES_Timer_StopTimer(TURN_TIMER); // no stale timeout later

                    break;
                default:
                    break;
            }
            break;

        case Corner:
            switch (ThisEvent.EventType) {
                case ES_ENTRY:
                    pivotRightFR(500);
                    //ES_Timer_InitTimer(ADJUST_TIMER, 1000);
                    break;
                case MR_TAPE:
                    nextState = Aligned;
                    makeTransition = TRUE;
                    ThisEvent.EventType = ES_NO_EVENT;
                    break;
                case MR_TAPE_LOST:
                    nextState = Aligned;
                    makeTransition = TRUE;
                    ThisEvent.EventType = ES_NO_EVENT;
                    break;

                case FR_TAPE_LOST:
                    nextState = Aligned;
                    makeTransition = TRUE;
                    ThisEvent.EventType = ES_NO_EVENT;
                    break;
                case ES_EXIT:
                    break;
                default:
                    break;
            }
            break;
        case ShootTower:
            switch (ThisEvent.EventType) {
                case ES_ENTRY:
                    strafeRight(1000);
                    ES_Timer_InitTimer(ADJUST_TIMER, 850);
                    ES_Timer_InitTimer(TURN_TIMER, 1000);
                    break;
                case ES_TIMEOUT:
                    
                    if (ThisEvent.EventParam == ADJUST_TIMER) {
                        stopMotors();
                        Solenoid_Start();
                        towersShot++;
                       
                        nextState = AfterShot; // was Adjust
                        makeTransition = TRUE;
                        ThisEvent.EventType = ES_NO_EVENT;
                        //                        }
                    }
                    break;
                case ES_EXIT:

                    ES_Timer_StopTimer(ADJUST_TIMER);
                    break;
                default:
                    break;
            }
            break; // <-- was missing
        case AfterShot:
            switch (ThisEvent.EventType) {
                case ES_ENTRY:
                    if (towersShot >= 2) {
                        stopMotors();
                        ES_Timer_InitTimer(ADJUST_TIMER, 500);
                    } else {
                        strafeForwardLeft(1000);
                    }
                    break;
                case FR_TAPE: // back on the line
                    if (towersShot < 2) {
                        nextState = Aligned;
                        makeTransition = TRUE;
                        ThisEvent.EventType = ES_NO_EVENT;
                    }
                    break;
                case ES_TIMEOUT:
                    if (ThisEvent.EventParam == ADJUST_TIMER && towersShot >= 2) {
                      
                        ThisEvent.EventType = FIND_OPP;
                    }
                    break;
                case ES_EXIT:
                    Solenoid_Stop();
                    ES_Timer_StopTimer(ADJUST_TIMER);
                    break;
                default:
                    break;
            }

            break;
        case ShotTwice:
            switch (ThisEvent.EventType) {
                case ES_ENTRY:
                    ES_Timer_InitTimer(ADJUST_TIMER, 4000);

                    break;
                case ES_TIMEOUT:
                    if (ThisEvent.EventParam == ADJUST_TIMER) {
                        ThisEvent.EventType = FIND_OPP; // Top handles this
                    }
                case ES_EXIT:
                    ES_Timer_StopTimer(ADJUST_TIMER); // no stale timeout if Top leaves early
                    break;

                default: // all unhandled states fall into here
                    break;
            } // end switch on Current State
    }

    if (makeTransition == TRUE) { // making a state transition, send EXIT and ENTRY
        // recursively call the current state with an exit event
        RunPerimeterSubHSM(EXIT_EVENT); // <- rename to your own Run function
        CurrentState = nextState;
        RunPerimeterSubHSM(ENTRY_EVENT); // <- rename to your own Run function
    }

    ES_Tail(); // trace call stack end
    return ThisEvent;
}


/*******************************************************************************
 * PRIVATE FUNCTIONS                                                           *
 ******************************************************************************/

