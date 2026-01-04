#include <avr/io.h>
#include "serialATmega.h"
// #include "timerISR.h"
#include "spiAVR.h"
#include "helper.h"

#define SWRESET     0x01
#define SLPOUT      0x11
#define COLORMOD    0x3A
#define DISPON      0x29
#define MADCTL      0x36
#define COLUMN_SET  0x2A
#define ROW_SET     0x2B
#define SEND_COLORS 0X2C


void ST7735_Reset() {
  PORTD &= 0b10111111;
  _delay_ms(200);
  // delays are only a problem if they cause all the tasks to take longer than the system period
  // This is also a one-time initialization, only because clearing the display takes some time
  // If you overwrite the up-left quadrant, the other three quadrants will stay as they are, that's why the write command (0x2C) is called memory overwrite
  PORTD |= 0b01000000;
  _delay_ms(200);
}

void Send_Command(unsigned char commandToRun) {
  // SetBit(PORTD, 5, 0); // Send COMMAND
  PORTD &= 0b11011111;
  SPI_SEND(commandToRun);
}

void Send_Data(unsigned char dataToSend) {
  // SetBit(PORTD, 5, 1); // Send DATA
  PORTD |= 0b00100000;
  SPI_SEND(dataToSend);
}

void ST7735_Init(bool rightSideUp) {
  ST7735_Reset();
  Send_Command(SWRESET);
  _delay_ms(150);
  Send_Command(SLPOUT);
  _delay_ms(200);
  Send_Command(MADCTL);

  // Bit 3 is 0 b/c RGB, not BGR
  // Bit 7/6 are 0 for one addressing direction, 1 for the opposite
  if (rightSideUp) {
    Send_Data(0b11000000);
  }
  else {
    Send_Data(0b00000000);
  }

  Send_Command(COLORMOD);
  Send_Data(0x06);
  _delay_ms(10);

  Send_Command(DISPON);
  _delay_ms(200);  
}


/*
ST7735  - VCC, GND, CS, RESET, A0, SDA, SCK, LED
ST7735S - GND, VCC, SCK, SDA, RESET, RS(A0), CS, LED
GND  - GND
+5V  - VCC
B5   - SCK (clock for 8 pulses, peripheral sees clock and accepts data accordingly until 8th pulse is done)
B3   - SDA (COPI, send data to peripheral)
D6   - Reset (output)
D5   - A0 (output)
D7   - CS/SS (output, chip select, active low, peripheral determines whether to read data from COPI depending on if CS is 0 (read) or not 1 (unread)) (any pin can be your SS pin, you can have C3, D4, B1, or whatever as your SS pin, so set any one of those 3 devices to LOW and SPI_SEND will set the COPI pins, and that device whose SS you set as 0 will receive data)
+5V+R- LED
*/

// Maybe optimize this to only use 1 bit per element, since every color is only ON or OFF
unsigned char colors[9][3] = {
  {0x01, 0x01, 0x01}, // BG_Color     0, to display the background color
  {0x00, 0x00, 0x00}, // Black        1
  {0xFF, 0x00, 0x00}, // Red          2
  {0x00, 0xFF, 0x00}, // Green        3
  {0x00, 0x00, 0xFF}, // Blue         4
  {0xFF, 0xFF, 0x00}, // Yellow       5
  {0xFF, 0x00, 0xFF}, // Magenta      6
  {0x00, 0xFF, 0xFF}, // Cyan         7
  {0xFF, 0xFF, 0xFF}, // White        8
};
#define transparent_ST7735        0
#define black_ST7735              1
#define red_ST7735                2
#define green_ST7735              3
#define blue_ST7735               4
#define yellow_ST7735             5
#define magenta_ST7735            6
#define cyan_ST7735               7
#define white_ST7735              8

#define NUM_SPRITES               5

#define BackgroundColor_ST7735    8

// CONSIDER PUTTING THE SPRITES 2D ARRAY (2D because different sprites have different sizes) AND COLOR 2D ARRAY
// Edit: Every sprite will use a 16x16 box, even it takes up less space in that area. Meaning we can use a 3D array for sprites

unsigned char playerIdleGoodStates[2][2] = {
  {1,41},
  {2,41}
};
unsigned char playerIdleHurtStates[5][2] = {
  {0,41},
  {0,41},
  {0,41},
  {0,41},
  {1,41},
};
unsigned char playerIdleDeadStates[0][2] = {
  // Nothing here, just display red boxes everywhere until you can get PROGMEM working with death sprites for the player character
};
unsigned char enemy1IdleGoodStates[5][2] = {
  {3,46},
  {3,46},
  {3,46},
  {3,46},
  {4,46}
};
unsigned char enemy1IdleHurtStates[2][2] = {
  {3,46},
  {4,46}
};
unsigned char enemy1IdleDeadStates[0][2] = {
  // Nothing here, just display red boxes everywhere until you can get PROGMEM working with death sprites for the player character
};

unsigned char playerAttack1States[15][2] = {
  // Drawing intermediate boxes for disappearing enemies can be done with an if statement in the for loop. 
  {2,33},
  {2,26},
  {2,19},
  {0,20},
  {0,29},
  {0,38}, // Button press here
  {2,38},
  {2,30},
  {0,30},
  {0,38},
  {2,37},
  {2,28},
  {2,27},
  {2,34},
  {0,41}
};
unsigned char playerAttack2States[19][2] = {
  {0,41},
  {1,41},
  {2,41},
  {0,41},
  {1,41},
  {2,41},
  {0,41},
  {1,41},
  {2,41},
  {2,42}, // Add ending sprite at idle location to all three attack animations
  {2,43},
  {2,44},
  {2,45},
  {2,46}, // Button Press Here
  {2,37},
  {2,28},
  {0,27},
  {0,34},
  {0,41}
};
unsigned char enemy1AttackStates[14][2] = {
  {4,38},
  {4,30},
  {4,22},
  {4,14},
  {4,6},
  {3,13},
  {3,20},
  {3,27},
  {3,34}, // Button Press Here
  {4,42},
  {3,43},
  {4,44},
  {3,45},
  {3,46}
};
// unsigned char enemy2AttackStates[14][2] = {

bool ST7735_3DSpriteArray[5][16][16] = {
  { // Sprite 1, Arms Down
    {0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
  },
  { // Sprite 2, Arms in Middle
    {0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
  },
  { // Sprite 3, Arms High
    {0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 1, 0, 0, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
  },
  { // Sprite 4, Enemy1 Good
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0}
  },
  { // Sprite 5, Enemy1 Hurt
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0},
    {1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 1, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0},
  }
};

/*
Output the sprite by analyzing a row, and looking at the next continuous row of pixels, output to that, and don't send any COLUMN_SET or ROW_SET commands for any rows of transparent pixels. Look at the ChatGPT logs for a good explanation.

If you need a speedup, make the background a solid color, and output that background color for all pixels with '0'. 
But you need this row-by-row method if you want a background image, which might be nice. 
*/
void ST7735_Convoluted_OutputSprite (unsigned char sprite_number, unsigned char sprite_location) {
  // sprite_location is within [0, 79] and corresponds to a 16x16 box in the 128x160 display. 
  unsigned char row_number = sprite_location / 8;     // Rows are [0,7] for future use in this function
  unsigned char column_number = sprite_location % 8;      // Columns are [0,9] for future use in this function


  for (unsigned char curr_row = 0; curr_row < 16; curr_row++) {
    // Get a starting pixel and ending pixel until the starting pixel is >15, then go to the next iteration of the for loop
    
    unsigned char starting_pixel = 0;
    unsigned char ending_pixel = 0;
    while (starting_pixel < 16) {
      // Only evaluate pixels on the current row until starting_pixel is 15

      while (ST7735_3DSpriteArray[sprite_number][starting_pixel][curr_row] == 0) { // Make sure the starting_pixel is the first non-0 pixel
        starting_pixel++;
      }
      if (starting_pixel == 16) { // The whole row is transparent
        continue;
      }
      ending_pixel = starting_pixel;
      while (ending_pixel < 16 && ST7735_3DSpriteArray[sprite_number][ending_pixel][curr_row] != 0) { // Make ending_pixel match the last non-0 pixel after starting_pixel
        ending_pixel++;
      }

      // The color at [ending_pixel][curr_row] will be 0 or ending_pixel will be 16, which is we decrement ending_pixel
      ending_pixel--;
      // Output to [starting_pixel, ending_pixel]
      Send_Command(ROW_SET);
      Send_Data(0x00);
      Send_Data((row_number*16) + curr_row);
      Send_Data(0x00);
      Send_Data((row_number*16) + curr_row);

      Send_Command(COLUMN_SET);
      Send_Data(0x00);
      Send_Data((column_number*16) + starting_pixel);
      Send_Data(0x00);
      Send_Data((column_number*16) + ending_pixel);

      
      Send_Command(SEND_COLORS);
      for (unsigned char j = 0; j < ending_pixel - starting_pixel; j++) {
        Send_Data(colors[black_ST7735][0]);
        Send_Data(colors[black_ST7735][1]);
        Send_Data(colors[black_ST7735][2]);
    

        // Output to the (ending_pixel - starting_pixel) number of pixels with the color at that element
        // Send_Data(colors[ST7735_3DSpriteArray[sprite_number][starting_pixel+j][curr_row]][0]);
        // Send_Data(colors[ST7735_3DSpriteArray[sprite_number][starting_pixel+j][curr_row]][1]);
        // Send_Data(colors[ST7735_3DSpriteArray[sprite_number][starting_pixel+j][curr_row]][2]);
      }
      starting_pixel = ending_pixel + 1;
    }
  }

  return;
}

void ST7735_Output_Sprite (unsigned char sprite_number, unsigned char sprite_location) {
  // sprite_location is within [0, 79] and corresponds to a 16x16 box in the 128x160 display. 
  unsigned char row_number = sprite_location / 8;     // Rows are [0,7] for future use in this function
  unsigned char column_number = sprite_location % 8;      // Columns are [0,9] for future use in this function

  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data((row_number*16));
  Send_Data(0x00);
  Send_Data(((row_number+1)*16)-1);

  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data((column_number*16));
  Send_Data(0x00);
  Send_Data(((column_number+1)*16-1));

  Send_Command(SEND_COLORS);
  for (unsigned char i = 0; i < 16; i++) {      // i tracks the row
    for (unsigned char j = 0; j < 16; j++) {    // j tracks the column
      if (ST7735_3DSpriteArray[sprite_number][i][j] == 0) {
        Send_Data(colors[BackgroundColor_ST7735][0]);
        Send_Data(colors[BackgroundColor_ST7735][1]);
        Send_Data(colors[BackgroundColor_ST7735][2]);
      }
      else {
        Send_Data(colors[ST7735_3DSpriteArray[sprite_number][i][j]][0]);
        Send_Data(colors[ST7735_3DSpriteArray[sprite_number][i][j]][1]);
        Send_Data(colors[ST7735_3DSpriteArray[sprite_number][i][j]][2]);
      }
    }
  }

}

void ST7735_Clear_Screen(unsigned char colorIndex) {
  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(0x00);
  Send_Data(0x00);
  Send_Data(127);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(0x00);
  Send_Data(0x00);
  Send_Data(159);
  Send_Command(SEND_COLORS);
  for (short i = 0; i < 20480; i++) { // 128*160 = 20,480
    Send_Data(colors[colorIndex][0]); // Red
    Send_Data(colors[colorIndex][1]); // Green
    Send_Data(colors[colorIndex][2]); // Blue
  }
}

void ST7735_Draw_FilledIn_Box(unsigned char boxLocation, unsigned char colorIndex) {
  // 0 <= column_start, column_end <= 127
  // 0 <= row_start, row_end <= 159
  // 0 <= redColor, greenColor, blueColor <= 255

  unsigned char column_start = (boxLocation%8)*16;
  unsigned char column_end = column_start + 15;
  unsigned char row_start = (boxLocation/8)*16;
  unsigned char row_end = row_start + 15;

  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_start);
  Send_Data(0x00);
  Send_Data(row_end);

  Send_Command(SEND_COLORS);
  for (unsigned short i = 0; i < 256; i++) { // 128*160 = 20,480
    Send_Data(colors[colorIndex][0]); // Red
    Send_Data(colors[colorIndex][1]); // Green
    Send_Data(colors[colorIndex][2]); // Blue
  }

  return;
}

void ST7735_Draw_CustomSize_FilledIn_Box(unsigned char column_start, unsigned char column_end, unsigned char row_start, unsigned char row_end, unsigned char colorIndex) {
  // 0 <= column_start, column_end <= 127
  // 0 <= row_start, row_end <= 159
  // 0 <= redColor, greenColor, blueColor <= 255

  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_start);
  Send_Data(0x00);
  Send_Data(row_end);

  Send_Command(SEND_COLORS);
  char numColumns = column_end - column_start + 1;
  char numRows = row_end - row_start + 1;
  for (short i = 0; i < (numRows*numColumns); i++) { // 128*160 = 20,480
    Send_Data(colors[colorIndex][0]); // Red
    Send_Data(colors[colorIndex][1]); // Green
    Send_Data(colors[colorIndex][2]); // Blue
  }

  return;
}

void ST7735_Draw_Hollow_Box(unsigned char boxLocation, unsigned char colorIndex) {
  // 0 <= column_start, column_end <= 127
  // 0 <= row_start, row_end <= 159
  // 0 <= redColor, greenColor, blueColor <= 255

  unsigned char column_start = (boxLocation%8)*16;
  unsigned char column_end = column_start + 15;
  unsigned char row_start = (boxLocation/8)*16;
  unsigned char row_end = row_start + 15;
  unsigned char numColumns = 16;
  unsigned char numRows = 16;

  // Draw top of box (1 px border)
  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_start);
  Send_Data(0x00);
  Send_Data(row_start);
  Send_Command(SEND_COLORS);
  for (unsigned char i = 0; i < numColumns; i++) {
    Send_Data(colors[colorIndex][0]);
    Send_Data(colors[colorIndex][1]);
    Send_Data(colors[colorIndex][2]);
  }

  // (NEW) Drawing every pixel on the left border, as a box of width 1, and height numRows - 2
  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_start + 1);
  Send_Data(0x00);
  Send_Data(row_end - 1);
  Send_Command(SEND_COLORS);
  for (unsigned char i = 0; i < numRows - 2; i++) {
    Send_Data(colors[colorIndex][0]);
    Send_Data(colors[colorIndex][1]);
    Send_Data(colors[colorIndex][2]);
  }

  // (NEW) Drawing every pixel on the left border, as a box of width 1, and height numRows - 2
  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_start + 1);
  Send_Data(0x00);
  Send_Data(row_end - 1);
  Send_Command(SEND_COLORS);
  for (unsigned char i = 0; i < numRows - 2; i++) {
    Send_Data(colors[colorIndex][0]);
    Send_Data(colors[colorIndex][1]);
    Send_Data(colors[colorIndex][2]);
  }

  // Draw bottom of box (1 px border)
  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_end);
  Send_Data(0x00);
  Send_Data(row_end);
  Send_Command(SEND_COLORS);
  for (unsigned char i = 0; i < numColumns; i++) {
    Send_Data(colors[colorIndex][0]);
    Send_Data(colors[colorIndex][1]);
    Send_Data(colors[colorIndex][2]);
  }
}

void ST7735_Draw_CustomSize_Hollow_Box(unsigned char column_start, unsigned char column_end, unsigned char row_start, unsigned char row_end, unsigned char colorIndex) {
  // 0 <= column_start, column_end <= 127
  // 0 <= row_start, row_end <= 159
  // 0 <= redColor, greenColor, blueColor <= 255

  unsigned char numColumns = column_end - column_start + 1;
  unsigned char numRows = row_end - row_start + 1;

  // Draw top of box (1 px border)
  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_start);
  Send_Data(0x00);
  Send_Data(row_start);
  Send_Command(SEND_COLORS);
  for (unsigned char i = 0; i < numColumns; i++) {
    Send_Data(colors[colorIndex][0]);
    Send_Data(colors[colorIndex][1]);
    Send_Data(colors[colorIndex][2]);
  }

  // (NEW) Drawing every pixel on the left border, as a box of width 1, and height numRows - 2
  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_start + 1);
  Send_Data(0x00);
  Send_Data(row_end - 1);
  Send_Command(SEND_COLORS);
  for (unsigned char i = 0; i < numRows - 2; i++) {
    Send_Data(colors[colorIndex][0]);
    Send_Data(colors[colorIndex][1]);
    Send_Data(colors[colorIndex][2]);
  }

  // (NEW) Drawing every pixel on the left border, as a box of width 1, and height numRows - 2
  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_start + 1);
  Send_Data(0x00);
  Send_Data(row_end - 1);
  Send_Command(SEND_COLORS);
  for (unsigned char i = 0; i < numRows - 2; i++) {
    Send_Data(colors[colorIndex][0]);
    Send_Data(colors[colorIndex][1]);
    Send_Data(colors[colorIndex][2]);
  }

  // Draw bottom of box (1 px border)
  Send_Command(COLUMN_SET);
  Send_Data(0x00);
  Send_Data(column_start);
  Send_Data(0x00);
  Send_Data(column_end);
  Send_Command(ROW_SET);
  Send_Data(0x00);
  Send_Data(row_end);
  Send_Data(0x00);
  Send_Data(row_end);
  Send_Command(SEND_COLORS);
  for (unsigned char i = 0; i < numColumns; i++) {
    Send_Data(colors[colorIndex][0]);
    Send_Data(colors[colorIndex][1]);
    Send_Data(colors[colorIndex][2]);
  }
}

