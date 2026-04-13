#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>

#define BOTON_SUBE   PC2
#define BOTON_BAJA   PC3
#define ALARMA       PD7

// Tabla para display ÁNODO COMÚN
// Orden: PD0=a, PD1=b, PD2=c, PD3=d, PD4=e, PD5=f, PD6=g
// PD7 no se usa para display, queda reservado para alarma
const uint8_t numeritos_locos[16] = {
	0x40, // 0  -> 1100 0000 sin usar bit7
	0x79, // 1
	0x24, // 2
	0x30, // 3
	0x19, // 4
	0x12, // 5
	0x02, // 6
	0x78, // 7
	0x00, // 8
	0x10, // 9
	0x08, // A
	0x03, // b
	0x46, // C
	0x21, // d
	0x06, // E
	0x0E  // F
};

void prenderTodoElCirco(void)
{
	// LEDs del contador
	DDRB = 0x3F;                          // PB0-PB5 salida
	DDRC |= (1 << PC0) | (1 << PC1);      // PC0-PC1 salida

	// Botones
	DDRC &= ~((1 << BOTON_SUBE) | (1 << BOTON_BAJA));
	PORTC |= (1 << BOTON_SUBE) | (1 << BOTON_BAJA);  // pull-up interno

	// Display
	DDRD = 0xFF;                          // PORTD salida
	DDRC |= (1 << PC4) | (1 << PC5);      // selección de dígitos

	// Estados iniciales
	PORTB = 0x00;
	PORTC &= ~((1 << PC0) | (1 << PC1));  // LEDs altos apagados
	PORTD &= ~(1 << ALARMA);              // alarma apagada
	PORTD = (PORTD & 0x80) | 0x7F;        // segmentos apagados, conserva D7
	PORTC &= ~((1 << PC4) | (1 << PC5));  // dígitos apagados
}

void activarPoderAnalogico(void)
{
	ADMUX = 0;
	ADMUX |= (1 << REFS0);                 // referencia AVcc
	ADMUX |= (1 << MUX2) | (1 << MUX1);    // ADC6

	ADCSRA = 0;
	ADCSRA |= (1 << ADEN);                 // habilitar ACD
	ADCSRA |= (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); // prescaler 128
}

uint16_t chismeAnalogico(void)
{
	ADCSRA |= (1 << ADSC);                 // iniciar conversión
	while (ADCSRA & (1 << ADSC));          // esperar fin
	return ADC;
}

void prenderLedsComoArbolNavidad(uint8_t numerito)
{
	// Bits 0-5
	PORTB = (PORTB & 0xC0) | (numerito & 0x3F);

	// Bit 6
	if (numerito & (1 << 6))
	PORTC |= (1 << PC0);
	else
	PORTC &= ~(1 << PC0);

	// Bit 7
	if (numerito & (1 << 7))
	PORTC |= (1 << PC1);
	else
	PORTC &= ~(1 << PC1);
}

void apagarElShow(void)
{
	// En tu montaje actual estás activando los dígitos con HIGH
	PORTC &= ~((1 << PC4) | (1 << PC5));
}

void presumirHex(uint8_t valor_hex)
{
	uint8_t chisme_alto = (valor_hex >> 4) & 0x0F;
	uint8_t chisme_bajo = valor_hex & 0x0F;

	// Dígito izquierdo
	apagarElShow();
	PORTD = (PORTD & 0x80) | (numeritos_locos[chisme_alto] & 0x7F);
	PORTC |= (1 << PC4);
	_delay_ms(2);

	// Dígito derecho
	apagarElShow();
	PORTD = (PORTD & 0x80) | (numeritos_locos[chisme_bajo] & 0x7F);
	PORTC |= (1 << PC5);
	_delay_ms(2);
}

int main(void)
{
	uint8_t contador_loco = 0;
	uint8_t viejo_sube = 1;
	uint8_t viejo_baja = 1;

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
		if ((viejo_sube == 1) && (sube == 0))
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
		if ((viejo_baja == 1) && (baja == 0))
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

		viejo_sube = sube;
		viejo_baja = baja;

		// Leer ADC
		dato_del_pot = chismeAnalogico();

		// Pasar de 10 bits (0-1023) a 8 bits (0-255)
		version_hex_pro = dato_del_pot >> 2;

		// Mostrar en hexadecimal
		presumirHex(version_hex_pro);

		// Comparación ADC vs contador
		if (version_hex_pro > contador_loco)
		{
			PORTD |= (1 << ALARMA);    // encender alarma en D7
		}
		else
		{
			PORTD &= ~(1 << ALARMA);   // apagar alarma en D7
		}
	}
}