/*
- File   : mega-uart-driver.cpp
- Author : Erfan Ganji
- Version: V0.1.0

- Support:
		E-Mail : Erfan.Ganji400@gmail.com

		Github : https://github.com/ErfanGanji87
_______________________________________________________

Description: Avr Uart Driver
_______________________________________________________

*/


#include "mega_uart_driver.hpp"

/* Driver handle for each available UART port */
static MEGA_UART_HandleType UART_Handle[MEGA_UART_AVAILABLE_PORTS];

MEGA_StatusType MEGA_UART_Init(const MEGA_UART_ConfigType *Config)
{
	/* Check for null configuration pointer */
	if (Config == NULL)
	{
		return MEGA_ERROR;
	}
	
	/* Validate selected UART port */
	if (Config->Port >= MEGA_UART_AVAILABLE_PORTS)
	{
		return MEGA_ERROR;
	}

	/* Get register mapping for selected UART */
	const MEGA_UART_RegType *Regs = &UART_REGS[Config->Port];

	uint16_t ubrr;

	/* Disable TX interrupt during configuration */
	*(Regs->ucsrb) &= ~(1 << UDRIE);

	/* ---------- Baudrate configuration ---------- */

	/* Double speed mode (U2X) */
	if (Config->DoubleSpeed)
	{
		*(Regs->ucsra) |= (1 << U2X);
		ubrr = (F_CPU / (8UL * Config->BaudRate))-1;
	}
	else
	{
		*(Regs->ucsra) &= ~(1 << U2X);
		ubrr = (F_CPU / (16UL * Config->BaudRate))-1;
	}

	/* Write baud rate to hardware registers */
	*(Regs->ubrrh) = ubrr >> 8;
	*(Regs->ubrrl) = ubrr;

	/* ---------- Frame format configuration ---------- */

	uint8_t ucsrc = 0;

	/* Select synchronous mode if requested */
	if (Config->Mode == MEGA_UART_MODE_SYNC)
	{
		ucsrc |= (1<<UMSEL);
	}
	
	/* Select Falling or Rising */
	if(Config->ClockPolarity == MEGA_UART_CLOCK_FALLING)
	{
		ucsrc |= (1<<UCPOL);
	}
	else
	{
		ucsrc &= ~(1<<UCPOL);
	}

	/* Configure parity mode */
	switch(Config->Parity)
	{
		case MEGA_UART_PARITY_NONE: break;
		case MEGA_UART_PARITY_EVEN: ucsrc |= (1 << UPM1); break;
		case MEGA_UART_PARITY_ODD : ucsrc |= (1 << UPM1)|(1 << UPM0); break;
	}

	/* Configure number of stop bits */
	if (Config->StopBits == MEGA_UART_STOP_2)
	{
		ucsrc |= (1<<USBS);
	}

	/* Configure data frame size */
	switch(Config->DataBits)
	{
		case MEGA_UART_DATA_5: break;
		case MEGA_UART_DATA_6: ucsrc |= (1 << UCSZ0); break;
		case MEGA_UART_DATA_7: ucsrc |= (1 << UCSZ1); break;
		case MEGA_UART_DATA_8: ucsrc |= (1 << UCSZ1)|(1 << UCSZ0); break;
		default: return MEGA_ERROR;
	}

	/* Some old AVRs require URSEL bit to access UCSRC */
	#if defined(URSEL)
	*(Regs->ucsrc) = (1<<URSEL) | ucsrc;
	#else
	*(Regs->ucsrc) = ucsrc;
	#endif

	/* Ensure UCSZ2 is cleared (for <=8 bit data frames) */
	*(Regs->ucsrb) &= ~(1 << UCSZ2);

	/* ---------- Enable/Disable RX/TX ---------- */

	/* Clear enable bits before applying new configuration */
	*(Regs->ucsrb) &= ~((1 << RXEN)|(1 << TXEN)|(1 << RXCIE)|(1 << TXCIE));

	/* Enable receiver */
	if (Config->RxEnable)
	{
		*(Regs->ucsrb) |= (1 << RXEN);
	}

	/* Enable transmitter */
	if (Config->TxEnable)
	{
		*(Regs->ucsrb) |= (1 << TXEN);
	}

	/* Enable RX interrupt */
	if (Config->RxInterrupt)
	{
		*(Regs->ucsrb) |= (1<<RXCIE);
	}
	
	/* Enable TX interrupt */
	if(Config->TxInterrupt)
	{
		*(Regs->ucsrb) |= (1<<UDRIE);
	}


	/* Reset driver buffers and indices */

	UART_Handle[Config->Port].rxHead = 0;
	UART_Handle[Config->Port].rxTail = 0;
	UART_Handle[Config->Port].txLength = 0;
	UART_Handle[Config->Port].txIndex = 0;

	return MEGA_OK;
}


MEGA_StatusType MEGA_UART_Transmit(MEGA_UART_Port Port, const char *Data)
{
	/* Validate parameters */
	if (Port >= MEGA_UART_AVAILABLE_PORTS || Data == NULL)
	{
		return MEGA_ERROR;
	}

	const MEGA_UART_RegType *Regs = &UART_REGS[Port];

	/* Send characters one by one (blocking mode) */
	while(*Data)
	{
		/* Wait until transmit buffer is empty */
		while((*(Regs->ucsra) & (1 << UDRE)) == 0);

		/* Write byte to data register */
		*(Regs->udr) = *Data++;
	}

	return MEGA_OK;
}


MEGA_StatusType MEGA_UART_Receive(MEGA_UART_Port Port, uint8_t *DataOut)
{
	/* Validate parameters */
	if (Port >= MEGA_UART_AVAILABLE_PORTS || DataOut==NULL)
	{
		return MEGA_ERROR;
	}

	const MEGA_UART_RegType *Regs = &UART_REGS[Port];

	/* Wait until a byte is received */
	while((*(Regs->ucsra) & (1<<RXC)) == 0);

	/* Read received byte */
	*DataOut = *(Regs->udr);

	return MEGA_OK;
}


MEGA_StatusType MEGA_UART_Transmit_IT(MEGA_UART_Port Port, const char *Data, uint16_t Length)
{
	/* Validate parameters */
	if (Port >= MEGA_UART_AVAILABLE_PORTS || Data == NULL || Length == 0)
	{
		return MEGA_ERROR;
	}

	const MEGA_UART_RegType *Regs = &UART_REGS[Port];
	MEGA_UART_HandleType *Handle = &UART_Handle[Port];

	/* Check if a transmission is already in progress */
	if (Handle->txLength != 0)
	{
		return MEGA_BUSY;
	}
	
	/* Prevent race condition with interrupt */
	*(Regs->ucsrb) &= ~(1 << UDRIE);

	/* Store transmit buffer information */
	Handle->txBuffer = (const uint8_t*)Data;
	Handle->txLength = Length;
	Handle->txIndex  = 0;

	/* Send first byte immediately */
	*(Regs->udr) = Handle->txBuffer[Handle->txIndex++];

	/* Enable Data Register Empty interrupt */
	*(Regs->ucsrb) |= (1<<UDRIE);

	return MEGA_OK;
}


/* Internal TX interrupt handler */
static void UART_TxISR_Handler(MEGA_UART_Port Port)
{
	MEGA_UART_HandleType *Handle = &UART_Handle[Port];
	const MEGA_UART_RegType *Regs = &UART_REGS[Port];

	/* If more data remains, send next byte */
	if(Handle->txIndex < Handle->txLength)
	{
		*(Regs->udr) = Handle->txBuffer[Handle->txIndex++];
	}
	else
	{
		/* Transmission finished, disable interrupt */
		*(Regs->ucsrb) &= ~(1<<UDRIE);

		Handle->txLength = 0;
		Handle->txIndex = 0;

		/* Notify user via callback */
		MEGA_UART_TxCpltCallback(Port);
	}
}


/* Read received bytes from RX ring buffer */
uint16_t MEGA_UART_Receive_IT(MEGA_UART_Port port, uint8_t *buffer, uint16_t length)
{
	
	/* Validate parameters */
	if (port >= MEGA_UART_AVAILABLE_PORTS || buffer == NULL || length == 0)
	{
		return MEGA_ERROR;
	}
	
	MEGA_UART_HandleType *Handle = &UART_Handle[port];

	uint16_t count = 0;

	while(count < length)
	{
		/* Stop if buffer is empty */
		if(Handle->rxHead == Handle->rxTail)
		{
			break;
		}

		/* Read byte from ring buffer */
		buffer[count++] = Handle->rxBuffer[Handle->rxTail];

		Handle->rxTail++;

		/* Wrap around buffer index */
		if(Handle->rxTail >= MEGA_UART_RX_BUFFER_SIZE)
		{
			Handle->rxTail = 0;
		}
		
	}

	return count;
}


/* Internal RX interrupt handler */
static void UART_RxISR_Handler(MEGA_UART_Port Port)
{
	const MEGA_UART_RegType *Regs = &UART_REGS[Port];
	MEGA_UART_HandleType *Handle = &UART_Handle[Port];
	
	/* Read received Error */
	uint8_t status = *(Regs->ucsra);

	/* Read received byte from hardware */
	uint8_t data = *(Regs->udr);
	
	if ( status & ((1 << FE) | (1 << DOR) | (1 << PE)) )
	{
		MEGA_UART_RxErrorCpltCallback(Port, status);
		return;
	}

	uint16_t nextHead = Handle->rxHead + 1;

	/* Wrap ring buffer index */
	if(nextHead >= MEGA_UART_RX_BUFFER_SIZE)
	{
		nextHead = 0;
	}
	
	/* Store data only if buffer is not full */
	if(nextHead != Handle->rxTail)
	{
		/* Store byte */
		Handle->rxBuffer[Handle->rxHead] = data;
		Handle->rxHead = nextHead;
		
		/* Notify application */
		MEGA_UART_RxCpltCallback(Port);
	}
	else
	{
		MEGA_UART_RxOverflowCallback(Port);
		return;
	}
}


/* ================= RX INTERRUPT VECTORS ================= */

#if defined(USART0_RX_vect)
ISR(USART0_RX_vect)
{
	UART_RxISR_Handler(MEGA_UART_0);
}
#elif defined(USART_RX_vect)
ISR(USART_RX_vect)
{
	UART_RxISR_Handler(MEGA_UART_0);
}
#elif defined(USART_RXC_vect)
ISR(USART_RXC_vect)
{
	UART_RxISR_Handler(MEGA_UART_0);
}
#endif

#if defined(USART1_RX_vect)
ISR(USART1_RX_vect)
{
	UART_RxISR_Handler(MEGA_UART_1);
}
#endif

#if defined(USART2_RX_vect)
ISR(USART2_RX_vect)
{
	UART_RxISR_Handler(MEGA_UART_2);
}
#endif

#if defined(USART3_RX_vect)
ISR(USART3_RX_vect)
{
	UART_RxISR_Handler(MEGA_UART_3);
}
#endif


/* ================= TX INTERRUPT VECTORS ================= */

#if defined(USART0_UDRE_vect)
ISR(USART0_UDRE_vect)
{
	UART_TxISR_Handler(MEGA_UART_0);
}
#elif defined(USART_UDRE_vect)
ISR(USART_UDRE_vect)
{
	UART_TxISR_Handler(MEGA_UART_0);
}
#endif

#if defined(USART1_UDRE_vect)
ISR(USART1_UDRE_vect)
{
	UART_TxISR_Handler(MEGA_UART_1);
}
#endif

#if defined(USART2_UDRE_vect)
ISR(USART2_UDRE_vect)
{
	UART_TxISR_Handler(MEGA_UART_2);
}
#endif

#if defined(USART3_UDRE_vect)
ISR(USART3_UDRE_vect)
{
	UART_TxISR_Handler(MEGA_UART_3);
}
#endif




__attribute__((weak))
void MEGA_UART_TxCpltCallback(MEGA_UART_Port port)
{
	/* weak callback */
}


__attribute__((weak))
void MEGA_UART_RxCpltCallback(MEGA_UART_Port port)
{
	/* weak callback */
}

__attribute__((weak))
void MEGA_UART_RxOverflowCallback(MEGA_UART_Port port)
{
	/* weak callback */
}

__attribute__((weak))
void MEGA_UART_RxErrorCpltCallback(MEGA_UART_Port port, uint8_t errorflags)
{
	/* weak callback */
}
