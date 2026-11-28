#include <MKL25Z4.H>
#include <stdint.h>
#include <math.h> // For pow function
#include <stdlib.h>
#include "i2c.h"
#include "mma8451.h"
#include "delay.h"
#include <stdio.h>
#include <MKL25Z4.H>

#define RS 0x1000  /* PTA12 mask */
#define RW 0x10    /* PTA4 mask */
#define EN 0x20    /* PTA5 mask */
#define buzzer_pin 0x01
#define rgb_r 0x02
#define rgb_g 0x04
#define DISPLAY_BUFFER_SIZE 100
#define ROLL_BUFFER_SIZE 100
#define PITCH_BUFFER_SIZE 100


volatile uint8_t poller = 0;
void LCD_command(unsigned char command);
void LCD_data(unsigned char data);
void LCD_init(void);
void clear_lcd(void);
void print_fnc(const char *data);
void buzzer_init(void);
void init_rgb(void);
void PORTA_IRQHandler(void);

void PORTA_IRQHandler(void) {
		PORTA->ISFR = (1 << 2); 
		poller ^= 1; 
	
	 }

void init_rgb(void){
		SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK;   // Enable clock to Port C

    PORTC->PCR[1] = PORT_PCR_MUX(1);     // Configure PTC1 as GPIO
    PORTC->PCR[2] = PORT_PCR_MUX(1);     // Configure PTC2 as GPIO

    PTC->PDDR |= (rgb_g | rgb_r);  // Set PTC1 and PTC2 as outputs

    PTC->PSOR = (rgb_g | rgb_r);   // Initialize PTC1 and PTC2 to LOW
}
	

void buzzer_init(void){
	SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK;
	PORTC->PCR[0] = PORT_PCR_MUX(1);    // Configure PTC0 as GPIO
  PTC->PDDR |= buzzer_pin;        // Set PTC0 as output
  PTC->PCOR = buzzer_pin;         // Initialize PTC0 to LOW
}

void sound(void) {
		int i;
    for (i = 0; i < 2; i++) {  // Toggle buzzer ON and OFF twice
        PTC->PCOR = buzzer_pin;   // Turn buzzer ON (active LOW)
        Delay(500000);            // Delay for 0.5 seconds
        PTC->PSOR = buzzer_pin;   // Turn buzzer OFF
        Delay(500000);
    }
}

	

void LCD_command(unsigned char command) {
    PTA->PCOR = RS | RW;    // RS = 0, RW = 0
    PTD->PDOR = command;    // Load command
    PTA->PSOR = EN;         // Pulse EN
    Delay(500);
    PTA->PCOR = EN;
    Delay(500);
}

void LCD_data(unsigned char data) {
    PTA->PSOR = RS;         // RS = 1
    PTA->PCOR = RW;         // RW = 0
    PTD->PDOR = data;       // Load data
    PTA->PSOR = EN;         // Pulse EN
    Delay(500);
    PTA->PCOR = EN;
    Delay(500);
}

void print_fnc(const char *data) {
    while (*data) {
        LCD_data(*data++);
    }
}


void clear_lcd(void) {
    LCD_command(0x01);  // Clear display command
    Delay(500);
}

void LCD_init(void) {
    SIM->SCGC5 |= 0x1000;  /* Enable clock to Port D */
    PORTD->PCR[0] = 0x100; /* Configure PTD0 as GPIO */
    PORTD->PCR[1] = 0x100; /* Configure PTD1 as GPIO */
    PORTD->PCR[2] = 0x100; /* Configure PTD2 as GPIO */
    PORTD->PCR[3] = 0x100; /* Configure PTD3 as GPIO */
    PORTD->PCR[4] = 0x100; /* Configure PTD4 as GPIO */
    PORTD->PCR[5] = 0x100; /* Configure PTD5 as GPIO */
    PORTD->PCR[6] = 0x100; /* Configure PTD6 as GPIO */
    PORTD->PCR[7] = 0x100; /* Configure PTD7 as GPIO */
    PTD->PDDR = 0xFF;      /* Configure PTD7-0 as output */

    SIM->SCGC5 |= 0x0200;  /* Enable clock to Port A */
    PORTA->PCR[12] = 0x100; /* Configure PTA12 as GPIO (RS) */
    PORTA->PCR[4] = 0x100;  /* Configure PTA4 as GPIO (RW) */
    PORTA->PCR[5] = 0x100;  /* Configure PTA5 as GPIO (EN) */
    PTA->PDDR |= 0x1030;    /* Configure PTA12, PTA4, PTA5 as output */

    LCD_command(0x38);  /* Function set: 8-bit, 2-line, 5x7 dots */
    LCD_command(0x0F);  /* Display ON, cursor ON, blinking ON */
    clear_lcd();
}

int main(void) {
    char buffer[50]; // Buffer to store pitch angle
			__disable_irq(); 
	
			SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK; //clock for port D//
			
			PORTC->PCR[9] = 0x0300; /* Set PTC9 to ALT3 (TPM0_CH5) */
			SIM->SCGC6 |= 0x01000000; /* enable clock to TPM0 */
			SIM->SOPT2 |= 0x01000000; /* use MCGFLLCLK as timer counter clock */
			TPM0->SC = 0; /* disable timer */
			TPM0->CONTROLS[5].CnSC = 0x20 | 0x08; 
			TPM0->MOD = 26480; /* 50Hz frequency */
			
			SIM->SCGC5 |= SIM_SCGC5_PORTA_MASK;
			// Enable clock for PORTA
			SIM->SCGC5 |= SIM_SCGC5_PORTA_MASK;

			// Configure PTA1 as GPIO
			PORTA->PCR[2] &= ~PORT_PCR_MUX_MASK;   // Clear MUX bits
			PORTA->PCR[2] |= PORT_PCR_MUX(1);      // Set MUX to 1 (GPIO)
			// Set PTA1 as input
			PTA->PDDR &= ~(1 << 1);

			PORTA->PCR[1] &= ~0xF0000; /* clear interrupt selection */
			PORTA->PCR[1] |= 0xA0000; /* enable falling edge interrupt */
			
			TPM0->SC = 0x0C; /* prescaler = 16 */
			
				PORTA -> PCR[2] |= PORT_PCR_MUX(1);
				PORTA -> PCR[2] |= PORT_PCR_PE_MASK;
				PORTA -> PCR[2] |= PORT_PCR_IRQC(10);
				NVIC_ClearPendingIRQ(PORTA_IRQn);
				NVIC_EnableIRQ(PORTA_IRQn);
				__enable_irq();

    i2c_init();    // Initialize I2C
    LCD_init();    // Initialize LCD
    init_mma();    // Initialize MMA8451 sensor
		init_rgb();
		buzzer_init();
		TPM0->CONTROLS[5].CnV = 660; 
	
    while (1) {
				
        read_full_xyz();            // Read accelerometer data
        convert_xyz_to_roll_pitch(); // Calculate roll, pitch, and yaw angles
        clear_lcd();
				TPM0->CONTROLS[5].CnV = 660;


        if (pitch <= 50) {  // Proper braces for the outer 'if'
            if (roll < 45) {  // Inner 'if
                sprintf(buffer, "      PITCH:%d ", pitch);
                print_fnc(buffer);
                LCD_command(0x80 | 0x40);
                sprintf(buffer, "ROLL:%d", roll);
                print_fnc(buffer);
								PTC->PCOR=rgb_g;
								PTC->PSOR=rgb_r;
								PTC->PCOR=buzzer_pin;
								if (poller==1){
									TPM0->CONTROLS[5].CnV = 2000; // 90
									poller = 0;
									}
								
            } 
            else if (roll >= 45 && roll < 70) {  // Inner 'else if'
                print_fnc("      TURBULANCE");
                LCD_command(0x80 | 0x40);
                print_fnc("seat belts on!");
							  PTC->PCOR=rgb_r;
								PTC->PSOR=rgb_g;
								sound();
								if (poller==1){
									TPM0->CONTROLS[5].CnV = 2000; // 90
									poller = 0;
									}
						}
							
            else {  // Inner 'else'
                print_fnc("      LOCKED");
								sound();
								TPM0->CONTROLS[5].CnV = 6000;
            }
        } 
        else {  // Outer 'else'
            print_fnc("      WARNING STALL");
            LCD_command(0x80 | 0x40);
            print_fnc("NOSE DOWN");
						PTC->PCOR=rgb_r;
						PTC->PSOR=rgb_g;
						sound();
						if (poller==1){
							TPM0->CONTROLS[5].CnV = 2000; // 90
							poller = 0;
						}
									
        }
				
        Delay(2000000); // Delay for 2 seconds
    }

    return 0;
}

