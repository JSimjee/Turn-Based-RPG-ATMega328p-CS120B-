#include <avr/io.h>
#include "serialATmega.h"
// #include "timerISR.h"
#include "spiAVR.h"
#include "helper.h"
#include "ST7735.h"
#include "SNES_Controller.h"


int main(void) {
  /*
  On Arduino, these are the SPI pinouts (only SS can change)
  B5 = SCK
  B4 = CIPO
  B3 = COPI
  B2 = SS
  */
  // Set CIPO to high, as though it's an input pin
  DDRB = 0b101111;
  PORTB  = 0b010000;

  DDRC = 0b111110;
  PORTC = 0b000001;

  DDRD = 0b11111111;
  PORTD = 0b00000000;

  // PORTC for Output, PINC for Input

  serial_init(9600);

  SPI_INIT();
  ST7735_Init(0);
  PORTD &= 0b01111111;
  // We can always have the ST7735 SS at 0, since we will never write to any other SPI device, hence we can always set the ST7735 to be able to be written to

  ST7735_Clear_Screen(magenta_ST7735);

  // column range is 0-127 (0x00 to 0x7F)
  // row range is 0-159    (0x00 to 0x9F)
  
  ST7735_Clear_Screen(white_ST7735);

  while (1) {
    // ST7735_Draw_FilledIn_Box(0, cyan_ST7735);
    // ST7735_Draw_Hollow_Box(56, magenta_ST7735);
    // ST7735_Draw_Hollow_Box(65, red_ST7735);
    // ST7735_Draw_Hollow_Box(72, white_ST7735);
    // // ST7735_outputSprite(0, 64);
    // _delay_ms(50);

    // ST7735_Draw_FilledIn_Box(0, black_ST7735);
    // ST7735_Draw_Hollow_Box(56, green_ST7735);
    // ST7735_Draw_Hollow_Box(65, yellow_ST7735);
    // ST7735_Draw_Hollow_Box(72, black_ST7735);
    // // ST7735_outputSprite(1, 64);
    // _delay_ms(50);


    // JUST TESTING SNES CONTROLLER FOR NOW

    readSNESControllerValues();

    for (unsigned char i = 0; i < 12; i++) {
      if (SNESControllerValues[i]) {
        ST7735_Draw_FilledIn_Box(16+i, white_ST7735);
        ST7735_Output_Sprite(0, i);
      }
      else if (!SNESControllerValues[i]) {
        ST7735_Draw_FilledIn_Box(16+i, (i%7)+1);
        ST7735_Output_Sprite(2, i);
      }      
    }

    _delay_ms(250);
  }
} 