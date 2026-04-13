#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

// Botones
#define BOTON_SUBE    PC2
#define BOTON_BAJA    PC3

// Tabla para display ÁNODO COMÚN (hexadecimal)
const uint8_t numeritos_locos[16] = {
	0xC0, // 0
	0xF9, // 1
	0xA4, // 2
	0xB0, // 3
	0x99, // 4
	0x92, // 5
	0x82, // 6
	0xF8, // 7
	0x80, // 8
	0x90, // 9
	0x88, // A
	0x83, // b
	0xC6, // C
	0xA1, // d
	0x86, // E
	0x8E  // F
};


// Inicializar pines

void prenderTodoElCirco(void)
{
	// LEDs
	DDRB = 0x3F;
	DDRC |= (1 << PC0) | (1 << PC1);

	// Botones
	DDRC &= ~((1 << BOTON_SUBE) | (1 << BOTON_BAJA));
	PORTC |= (1 << BOTON_SUBE) | (1 << BOTON_BAJA);

	// Display
	DDRD = 0xFF;
	DDRC |= (1 << PC4) | (1 << PC5);

	PORTD = 0xFF;
	PORTC &= ~((1 << PC4) | (1 << PC5));
}


// Inicializar ADC
void activarPoderAnalogico(void)
{
	ADMUX = 0;
	ADMUX |= (1 << REFS0);
	ADMUX |= (1 << MUX2) | (1 << MUX1); // ADC6

	ADCSRA = 0;
	ADCSRA |= (1 << ADEN);
	ADCSRA |= (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
}

// Leer ADC
uint16_t chismeAnalogico(void)
{
	ADCSRA |= (1 << ADSC);
	while (ADCSRA & (1 << ADSC));
	return ADC;
}
 
// Mostrar contador en LEDs
 
void prenderLedsComoArbolNavidad(uint8_t numerito)
{
	PORTB = (PORTB & 0xC0) | (numerito & 0x3F);

	if (numerito & (1 << 6))
	PORTC |= (1 << PC0);
	else
	PORTC &= ~(1 << PC0);

	if (numerito & (1 << 7))
	PORTC |= (1 << PC1);
	else
	PORTC &= ~(1 << PC1);
}

// Apagar displays

void apagarElShow(void)
{
	PORTC &= ~((1 << PC4) | (1 << PC5));
}

 
// Mostrar valor en HEX
 
void presumirHex(uint8_t valor_hex)
{
	uint8_t chisme_alto = (valor_hex >> 4) & 0x0F;
	uint8_t chisme_bajo = valor_hex & 0x0F;

	// Dígito izquierdo
	apagarElShow();
	PORTD = 0xFF;
	PORTD = numeritos_locos[chisme_alto];
	PORTC |= (1 << PC4);
	_delay_ms(2);

	// Dígito derecho
	apagarElShow();
	PORTD = 0xFF;
	PORTD = numeritos_locos[chisme_bajo];
	PORTC |= (1 << PC5);
	_delay_ms(2);
}


// MAIN (el cerebro )
int main(void)
{
	uint8_t contador_loco = 0;
	uint8_t estado_viejo_sube = 1;
	uint8_t estado_viejo_baja = 1;

	uint16_t dato_del_pot = 0;
	uint8_t version_hex_pro = 0;

	prenderTodoElCirco();
	activarPoderAnalogico();
	prenderLedsComoArbolNavidad(contador_loco);

	while (1)
	{
		uint8_t sube = (PINC & (1 << BOTON_SUBE)) ? 1 : 0;
		uint8_t baja = (PINC & (1 << BOTON_BAJA)) ? 1 : 0;

		// SUBIR
		if ((estado_viejo_sube == 1) && (sube == 0))
		{
			_delay_ms(20);
			if (!(PINC & (1 << BOTON_SUBE)))
			{
				contador_loco++;
				prenderLedsComoArbolNavidad(contador_loco);

				while (!(PINC & (1 << BOTON_SUBE)));
				_delay_ms(20);
			}
		}

		// BAJAR
		if ((estado_viejo_baja == 1) && (baja == 0))
		{
			_delay_ms(20);
			if (!(PINC & (1 << BOTON_BAJA)))
			{
				contador_loco--;
				prenderLedsComoArbolNavidad(contador_loco);

				while (!(PINC & (1 << BOTON_BAJA)));
				_delay_ms(20);
			}
		}

		estado_viejo_sube = sube;
		estado_viejo_baja = baja;

		// ADC
		dato_del_pot = chismeAnalogico();
		version_hex_pro = dato_del_pot >> 2;

		// Display
		presumirHex(version_hex_pro);
	}
}