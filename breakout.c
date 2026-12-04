// ***************************** BOUNCE  ************************************
// SECTION A: Complete the following parts:
//
// 1. Kip Stanley
// 2. 04/13/2026
// 3. Lab#9

// Comment all of your code appropriately.
//

// These are all of our needed header files to
// get the compiler to know about the functions we are calling
#include "pico/stdio.h"
#include "pico/stdio/driver.h"
#include "pico/stdlib.h"
#include "pico/bootrom.h"
#include "class/cdc/cdc_device.h"
#include "hardware/gpio.h"
#include "hardware/spi.h"
#include "hardware/pwm.h"
#include "pico/binary_info.h"
#include "Adafruit_ST7735.h"
#include "graphics.h"
#include "bootrom_api.h"
#include "tft_stdout.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/***************** Pre-processor Defines ***********************/

// Defines for our playfield
#define XMAX	240
#define YMAX	320

// Defines for the size of the ball
#define XSIZE	16
#define YSIZE	16

// Whether to have the sound enabled
// 0 = disabled, 1 = enabled
#define SOUND_ENABLED 0

#define PADDLE_Y 300

#define MAX_BLOCK_X 8
#define MAX_BLOCK_Y 4
#define BLOCK_OFFSET 48

/* row/column */
#define KEYPAD_1 ((3<<4)|3)
#define KEYPAD_7 ((1<<4)|3)
#define KEYPAD_A ((3<<4)|0)
#define KEYPAD_C ((1<<4)|0)
#define KEYPAD_D ((0<<4)|0)

// setup structs
struct ball_state {
	int x;
	int y;
	int xadd;
	int yadd;
	short color;
};

struct paddle_state {
	int x;
	int y;
	int xsize;
	int ysize;
	short color;
};

/***************** Function Prototypes *************************/
// Prototypes for function go below this comment

static void init_pwm(void);
static void play_tone(int length);
static void update_lives(void);
static void init_keypad(void);
static int read_keypad(void);
static void init_blocks(void);
static void draw_blocks(void);
static void erase_block(int x, int y);
void update_score(int score);
static void block_collide(struct ball_state *ball);
static int detect_win();

/***************** Global Variables   *************************/

uint32_t slice_number;  /* PWM slice */
int lives = 3;
int sound_enabled = 1;
int score = 0;

int blocks[MAX_BLOCK_X][MAX_BLOCK_Y];


int main(void) {
	restart_level:

	
	
	// Declare your variables here
	

	/*******************************************************/
	/* The following code sets up the stdio redirect */
	/* for the TFT LCD.  There's no need to edit this code */

	// Setup stdio - stdio_init_all() directs to USB CDC
	// stdio_set_driver_enabled() sets up the TFT for stdout
	// No stdin is set up with the TFT
	stdio_set_driver_enabled(&stdio_tft, true);

	// Allow the USB to enumerate
	sleep_ms(1000);

	// TFT Init
	Adafruit_ST7735_gpio_init();		// initialize GPIOs
	Adafruit_ST7735_initBlue();		// init our particular board
	Adafruit_ST7735_setRotation(2);		// set portrait mode
	Adafruit_ST7735_fillScreen(0xFF0F);	// makes the screen yellow?
	graphics_init(240,320);			// init graphics
	graphics_setTextWrap(false);		// disable line wrap
	graphics_setTextColor(0xFFFF);		// white text
	graphics_setTextSize(2);		// twice size on font, leads
						// to 20x20 screen
	Adafruit_ST7735_drawFastHLine(5,5,50,0xffff);

	/** SECTION B ***************************************************/
	/* add code to call init_pwm() */
	init_pwm();
	/** SECTION C *****************************************************/
	/* add code to init the bouncing state				  */
	/*  1. clear the screen to black using				  */
	/*	Adafruit_ST7735_fillScreen()				  */
	/*  2. Initialize the ball structure				  */
	/*	a. init x to the center of the screen (XMAX divided by 2) */
	/*	b. init y to the center of the screen (YMAX divided by 2) */
	/*	c. init xadd and yadd to 1				  */
	/*	d. init the color to white (all 1s)			  */
	/******************************************************************/

	Adafruit_ST7735_fillScreen(0000);

	//declare struct and initialize variables.
	score = 0;
	lives = 3;
	init_keypad();
	init_blocks();
	draw_blocks();
	update_score(score);
	update_lives();

	struct ball_state ball;

	ball.x = XMAX / 2;
	ball.y = YMAX / 2;
	ball.xadd = 1;
	ball.yadd = 1;
	ball.color = 0xF800;

	//declare paddle struct and initialize
	struct paddle_state paddle;

	paddle.x = XMAX / 2;
	paddle.y = PADDLE_Y;
	paddle.xsize = 64;
	paddle.ysize = 10;
	paddle.color = 0xFFFF;

	/** SECTION D ***************************************************/
	/* 1. Create an infinite loop					*/
	/*    Inside this loop do the following things:			*/
	/*    2. Use Adafruit_ST7735_fillRect(x,y,xsize,ysize,color);	*/
	/*	 to draw a rectangle at ball.x, ball.y of XSIZE, YSIZE	*/
	/*	 and ball.color						*/
	/*    3. At the end of the loop put jump_to_MSD();		*/
	/*	 so that *+D will re-enter BOOTSEL mode			*/
	/****************************************************************/
	
	// infinite loop that sets up the display and moves the ball around
	while(1) {
		Adafruit_ST7735_fillRect(ball.x,ball.y,XSIZE,YSIZE,ball.color);

		sleep_ms(16);

		Adafruit_ST7735_fillRect(ball.x,ball.y,XSIZE,YSIZE,0x0000);

		update_lives();
		
		ball.x += ball.xadd;
		
		if (ball.x < 0) {
			play_tone(100);
			ball.x = 0;
			ball.xadd = -ball.xadd;
		}

		if (ball.x > (XMAX - XSIZE)) {
			play_tone(100);
			ball.x = (XMAX - XSIZE);
			ball.xadd = -ball.xadd;
		}

		ball.y += ball.yadd;
		
		if (ball.y < 0) {
			play_tone(100);
			ball.y = 0;
			ball.yadd = -ball.yadd;
		}

		block_collide(&ball);
		
		//game over if lives < 0. Decrement lives if lives > 0
		if (ball.y > (YMAX - YSIZE)) {
			if (lives <= 0) {
				printf("Game Over");
				play_tone(100);
				break;
			}
			else {
				lives -= 1;
				update_lives();
				ball.x = rand() % XMAX;
				ball.y = YMAX / 2;
				ball.yadd = -1;
				play_tone(100);
			}
			
		}
		//collision
		if (ball.y + YSIZE == paddle.y) {
			if (ball.x > paddle.x) {
				if (ball.x < (paddle.x + paddle.xsize)) {
					ball.yadd = -ball.yadd;
					play_tone(100);
				}
			}
		}

		Adafruit_ST7735_fillRect(paddle.x, paddle.y, paddle.xsize, paddle.ysize, 0x0000);

		int keypad_result = read_keypad();
		//functionality based on which key is pressed
		switch (keypad_result) {
			case KEYPAD_1:
				if (paddle.x > 0) {
					paddle.x -= 1;
				}
				break;

			case KEYPAD_A:
				if ((paddle.x + paddle.xsize) < XMAX) {
					paddle.x += 1;
				}
				break;

			case KEYPAD_C:
        		sound_enabled = 0;
        		break;

    		case KEYPAD_7:
        	sound_enabled = 1;
        	break;

    		case KEYPAD_D:
        		printf("Reboot to MSD\n");
        		sleep_ms(2000);
        		reset_usb_boot(0, 0);
        		break;
		}

		Adafruit_ST7735_fillRect(paddle.x, paddle.y, paddle.xsize, paddle.ysize, paddle.color);
		//detect if game won- break out of loop
		if (detect_win() == 1) {
			printf("YOU WIN!\n");
    		printf("SCORE: %03d\n", score);
    		sleep_ms(1000);
    		break;
		}
		
	}
	
	printf("\n");
	printf("PRESS ANY KEY\n");
	printf("TO PLAY AGAIN\n");

	//check for key press to restart game
	int ch;

	do {
		ch = read_keypad();
	} while (ch == -1);

	goto restart_level;

	return 0;

}

/* New functions go below this comment */
void play_tone(int length) {
	if ( sound_enabled) {
		pwm_set_enabled(slice_number,true);
		sleep_ms(length);
		pwm_set_enabled(slice_number,false);
	}
}

/* Speaker using PWM init */
static void init_pwm(void) {
	gpio_set_function(28,GPIO_FUNC_PWM);
	slice_number=pwm_gpio_to_slice_num(28);
	pwm_set_wrap(slice_number,255);
	pwm_set_chan_level(slice_number,PWM_CHAN_A,128);
	pwm_set_chan_level(slice_number,PWM_CHAN_B,128);
	pwm_set_clkdiv_int_frac(slice_number,255,0);
}
//draw life counter to screen
static void update_lives(void) {
	Adafruit_ST7735_fillRect(0,0,120,10,0x0000);
	char string[20];
	sprintf(string, "LIFE: %d", lives);
	graphics_drawText(string, 0, 0);
}
//initialize keypad
static void init_keypad(){
	int i;

	for (i = 13; i < 23; i++){
		gpio_init(i);
		gpio_put(i,0);
		gpio_set_dir(i,GPIO_OUT);
	}
// 2. Initialize the keypad GPIOs (5 through 12, inclusive) by calling
//    gpio_init().  Set the GPIO direction (gpio_set_dir()) to input
//    (GPIO_IN) for _all_ of these keypad GPIOs.
	//loop to initilize gpio 5 to 12
	for (i = 5; i < 13; i++) {
		gpio_init(i);
		gpio_put(i,0);
		gpio_set_dir(i,GPIO_IN);
	}
// 3. If the GPIO number is between 5 and 9, inclusive, the set the output
//    value (gpio_put()) to zero.  Otherwise set the output value to 1.
//    Remember that _ALL_ keypad GPIOs are INPUTS (for now).
	for (i = 5; i < 13; i++) {
		if ((i >= 5) && (i <= 9)) {
			gpio_put(i,0);
		}
		else {
			gpio_put(i,1);
		}
	}

}

static int read_keypad(void){
	int result = -1;

	for (int i = 0; i < 4; i++) {
        	//  Clear bits 9–12 
        	sio_hw->gpio_out &= ~( (1 << 9) | (1 << 10) | (1 << 11) | (1 << 12) );

        //  Clear bits 9–12 in gpio_oe 
        	sio_hw->gpio_oe &= ~( (1 << 9) | (1 << 10) | (1 << 11) | (1 << 12) );

        // Compute which pin to activate: 9,10,11,12
        	int pin = 9 + i;

        //  Enable output for that one pin
        	sio_hw->gpio_oe |= (1 << pin);

        //  Set that pin HIGH
        	sio_hw->gpio_out |= (1 << pin);

			sleep_us(10);

	
			for (int j = 0; j < 4; j++) {
			//compute pin to ativate
    			int column_pin = 5 + j;

    		// Check if the column input bit is set
    			if (sio_hw->gpio_in & (1 << column_pin)) {
        	// Print row and column
				result = ((i<<4)|j);
    		}
		}
	}
	return result;
}

static void init_blocks(void) {
	int i, j;

	for (i = 0; i < MAX_BLOCK_X; i++) {
		for (j = 0; j < MAX_BLOCK_Y; j++) {
			blocks[i][j] = 1;
		}
	}
}

static void draw_blocks(void) {
	int i, j;

	for (i = 0; i < 4; i++) {
		for (j = 0; j < 8; j++) {
			Adafruit_ST7735_fillRect(
				j * 30,
				BLOCK_OFFSET + (i * 16),
				29,
				15,
				0xff << (i / 2)
			);
		}
	}
}

static void erase_block(int x, int y) {
    int block_x = x * 30;
    int block_y = BLOCK_OFFSET + y * 16;

    Adafruit_ST7735_fillRect(
        block_x,
        block_y,
        29,
        15,
        0x0000   // erase (black)
    );
}

void update_score(int score) {
	char string[100];
	sprintf(string, "SCORE: %03d", score);
	Adafruit_ST7735_fillRect(120,0,120,16,0x0000);
	graphics_drawText(string, 120, 0);
}

static void block_collide(struct ball_state *ball) {
	int block_x, block_y, x, y;

	for (y = 0; y < 4; y++) {
		for (x = 0; x < 8; x++) {
			block_x=x*30;
			block_y=BLOCK_OFFSET+y*16;

			if (blocks[x][y]) {
				if ((ball->x >= block_x) &&
					((ball->x + XSIZE) <= block_x + 29) &&
					((ball->y + YSIZE) >= block_y) && 
					(ball->y <= block_y + 15)) {
						score += 10;
						update_score(score);
						blocks[x][y] = 0;
						erase_block(x, y);
						ball->yadd = -ball->yadd;
						play_tone(100);

				}
			}
		}
	}
}

static int detect_win() {
	int blocks_left = 0;
	int x, y;
	for (x = 0; x < MAX_BLOCK_X; x++) {
		for (y = 0; y < MAX_BLOCK_Y; y++) {
			blocks_left += blocks[x][y];
		}
	}

	if (blocks_left == 0) {
		return 1;
	}
	else {
		return 0;
	}
}