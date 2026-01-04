#include "helper.h"
#include "avr/io.h"
#include "serialATmega.h"

// TASK PERIOD = 50 ms

/*
A5 = Clock (OUTPUT) (Blue Wire on 3rd party SNES Controller)
A2 = Latch (OUTPUT) (YELLOW Wire on 3rd party SNES Controller)
A0 = Data  (INPUT)  (RED Wire on 3rd party SNES Controller)
*/

/*
This should be one function where you read all 16 items into an array, not variables 
Use one for loop with 12us delay_us, it's fine to use them in one for loop
*/

#define SNES_B      0
#define SNES_Y      1
#define SNES_SELECT 2
#define SNES_START  3
#define SNES_UP     4 
#define SNES_DOWN   5
#define SNES_LEFT   6
#define SNES_RIGHT  7
#define SNES_A      8
#define SNES_X      9
#define SNES_L      10
#define SNES_R      11

// Button order = [B, Y, SELECT, START, UP, DOWN, LEFT, RIGHT, A, X, L, R]
bool SNESControllerValues[12] = {0};
// short snes_input = 0xF000;

void readSNESControllerValues() {
  // Period of this task will be 20ms to correspond to 50Hz. You can increase period up to 100ms for 10Hz input if needed for performance
  PORTC = SetBit(PORTC, 5, 1); // Clock HIGH
  PORTC = SetBit(PORTC, 2, 1); // Latch HIGH
  _delay_us(12);
  PORTC = SetBit(PORTC, 2, 0); // Latch LOW
  _delay_us(6);

  for (unsigned char i = 0; i < 12; i++) {
    PORTC = SetBit(PORTC, 5, 0); // Clock LOW
    _delay_us(12); // change to 12
    PORTC = SetBit(PORTC, 5, 1); // Clock HIGH
    SNESControllerValues[i] = GetBit(PINC, 0);
    // snes_input = SetBit(snes_input, i, GetBit(PINC, 0));
    _delay_us(12); // change to 12
  }

  for (unsigned char i = 0; i < 4; i++) {
    PORTC = SetBit(PORTC, 5, 0); // Clock LOW
    _delay_us(12); // change to 12
    PORTC = SetBit(PORTC, 5, 1); // Clock HIGH
  }

  // serial_println(snes_input, 2);

}


/* 
  Clock = 1 // Since the controller returns data on every falling edge, 6us after latch is LOW
  Latch = 1
  delay 12us
  Latch = 0;
  delay 6us
  for (i = 1 to 12) {
    clock = 0
    delay (12 us)
    clock = 1;
    delay (12 us)
    SNESControllerValues[i] = data_pin; // Data is sent by the controller on every rising edge of the clock
  }
*/