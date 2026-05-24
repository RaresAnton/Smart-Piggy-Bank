#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <avr/eeprom.h>
#include <avr/pgmspace.h>

#include "adc.h"
#include "usart.h"
#include "timers.h"
#include "test_servos.h"
#include "twi.h"
#include "font.h"

// #define PM_BAUD 57600
#define PM_BAUD 9600

typedef enum {
  STATE_IDLE,
  STATE_INSERT,
  STATE_AUTH,
  STATE_SELECT_AMOUNT,
  STATE_ERROR
} system_state_t;

volatile system_state_t current_state = STATE_IDLE;

uint16_t EEMEM eeprom_coin_counts[3] = {0, 0, 0};

uint16_t coin_counts[3] = {0, 0, 0};
uint32_t total_balance = 0;

void calculate_total_balance() {
    total_balance = (coin_counts[0] * 5) + (coin_counts[1] * 10) + (coin_counts[2] * 50);
}

void load_balance() {
    eeprom_read_block(coin_counts, eeprom_coin_counts, sizeof(coin_counts));

    if (coin_counts[0] == 0xFFFF) {
        coin_counts[0] = 0; 
        coin_counts[1] = 0; 
        coin_counts[2] = 0;
        eeprom_update_block(coin_counts, eeprom_coin_counts, sizeof(coin_counts));
    }
    
    calculate_total_balance();
    printf("Sistem pornit. Sold curent: %lu bani\n", total_balance);
}

// ISR
char received_command[20];
volatile uint8_t command_index = 0;
volatile uint8_t command_ready = 0;
const char secret_password[] = "1234";

ISR(USART_RX_vect) {
    char received = UDR0;

    if (received == '\n' || received == '\r') {
        if (command_index > 0) {
            received_command[command_index] = '\0';
            command_index = 0;
            command_ready = 1;
        }
    } else if (command_index < 19) {
        received_command[command_index++] = received;
    }
}

// OLED functions
#define OLED_ADDR (0x3C << 1)

void oled_send(uint8_t dc, uint8_t data) {
  twi_start();
  twi_write(OLED_ADDR);
  twi_write(dc ? 0x40 : 0x00);
  twi_write(data);
  twi_stop();
}

void oled_init(void) {
    uint8_t init_cmds[] = {
        0xAE, // Display OFF
        0xD5, 0x80, // Set Display Clock Divide Ratio
        0xA8, 0x3F, // Set Multiplex Ratio (64)
        0xD3, 0x00, // Set Display Offset
        0x40,       // Set Display Start Line
        0x8D, 0x14, // Enable Charge Pump
        0xA1,       // Set Segment Re-map
        0xC8,       // Set COM Output Scan Direction
        0xDA, 0x12, // Set COM Pins hardware configuration
        0x81, 0xCF, // Set Contrast Control
        0xD9, 0xF1, // Set Pre-charge Period
        0xDB, 0x40, // Set VCOMH Deselect Level
        0xA4,       // Entire Display ON (Resume)
        0xA6,       // Set Normal Display
        0xAF        // Display ON
    };

    for (uint8_t i = 0; i < sizeof(init_cmds); i++) {
        oled_send(0, init_cmds[i]);
    }
}

void oled_clear(void) {
    for (uint8_t page = 0; page < 8; page++) {
        oled_send(0, 0xB0 + page);
        oled_send(0, 0x00);
        oled_send(0, 0x10);
        
        for (uint8_t col = 0; col < 128; col++) {
            oled_send(1, 0x00);
        }
    }
}

void oled_print_char(char c) {
    if (c < 32 || c > 126) c = ' ';

    uint8_t index = get_font_index(c);

    for (uint8_t i = 0; i < 5; i++) {
        oled_send(1, pgm_read_byte(&font[index][i])); 
    }
    oled_send(1, 0x00);
}

void oled_print_char_wide(char c) {
    if (c < 32 || c > 126) c = ' ';
    uint8_t index = get_font_index(c);

    for (uint8_t i = 0; i < 5; i++) {
        uint8_t col_data = pgm_read_byte(&(font[index][i]));
        oled_send(1, col_data);
        oled_send(1, col_data);
    }
    oled_send(1, 0x00); 
    oled_send(1, 0x00); 
}

void oled_print_string(uint8_t x, uint8_t page, char* str) {
    oled_send(0, 0xB0 + page);
    oled_send(0, 0x00 + (x & 0x0F));
    oled_send(0, 0x10 + ((x >> 4) & 0x0F));
    
    while (*str) {
        oled_print_char_wide(*str++);
    }
}

const uint32_t coin_values[] = {5, 10, 50};
uint8_t sensor_locked[3] = {0, 0, 0};

int all_sensors_free() {
    for (uint8_t i = 0; i < 3; i++) {
        if (sensor_locked[i]) {
            return 0;
        }
    }
    return 1;
}

void add_coin(uint8_t coin_index) {
    if (coin_index > 2) return;
    
    coin_counts[coin_index]++;
    
    eeprom_update_word(&eeprom_coin_counts[coin_index], coin_counts[coin_index]);
    
    calculate_total_balance();
    printf("+%ld.\n", coin_values[coin_index]);
}

void empty_entire_tube(uint8_t coin_val) {
    uint8_t idx = 255;
    uint8_t servo_num = 0;

    if (coin_val == 5) { 
        idx = 0; 
        servo_num = 3;
    } else if (coin_val == 10) { 
        idx = 1; 
        servo_num = 2; 
    } else if (coin_val == 50) { 
        idx = 2; 
        servo_num = 1; 
    }

    if (idx == 255) {
        printf("Eroare: Moneda invalida pentru golire!\n");
        return;
    }

    if (coin_counts[idx] > 0) {
        printf("Se goleste complet tubul de %d bani (%d monede)...\n", coin_val, coin_counts[idx]);

        if (servo_num >= 2) {
            set_servo_angle(servo_num, 180);
        } else {
            set_servo_angle(servo_num, 90);
        }

        _delay_ms(3500); 

        if (servo_num >= 2) {
            set_servo_angle(servo_num, 0);
        } else {
            set_servo_angle(servo_num, 180);
        }

        coin_counts[idx] = 0; 

        eeprom_update_word(&eeprom_coin_counts[idx], 0); 

        calculate_total_balance(); 
        
        printf("Tub golit cu succes! Sold nou ramas: %lu bani\n", total_balance);

        oled_clear();
        char buffer[20];
        sprintf(buffer, "Sold: %lu", total_balance);
        oled_print_string(0, 2, buffer);
        
    } else {
        printf("Tubul de %d bani este deja gol!\n", coin_val);
    }
}

void monitor_sensors() {
  static uint8_t debug_timer = 0;
  static uint16_t stuck_counter[3] = {0, 0, 0};
  debug_timer++;

  for (uint8_t i = 0; i < 3; i++) {

    myAnalogRead(i);
    _delay_ms(2);
    uint16_t val = myAnalogRead(i);

    if (val > 500 && !sensor_locked[i]) {
      sensor_locked[i] = 1;
      stuck_counter[i] = 0;
      current_state = STATE_INSERT;

      add_coin(i);
    } 
    else if (val < 300 && sensor_locked[i]) {
      sensor_locked[i] = 0;
      stuck_counter[i] = 0;
      if (all_sensors_free()) {
        current_state = STATE_IDLE;

        oled_clear();
        char buffer[20];
        sprintf(buffer, "Sold: %lu", total_balance);
        oled_print_string(0, 2, buffer);
      }
    }

    if (sensor_locked[i]) {
        stuck_counter[i]++;

        if (stuck_counter[i] == 60) {
            printf("ATENTIE: Moneda blocata in senzorul de %lu bani!\n", coin_values[i]);

            oled_clear();
            oled_print_string(0, 0, "! Check !");
            oled_print_string(0, 2, "! Phone !");
        }
    }
  }
}

int main()
{
  USART0_init(CALC_USART_UBRR(PM_BAUD));

  UCSR0B |= (1 << RXCIE0);
  USART0_use_stdio();

  twi_init();
  oled_init();

  oled_clear();
  oled_print_string(0, 0, "Vending");
  oled_print_string(0, 2, "Machine");

  _delay_ms(2000);

  adc_init();
  Timer1_init_servo();
  Timer0_init_servo();
  sei();

  servos_init();

  load_balance();
  current_state = STATE_IDLE;

  oled_clear();
  char buffer[20];
  sprintf(buffer, "Sold: %lu", total_balance);
  oled_print_string(0, 2, buffer);

  while(1) {
      switch(current_state) {
        case STATE_IDLE:
          monitor_sensors();

          if (command_ready) {
              command_ready = 0;

              if (strcmp(received_command, "dispense") == 0) {
                  printf("Introduceti parola\n");
                  current_state = STATE_AUTH;
              } else if (strcmp(received_command, "balance") == 0) {
                  printf("Sold curent: %lu\n", total_balance);
              } else {
                  printf("Comanda necunoscuta: %s\n", received_command);
              }
          }
          break;
        case STATE_INSERT:
          monitor_sensors();
          break;
        case STATE_ERROR:
          break;
        case STATE_AUTH:
          if (command_ready) {
              command_ready = 0;
              if (strcmp(received_command, secret_password) == 0) {
                  current_state = STATE_SELECT_AMOUNT;

                  printf("Parola corecta! Introduceti monedele dorite(5, 10 sau 50):\n");
              } else {
                  printf("Parola incorecta! Acces refuzat.\n");

                  current_state = STATE_IDLE;
              }
          }
          break;
        case STATE_SELECT_AMOUNT:
          if (command_ready) {
            command_ready = 0;

            uint32_t requested_coin = atol(received_command); 

          if (requested_coin == 5 || requested_coin == 10 || requested_coin == 50) {
                empty_entire_tube(requested_coin);
                current_state = STATE_IDLE;
            } else {
                printf("Valoare invalida! Introduceti 5, 10 sau 50 pentru a goli tubul.\n");
                current_state = STATE_IDLE;
            }
          }
          break;
      }
      _delay_ms(50);
  }

  return 0;
}