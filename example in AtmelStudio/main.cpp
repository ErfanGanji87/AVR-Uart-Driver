#include "mega_uart_driver.hpp"
#include <string.h>

#define UART_PORT MEGA_UART_0

uint8_t rxBuffer[64];

int main(void)
{
	MEGA_UART_ConfigType cfg;

	// Configure UART parameters
	cfg.Port = UART_PORT;
	cfg.BaudRate = 9600;
	cfg.DataBits = MEGA_UART_DATA_8;
	cfg.StopBits = MEGA_UART_STOP_1;
	cfg.Parity   = MEGA_UART_PARITY_NONE;
	cfg.Mode = MEGA_UART_MODE_ASYNC;
	cfg.DoubleSpeed = 1;

	// Enable RX/TX and their interrupts
	cfg.RxEnable = 1;
	cfg.TxEnable = 1;
	cfg.RxInterrupt = 1;
	cfg.TxInterrupt = 1;

	// Initialize UART with the specified configuration
	MEGA_UART_Init(&cfg);

	// Enable global interrupts
	sei();

	// Send startup message using interrupt-based transmit
	MEGA_UART_Transmit_IT(UART_PORT, "UART Test Ready\r\n", strlen("UART Test Ready\r\n"));

	// Buffer used to accumulate received data
	memset(rxBuffer, 0, sizeof(rxBuffer));
	uint16_t bufIndex = 0;

	while (1)
	{
		// Read available bytes from the RX interrupt ring buffer
		uint16_t n = MEGA_UART_Receive_IT(UART_PORT, &rxBuffer[bufIndex], sizeof(rxBuffer) - bufIndex - 1);

		// Advance buffer index by number of received bytes
		bufIndex += n;

		// Ensure the buffer is null-terminated so string functions work correctly
		rxBuffer[bufIndex] = '\0';

		if (bufIndex > 0)
		{
			// Check if the command "Int" exists in the buffer
			if (strstr((char*)rxBuffer, "Int"))
			{
				// Respond using interrupt-based transmit
				MEGA_UART_Transmit_IT(UART_PORT, "\r\nIT Mode Response\r\n", strlen("\r\nIT Mode Response\r\n"));

				// Reset buffer after processing command
				bufIndex = 0;
				memset(rxBuffer, 0, sizeof(rxBuffer));
			}

			// Check if the command "Bloc" exists in the buffer
			else if (strstr((char*)rxBuffer, "Bloc"))
			{
				// Respond using blocking transmit
				MEGA_UART_Transmit(UART_PORT, "\r\nBlocking Mode Response\r\n");

				// Reset buffer after processing command
				bufIndex = 0;
				memset(rxBuffer, 0, sizeof(rxBuffer));
			}

			// Prevent buffer overflow if too much data is received
			if (bufIndex >= sizeof(rxBuffer) - 1)
			{
				bufIndex = 0;
				memset(rxBuffer, 0, sizeof(rxBuffer));
			}
		}
	}
}
