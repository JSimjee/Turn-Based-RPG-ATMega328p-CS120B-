#include <avr/io.h>
#include "serialATmega.h"
#include "timerISR.h"
#include "spiAVR.h"
#include "helper.h"
#include "ST7735.h"
#include "SNES_Controller.h"
#include "queue.h"


//TODO: declare the total number of tasks here
#define NUM_TASKS 12 /*number of task here*/

// Task struct for concurrent synchSMs implmentations
typedef struct _task{
	unsigned int state; 		//Task's current state
	unsigned long period; 		//Task period
	unsigned long elapsedTime; 	//Time elapsed since last task tick
	int (*TickFct)(int); 		//Task tick function
} task;


//TODO: Define Periods for each task
// example: const unsined long ABC_PERIOD = 123;
// Input
const unsigned long TASK1_PERIOD = 250; // Read SNES Controller Inputs

// Game Logic
const unsigned long TASK2_PERIOD = 250; // Which Animation To Play?
const unsigned long TASK5_PERIOD = 250; // Damage Logic

// Output
const unsigned long TASK3_PERIOD = 250; // Player IdleGood
const unsigned long TASK6_PERIOD = 250; // Player IdleHurt
const unsigned long TASK9_PERIOD = 250; // Player IdleDead
const unsigned long TASK12_PERIOD = 250; // Enemy IdleGood
const unsigned long TASK15_PERIOD = 250; // Enemy IdleHurt
const unsigned long TASK18_PERIOD = 250; // Enemy IdleDead

const unsigned long TASK21_PERIOD = 250; // Player Attack1
const unsigned long TASK24_PERIOD = 250; // Player Attack2
const unsigned long TASK27_PERIOD = 250; // Enemy1 Attack
// const unsigned long TASK30_PERIOD = 250; // Enemy2 Attack


const unsigned long GCD_PERIOD = 250;

task tasks[NUM_TASKS];

bool playerIdleGood = true;
bool playerIdleHurt = false;
bool playerIdleDead = false;
bool enemyIdleGood  = true;
bool enemyIdleHurt  = false;
bool enemyIdleDead  = false;
bool playAttack1Animation = false;
bool playAttack2Animation = false;
bool playEnemy1Attack = false;


bool playerAttackDone = true;
bool enemyAttackDone  = true;

short playerHealth = 100;
short enemyHealth = 100;
Queue attackQueue;
unsigned char attackQueueArray[1];


// Input States
enum TASK1_STATES {T1_Init, T1_ReadSNESControllerValues} task1state;
int T1_Tick (int state);

// Logic States
enum TASK2_STATE {T2_Init, T2_Start, T2_Idle, T2_PlayerAttack, T2_EnemyAttack, T2_Victory, T2_Defeat} task2state; // What Animation To Play?
int T2_Tick (int state);
enum TASK5_STATE {T5_Init, T5_WhatAttack} task5state; // Damage Handler
int T5_Tick (int state);

// Output States

// Idle Animations
enum TASK3_STATE {T3_Init, T3_PlayAnimation, T3_Wait} task3state;  // Player IdleGood Animation
int T3_Tick (int state);
enum TASK6_STATE {T6_Init, T6_PlayAnimation, T6_Wait} task6state; // Player IdleHurt Animation
int T6_Tick (int state);
enum TASK9_STATE {T9_Init, T9_PlayAnimation, T9_Wait} task9state; // Player Death Animation
int T9_Tick (int state);
enum TASK12_STATE {T12_Init, T12_PlayAnimation, T12_Wait} task12state; // Enemy IdleGood
int T12_Tick (int state);
enum TASK15_STATE {T15_Init, T15_PlayAnimation, T15_Wait} task15state; // Enemy IdleHurt
int T15_Tick (int state);
enum TASK18_STATE {T18_Init, T18_PlayAnimation, T18_Wait} task18state; // Enemy Death Animation
int T18_Tick (int state);

// Attack Animations
enum TASK21_STATE {T21_Init, T21_PlayAnimation, T21_Wait} task21state; // Player Attack1 Animation
int T21_Tick (int state);
enum TASK24_STATE {T24_Init, T24_PlayAnimation, T24_Wait} task24state; // Player Attack2 Animation
int T24_Tick (int state);
enum TASK27_STATE {T27_Init, T27_PlayAnimation, T27_Wait} task27state; // Enemy1 Attack Animation
int T27_Tick (int state);
// enum TASK30_STATE {T30_Init, T30_PlayAnimation, T30_Wait} task30state; // Enemy2 Attack Animation
// int T30_Tick (int state);

void TimerISR() {
    
	for ( unsigned int i = 0; i < NUM_TASKS; i++ ) {                   // Iterate through each task in the task array
		if ( tasks[i].elapsedTime == tasks[i].period ) {           // Check if the task is ready to tick
			tasks[i].state = tasks[i].TickFct(tasks[i].state); // Tick and set the next state for this task
			tasks[i].elapsedTime = 0;                          // Reset the elapsed time for the next tick
		}
		tasks[i].elapsedTime += GCD_PERIOD;                        // Increment the elapsed time by GCD_PERIOD
	}
}

int T1_Tick(int state) {
  switch(state){ // Transitions
    case T1_Init:
      state = T1_ReadSNESControllerValues;
      break;
    case T1_ReadSNESControllerValues:
      state = T1_ReadSNESControllerValues;
      break;
  }
  switch(state){ // Actions
    case T1_Init:
      break;
    case T1_ReadSNESControllerValues:
      readSNESControllerValues();
      break;
  }
  return state;
}

int T2_Tick (int state) {
  static bool k = false;
  k = !k;
  switch(state) {
    case T2_Init:
      state = T2_Start;
      playerIdleGood = false;
      enemyIdleGood = false;
      playerIdleHurt = false;
      playerIdleDead = false;
      enemyIdleHurt = false;
      enemyIdleDead = false;
      playerHealth = 100;
      enemyHealth = 100;
      break;
    case T2_Start:
      if (!SNESControllerValues[SNES_START] && !SNESControllerValues[SNES_SELECT]) {
        state = T2_Idle;
        playerIdleGood = true;
        enemyIdleGood = true;
        ST7735_Clear_Screen(white_ST7735);
        break;
      }
      else {
        state = T2_Start;
        ST7735_Clear_Screen(green_ST7735);
        ST7735_Draw_Hollow_Box(25, black_ST7735);
        ST7735_Draw_Hollow_Box(32, black_ST7735);
        ST7735_Draw_Hollow_Box(34, black_ST7735);
        ST7735_Draw_Hollow_Box(41, black_ST7735);
        ST7735_Draw_Hollow_Box(30, blue_ST7735);
        ST7735_Draw_Hollow_Box(37, blue_ST7735);
        ST7735_Draw_Hollow_Box(39, blue_ST7735);
        ST7735_Draw_Hollow_Box(46, blue_ST7735);
        ST7735_Draw_Hollow_Box(9, white_ST7735);
        ST7735_Draw_Hollow_Box(14, white_ST7735);

        // Indicate to press START and SELECT
        if (k) {
          ST7735_Draw_FilledIn_Box(35, black_ST7735);
          ST7735_Draw_FilledIn_Box(36, black_ST7735);
        }

        break;
      }
    case T2_Idle:
      if (SNESControllerValues[SNES_A] && SNESControllerValues[SNES_X]) { // Neither button pressed
        state = T2_Idle;
        break;
      }
      else { // Some attack button pressed, start some attack
        state = T2_PlayerAttack;
        if (!SNESControllerValues[SNES_A]) { // A button pressed, start Attack 1
          playAttack1Animation = true;          
        }
        else if (!SNESControllerValues[SNES_X]) { // X button pressed, start Attack 2
          playAttack2Animation = true;          
        }
        playerIdleGood = false;
        enemyIdleGood = false;
        playerIdleHurt = false;
        playerIdleDead = false;
        enemyIdleHurt = false;
        enemyIdleDead = false;   
        ST7735_Draw_FilledIn_Box(41, BackgroundColor_ST7735); // Fill in area where idle animation was being played     
        break;
      }
      break;
    case T2_PlayerAttack:
      if (enemyHealth <= 0) {
        state = T2_Victory;
        enemyIdleDead = true;
        playAttack1Animation = false;
        playAttack2Animation = false;
        break;
      }
      else if (!playerAttackDone) {
        state = T2_PlayerAttack;
        break;
      }
      else if (playerAttackDone) {
        state = T2_EnemyAttack;
        enemyAttackDone = false;
        playEnemy1Attack = true;
        playAttack1Animation = false;
        playAttack2Animation = false;
        ST7735_Draw_FilledIn_Box(46, BackgroundColor_ST7735); // Fill in area where idle animation was being played     
        break;
      }
    case T2_EnemyAttack:
      if (playerHealth <= 0) {
        state = T2_Defeat;
        playEnemy1Attack = false;
        playerIdleDead = true;
        break;
      }      
      else if (!enemyAttackDone) {
        state = T2_EnemyAttack;
        break;
      }
      else if (enemyAttackDone && playerHealth > 0 && enemyHealth > 0) {
        state = T2_Idle;
        playEnemy1Attack = false;
        if (playerHealth > 50) {
          playerIdleGood = true;
        }
        else if (playerHealth > 0 && playerHealth <= 50) {
          playerIdleHurt = true;
        }

        if (enemyHealth > 50) {
          enemyIdleGood = true;
        }
        else if (enemyHealth > 0 && enemyHealth <= 50) {
          enemyIdleHurt = true;
        }

        break;
      }
    case T2_Victory:
      if (SNESControllerValues[SNES_L] || SNESControllerValues[SNES_R] || SNESControllerValues[SNES_START] || SNESControllerValues[SNES_SELECT]) { // Press L,R,START,SELECT to restart the game
        state = T2_Victory;
        break; 
      }
      else {
        state = T2_Init;
        break;
      }
    case T2_Defeat:
      if (SNESControllerValues[SNES_L] || SNESControllerValues[SNES_R] || SNESControllerValues[SNES_START] || SNESControllerValues[SNES_SELECT]) { // Press L,R,START,SELECT to restart the game
        state = T2_Defeat;
        break; 
      }
      else {
        state = T2_Init;
        break;
      }
  }
  switch(state) {
    case T2_Init:
      break;
    case T2_Start:
      break;
    case T2_Idle:
      break;
    case T2_PlayerAttack:
      break;
    case T2_EnemyAttack:
      break;
    case T2_Victory:
      break;
    case T2_Defeat:
      break;
  }
  return state;
}
int T5_Tick (int state) { // Damage Calculator Logic
  static unsigned char attackNumber = 0;
  switch(state) { // Transitions
    case T5_Init:
      state = T5_WhatAttack;
      break;
    case T5_WhatAttack:
      state = T5_WhatAttack;
      switch(attackNumber) {
        case 0:
          // No attack has been started, don't apply damage
          break;
        case 1: // Player Attack1
          if (SNESControllerValues[SNES_A] == 0) {
            enemyHealth -= 40;
            break;
          }
          else {
            enemyHealth -= 20;
            break;
          }
        case 2: // Player Attack2
          if (SNESControllerValues[SNES_X] == 0) {
            enemyHealth -= 60;
            break;
          }
          else {
            enemyHealth -= 10;
            break;
          }
        case 3: // Enemy1 Attack
          if (SNESControllerValues[SNES_B] == 0 && SNESControllerValues[SNES_R] == 0) {
            playerHealth -= 10;
            break;
          }
          else {
            playerHealth -= 40;
            break;
          }
        default:
          break;
      }
      break;
  }
  switch(state) { // Actions
    case T5_Init:
      break;
    case T5_WhatAttack:
      attackNumber = attackQueue.top(&attackQueue);
      attackQueue.pop(&attackQueue);
  }
  return state;
}

// THESE TASKS ONLY OUTPUT THE ANIMATION SPRITES, THEY DO NOT CONTROL WHETHER PLAYERIDLEGOOD OR OTHER BOOLEANS ARE TRUE OR NOT DO NOT TRY AND CONTROL THEM FROM HERE THAT IS NOT THEIR JOB DO YOU HEAR ME?!?!?!?!?!??!?!?!?!?!??!?!??!?!?!???!?!???!?!??!>?!?
int T3_Tick(int state) { // Task 3,6,9,12,15,18 are for displaying idle animations
  // Task 3 is for Player IdleGood
  static unsigned char i = 0; // This is for incrementing through animations
  i = (i+1)%2; // 2 is the number of our playerIdleGood animation states, so we will increment through all of those states using this variable 'i'
  switch(state){ // Transitions
    case T3_Init:
      state = T3_PlayAnimation;
      break;
    case T3_PlayAnimation:
      if (playerIdleGood) {
        state = T3_PlayAnimation;
        break;
      }
      else if (!playerIdleGood) {
        state = T3_Wait;
        break;
      }
    case T3_Wait:
      if (!playerIdleGood) {
        state = T3_Wait;
        break;
      }
      else if (playerIdleGood) {
        state = T3_PlayAnimation;
        break;
      }
  }
  switch(state){ // Actions
    case T3_Init:
      break;
    case T3_PlayAnimation:
      ST7735_Output_Sprite(playerIdleGoodStates[i][0], playerIdleGoodStates[i][1]);
      break;
    case T3_Wait:
      break;
  }
  return state;
}
int T6_Tick(int state) { // Task 3,6,9,12,15,18 are for displaying idle animations
  // Task 6 is for Player IdleHurt
  static unsigned char i = 0; // This is for incrementing through animations
  i = (i+1)%5; // 5 is the number of our playerIdleHurt animation states, so we will increment through all of those states using this variable 'i'
  switch(state){ // Transitions
    case T6_Init:
      state = T6_PlayAnimation;
      break;
    case T6_PlayAnimation:
      if (playerIdleHurt) {
        state = T6_PlayAnimation;
        break;
      }
      else if (!playerIdleHurt) {
        state = T6_Wait;
        break;
      }
    case T6_Wait:
      if (!playerIdleHurt) {
        state = T6_Wait;
        break;
      }
      else if (playerIdleHurt) {
        state = T6_PlayAnimation;
        break;
      }
  }
  switch(state){ // Actions
    case T6_Init:
      break;
    case T6_PlayAnimation:
      ST7735_Output_Sprite(playerIdleHurtStates[i][0], playerIdleHurtStates[i][1]);
      break;
    case T6_Wait:
      break;
  }
  return state;
}
int T9_Tick(int state) { // Task 3,6,9,12,15,18 are for displaying idle animations
  // Task 9 is for Player IdleDead
  // There are no separate playerIdleDead animations, just some screen flashing, so we won't iterate through any animation states

  // static unsigned char i = 0; // This is for incrementing through animations
  // i = (i+1)%2; // 2 is the number of our playerIdleGood animation states, so we will increment through all of those states using this variable 'i'
  static bool k = 0;
  k = !k;
  switch(state){ // Transitions
    case T9_Init:
      state = T9_Wait;
      break;
    case T9_Wait:
      if (!playerIdleDead) {
        state = T9_Wait;
        break;
      }
      else if (playerIdleDead) {
        state = T9_PlayAnimation;
        break;
      }
    case T9_PlayAnimation:
      if (playerIdleDead) {
        state = T9_PlayAnimation;
        break;
      }
      else if (!playerIdleDead) {
        state = T9_Wait;
        break;
      }
  }
  switch(state){ // Actions
    case T9_Init:
      break;
    case T9_Wait:
      break;
    case T9_PlayAnimation:
      if (k) {
        for (unsigned char j = 0; j < 80; j+=2) {
          ST7735_Draw_FilledIn_Box(j, red_ST7735);
        }
        for (unsigned char j = 1; j < 80; j+=2) {
          ST7735_Draw_FilledIn_Box(j, black_ST7735);
        }
      }
      else if (!k) {
        for (unsigned char j = 1; j < 80; j+=2) {
          ST7735_Draw_FilledIn_Box(j, red_ST7735);
        }
        for (unsigned char j = 0; j < 80; j+=2) {
          ST7735_Draw_FilledIn_Box(j, black_ST7735);
        }
      }
      break;
  }
  return state;
}
int T12_Tick(int state) { // Task 3,6,9,12,15,18 are for displaying idle animations
  // Task 12 is for Enemy IdleGood
  static unsigned char i = 0; // This is for incrementing through animations
  i = (i+1)%5; // 5 is the number of our enemyIdleGood animation states, so we will increment through all of those states using this variable 'i'
  switch(state){ // Transitions
    case T12_Init:
      state = T12_PlayAnimation;
      break;
    case T12_PlayAnimation:
      if (enemyIdleGood) {
        state = T12_PlayAnimation;
        break;
      }
      else if (!enemyIdleGood) {
        state = T12_Wait;
        break;
      }
    case T12_Wait:
      if (!enemyIdleGood) {
        state = T12_Wait;
        break;
      }
      else if (enemyIdleGood) {
        state = T12_PlayAnimation;
        break;
      }
  }
  switch(state){ // Actions
    case T12_Init:
      break;
    case T12_PlayAnimation:
      ST7735_Output_Sprite(enemy1IdleGoodStates[i][0], enemy1IdleGoodStates[i][1]);
      break;
    case T12_Wait:
      break;
  }
  return state;
}
int T15_Tick(int state) { // Task 3,6,9,12,15,18 are for displaying idle animations
  // Task 15 is for Enemy IdleHurt
  static unsigned char i = 0; // This is for incrementing through animations
  i = (i+1)%2; // 2 is the number of our enemyIdleHurt animation states, so we will increment through all of those states using this variable 'i'
  switch(state){ // Transitions
    case T15_Init:
      state = T15_PlayAnimation;
      break;
    case T15_PlayAnimation:
      if (enemyIdleHurt) {
        state = T15_PlayAnimation;
        break;
      }
      else if (!enemyIdleHurt) {
        state = T15_Wait;
        break;
      }
    case T15_Wait:
      if (!enemyIdleHurt) {
        state = T15_Wait;
        break;
      }
      else if (enemyIdleHurt) {
        state = T15_PlayAnimation;
        break;
      }
  }
  switch(state){ // Actions
    case T15_Init:
      break;
    case T15_PlayAnimation:
      ST7735_Output_Sprite(enemy1IdleHurtStates[i][0], enemy1IdleHurtStates[i][1]);
      break;
    case T15_Wait:
      break;
  }
  return state;
}
int T18_Tick(int state) { // Task 3,6,9,12,15,18 are for displaying idle animations
  // Task 18 is for Enemy IdleDead
  // There are no separate enemyIdleDead animations, just some screen flashing, so we won't iterate through any animation states
  // static unsigned char i = 0; // This is for incrementing through animations
  // i = (i+1)%2; // 2 is the number of our playerIdleGood animation states, so we will increment through all of those states using this variable 'i'
  static bool k;
  k = !k;
  switch(state){ // Transitions
    case T18_Init:
      state = T18_Wait;
      break;
    case T18_Wait:
      if (!enemyIdleDead) {
        state = T18_Wait;
        break;
      }
      else if (enemyIdleDead) {
        state = T18_PlayAnimation;
        break;
      }
    case T18_PlayAnimation:
      if (enemyIdleDead) {
        state = T18_PlayAnimation;
        break;
      }
      else if (!enemyIdleDead) {
        state = T18_Wait;
        break;
      }
  }
  switch(state){ // Actions
    case T18_Init:
      break;
    case T18_Wait:
      break;
    case T18_PlayAnimation:
      if (k) {
        for (unsigned char j = 0; j < 80; j+=2) {
          ST7735_Draw_FilledIn_Box(j, white_ST7735);
        }
        for (unsigned char j = 1; j < 80; j+=2) {
          ST7735_Draw_FilledIn_Box(j, yellow_ST7735);
        }
      }
      else if (!k) {
        for (unsigned char j = 1; j < 80; j+=2) {
          ST7735_Draw_FilledIn_Box(j, white_ST7735);
        }
        for (unsigned char j = 0; j < 80; j+=2) {
          ST7735_Draw_FilledIn_Box(j, yellow_ST7735);
        }
      }      
      break;
  }
  return state;
}

int T21_Tick(int state) { // Tasks 21,24,27,30 are for displaying attack animations (30 is unused)
  // Task 21 is for Player Attack1
  static unsigned char i = 0; // This is for incrementing through animations
  switch(state){ // Transitions
    case T21_Init:
      state = T21_Wait;
      break;
    case T21_Wait:
      if (!playAttack1Animation) {
        state = T21_Wait;
        break;
      }
      else if (playAttack1Animation) {
        state = T21_PlayAnimation;
        playerAttackDone = false;
        break;
      }
    case T21_PlayAnimation:
      i++;
      if (i < 15) {
        state = T21_PlayAnimation;
        break;
      }
      else if (i >= 15) {
        state = T21_Wait;
        i = 0;
        playerAttackDone = true;
        break;
      }
  }
  switch(state){ // Actions
    case T21_Init:
      break;
    case T21_Wait:
      break;
    case T21_PlayAnimation:
      ST7735_Output_Sprite(playerAttack1States[i][0], playerAttack1States[i][1]);  
      if (i == 0) {
        ST7735_Draw_FilledIn_Box(playerAttack1States[13][1], BackgroundColor_ST7735);
      }
      else {
        ST7735_Draw_FilledIn_Box(playerAttack1States[i-1][1], BackgroundColor_ST7735);
      }
      if (i == 5) {
        attackQueue.push(&attackQueue, 1); // 1 signifies it's playerAttack1
      }
      break;
  }
  return state;
}
int T24_Tick(int state) { // Tasks 21,24,27,30 are for displaying attack animations (30 is unused)
  // Task 24 is for Player Attack2
  static unsigned char i = 0; // This is for incrementing through animations
  switch(state){ // Transitions
    case T24_Init:
      state = T24_Wait;
      break;
    case T24_Wait:
      if (!playAttack2Animation) {
        state = T24_Wait;
        break;
      }
      else if (playAttack2Animation) {
        state = T24_PlayAnimation;
        playerAttackDone = false;
        break;
      }
    case T24_PlayAnimation:
    i++;
      if (i < 19) {
        state = T24_PlayAnimation;
        break;
      }
      else if (i >= 19) {
        state = T24_Wait;
        i = 0;
        playerAttackDone = true;
        break;
      }
  }
  switch(state){ // Actions
    case T24_Init:
      break;
    case T24_Wait:
      break;
    case T24_PlayAnimation:
      ST7735_Output_Sprite(playerAttack2States[i][0], playerAttack2States[i][1]);  
      if (i == 0) {
        ST7735_Draw_FilledIn_Box(playerAttack2States[17][1], BackgroundColor_ST7735);
      }
      else if (i > 8) {
        ST7735_Draw_FilledIn_Box(playerAttack2States[i-1][1], BackgroundColor_ST7735);
      }
      if (i == 13) {
        attackQueue.push(&attackQueue, 2); // 2 signifies it's playerAttack2
      }
      break;
  }
  return state;
}
int T27_Tick(int state) { // Tasks 21,24,27,30 are for displaying attack animations (30 is unused)
  // Task 27 is for Enemy1 Attack
  static unsigned char i = 0; // This is for incrementing through animations
  switch(state){ // Transitions
    case T27_Init:
      state = T27_Wait;
      break;
    case T27_Wait:
      if (!playEnemy1Attack) {
        state = T27_Wait;
        break;
      }
      else if (playEnemy1Attack) {
        state = T27_PlayAnimation;
        enemyAttackDone = false;
        break;
      }
    case T27_PlayAnimation:
      i++;
      if (i < 14) {
        state = T27_PlayAnimation;
        break;
      }
      else if (i >= 14) {
        state = T27_Wait;
        i = 0;
        enemyAttackDone = true;
        break;
      }
  }
  switch(state){ // Actions
    case T27_Init:
      break;
    case T27_Wait:
      break;
    case T27_PlayAnimation:
      ST7735_Output_Sprite(enemy1AttackStates[i][0], enemy1AttackStates[i][1]); 
      if (i == 0) {
        ST7735_Draw_FilledIn_Box(enemy1AttackStates[12][1], BackgroundColor_ST7735);
      }
      else {
        ST7735_Draw_FilledIn_Box(enemy1AttackStates[i-1][1], BackgroundColor_ST7735);
      }
      if (i == 8) {
        attackQueue.push(&attackQueue, 3); // 3 signifies it's an enemy1 attack
      }
      break;
  }
  return state;
}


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

  // serial_init(9600);

  SPI_INIT();
  ST7735_Init(1);
  PORTD &= 0b01111111;
  // We can always have the ST7735 SS at 0, since we will never write to any other SPI device, hence we can always set the ST7735 to be able to be written to

  Queue_init(&attackQueue, attackQueueArray, 1);

  ST7735_Clear_Screen(black_ST7735);

  // column range is 0-127 (0x00 to 0x7F)
  // row range is 0-159    (0x00 to 0x9F)
  
  ST7735_Clear_Screen(white_ST7735);
  


  //TODO: Initialize tasks here
  // Example given below
  unsigned char i = 0;
  tasks[i].period = TASK1_PERIOD;
  tasks[i].state = T1_Init;
  tasks[i].elapsedTime = TASK1_PERIOD;
  tasks[i].TickFct = &T1_Tick;
  i++;
  tasks[i].period = TASK2_PERIOD;
  tasks[i].state = T2_Init;
  tasks[i].elapsedTime = TASK2_PERIOD;
  tasks[i].TickFct = &T2_Tick;
  i++;
  tasks[i].period = TASK3_PERIOD;
  tasks[i].state = T3_Init;
  tasks[i].elapsedTime = TASK3_PERIOD;
  tasks[i].TickFct = &T3_Tick;
  i++;
  tasks[i].period = TASK5_PERIOD;
  tasks[i].state = T5_Init;
  tasks[i].elapsedTime = TASK5_PERIOD;
  tasks[i].TickFct = &T5_Tick;
  i++;
  tasks[i].period = TASK6_PERIOD;
  tasks[i].state = T6_Init;
  tasks[i].elapsedTime = TASK6_PERIOD;
  tasks[i].TickFct = &T6_Tick;
  i++;
  tasks[i].period = TASK9_PERIOD;
  tasks[i].state = T9_Init;
  tasks[i].elapsedTime = TASK9_PERIOD;
  tasks[i].TickFct = &T9_Tick;
  i++;
  tasks[i].period = TASK12_PERIOD;
  tasks[i].state = T12_Init;
  tasks[i].elapsedTime = TASK12_PERIOD;
  tasks[i].TickFct = &T12_Tick;
  i++;
  tasks[i].period = TASK15_PERIOD;
  tasks[i].state = T15_Init;
  tasks[i].elapsedTime = TASK15_PERIOD;
  tasks[i].TickFct = &T15_Tick;
  i++;
  tasks[i].period = TASK18_PERIOD;
  tasks[i].state = T18_Init;
  tasks[i].elapsedTime = TASK18_PERIOD;
  tasks[i].TickFct = &T18_Tick;
  i++;
  tasks[i].period = TASK21_PERIOD;
  tasks[i].state = T21_Init;
  tasks[i].elapsedTime = TASK21_PERIOD;
  tasks[i].TickFct = &T21_Tick;
  i++;
  tasks[i].period = TASK24_PERIOD;
  tasks[i].state = T24_Init;
  tasks[i].elapsedTime = TASK24_PERIOD;
  tasks[i].TickFct = &T24_Tick;
  i++;
  tasks[i].period = TASK27_PERIOD;
  tasks[i].state = T27_Init;
  tasks[i].elapsedTime = TASK27_PERIOD;
  tasks[i].TickFct = &T27_Tick;

  TimerSet(GCD_PERIOD);
  TimerOn();



  while (1) {}

  return 0;
}