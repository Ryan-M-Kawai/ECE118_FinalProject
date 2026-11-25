#include <BOARD.h>
#include <IO_Ports.h>
#include <timers.h>
#include <solenoidTest.h>
#define FLYWHEEL_PORT PORTX
#define FLYWHEEL_PIN  PIN3
#define SOLENOID_PORT PORTX
#define SOLENOID_PIN PIN10
#define SPINDEX_PORT PORTX
#define SPINDEX_PIN PIN4
//
//int main(void) {
//    BOARD_Init();
//    TIMERS_Init();
//
//    // Configure solenoid control pin as an output.
//    IO_PortsSetPortOutputs(SOLENOID_PORT, SOLENOID_PIN);
//
//    // Start with the solenoid OFF.
//    IO_PortsClearPortBits(SOLENOID_PORT, SOLENOID_PIN);
//
//    while (1) {
//        // Turn solenoid ON.
//        IO_PortsSetPortBits(SOLENOID_PORT, SOLENOID_PIN);
//
//        // Keep it ON for 50 ms.
//        TIMERS_SetTimer(1, 50);
//        TIMERS_StartTimer(1);
//
//        while (TIMERS_IsTimerExpired(1) != TIMER_EXPIRED) {
//        }
//
//        // Turn solenoid OFF.
//        IO_PortsClearPortBits(SOLENOID_PORT, SOLENOID_PIN);
//
//        // Wait 3 seconds before firing again.
//        TIMERS_SetTimer(1, 3000);
//        TIMERS_StartTimer(1);
//
//        while (TIMERS_IsTimerExpired(1) != TIMER_EXPIRED) {
//        }
//    }
//}

void Flywheel_Init(void) {
    IO_PortsSetPortOutputs(FLYWHEEL_PORT, FLYWHEEL_PIN);
    IO_PortsClearPortBits(FLYWHEEL_PORT, FLYWHEEL_PIN);
}

void Flywheel_Start(void) {
    IO_PortsSetPortBits(FLYWHEEL_PORT, FLYWHEEL_PIN);
}

void Flywheel_Stop(void) {
    IO_PortsClearPortBits(FLYWHEEL_PORT, FLYWHEEL_PIN);
}
void Solenoid_Init(void) {
    IO_PortsSetPortOutputs(SOLENOID_PORT, SOLENOID_PIN);
    IO_PortsClearPortBits(SOLENOID_PORT, SOLENOID_PIN);
}
void Solenoid_Start(void){
     IO_PortsSetPortBits(SOLENOID_PORT, SOLENOID_PIN);
}
void Solenoid_Stop(void){
        IO_PortsClearPortBits(SOLENOID_PORT, SOLENOID_PIN);

}
void Spindexer_Init(void){
    IO_PortsSetPortOutputs(SPINDEX_PORT, SPINDEX_PIN);
    
    IO_PortsClearPortBits(SPINDEX_PORT, SPINDEX_PIN);
}
void Spindexer_Start(void){
         IO_PortsSetPortBits(SPINDEX_PORT, SPINDEX_PIN);

}
void Spindexer_Stop(void){
         IO_PortsClearPortBits(SPINDEX_PORT, SPINDEX_PIN);

}