#include "twi.h"

void twi_init(void) {

	TWCR = 0;

    TWBR = (uint8_t)TWBR_VAL;

    TWSR = 0;
}

void twi_start(void) {    
	TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTA);

	while (!(TWCR & (1 << TWINT)));
}

void twi_write(uint8_t data) {
    TWDR = data;

	TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);

    while (bit_is_clear (TWCR, TWINT))
    ;
}

void twi_read_ack(uint8_t *data) {
    /* Enable I2C communication and clear interrupt flag */
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);

    while (!(TWCR & (1 << TWINT)));
    *data = TWDR;
}

void twi_read_nack(uint8_t *data) {

    TWCR = (1 << TWINT) | (1 << TWEN);
    while (bit_is_clear (TWCR, TWINT));
    *data = TWDR;
}

void twi_stop(void) {
    /* Enable I2C communication and clear interrupt flag */
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
}

void twi_discover(void) {
    /* Search for I2C slaves */
    for (uint8_t i = 0x00; i < 0x7F; i++)  {
        twi_start();

        twi_write((i << 1) | 1);

        if (TWSR == TW_MR_SLA_ACK)
            printf("Device discovered on 0x%x\n", i);
    }
    twi_stop();
}