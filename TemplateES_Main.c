#include <BOARD.h>
#include <xc.h>
#include <stdio.h>
#include "ES_Configure.h"
#include "ES_Framework.h"
#include <Motor.h>
#include <bumpers.h>
#include <tape_detector.h>
#include <solenoidTest.h>
void main(void)
{
    ES_Return_t ErrorType;

    //BOARD_Init();
    Motors_Init();      // note: this calls BOARD_Init() again, so remove that call from Motors_Init
    bumpers_Init();
    IRSensor_Init();
    Solenoid_Init();
    Flywheel_Init();
    Spindexer_Init();

    printf("Starting ES Framework Template\r\n");
    printf("using the 2nd Generation Events & Services Framework\r\n");


    // Your hardware initialization function calls go here

    // now initialize the Events and Services Framework and start it running
    ErrorType = ES_Initialize();
    if (ErrorType == Success) {
        ErrorType = ES_Run();

    }
    //if we got to here, there was an error
    switch (ErrorType) {
    case FailedPointer:
        printf("Failed on NULL pointer");
        break;
    case FailedInit:
        printf("Failed Initialization");
        break;
    default:
        printf("Other Failure: %d", ErrorType);
        break;
    }
    for (;;)
        ;

};

/*------------------------------- Footnotes -------------------------------*/
/*------------------------------ End of file ------------------------------*/
