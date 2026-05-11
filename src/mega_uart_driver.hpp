/*
- File   : mega-uart-driver.hpp
- Author : Erfan Ganji
- Version: V0.1.0

- Support:
		E-Mail : Erfan.Ganji400@gmail.com

		Github : https://github.com/ErfanGanji87
_______________________________________________________

Description: Avr Uart Driver
_______________________________________________________

*/



#ifndef MEGA_UART_DRIVER
#define MEGA_UART_DRIVER

#include <avr/io.h>
#include <stdint.h>
#include <stddef.h>
#include <avr/interrupt.h>


/* ================= RX BUFFER SIZE =================
 * Size of the internal ring buffer used for interrupt-driven RX.
 * This defines how many bytes can be stored before overflow occurs.
 */
#define MEGA_UART_RX_BUFFER_SIZE   64


/* ================= PARITY CONFIGURATION ================= */

typedef enum
{
	MEGA_UART_PARITY_NONE = 0,   // No parity bit
	MEGA_UART_PARITY_EVEN,       // Even parity
	MEGA_UART_PARITY_ODD         // Odd parity

} MEGA_UART_Parity;


/* ================= STOP BIT CONFIGURATION ================= */

typedef enum
{
	MEGA_UART_STOP_1 = 0,    // 1 stop bit
	MEGA_UART_STOP_2         // 2 stop bits

} MEGA_UART_StopBits;


/* ================= DATA BITS CONFIGURATION ================= */

typedef enum
{
	MEGA_UART_DATA_5 = 5,    // 5-bit data frame
	MEGA_UART_DATA_6,        // 6-bit data frame
	MEGA_UART_DATA_7,        // 7-bit data frame
	MEGA_UART_DATA_8,        // 8-bit data frame
	
} MEGA_UART_DataBits;


/* ================= UART MODE CONFIGURATION ================= */

typedef enum
{
	MEGA_UART_MODE_ASYNC = 0,    // Asynchronous UART mode
	MEGA_UART_MODE_SYNC          // Synchronous UART mode

} MEGA_UART_Mode;


/* ================= UART MODE CONFIGURATION ================= */

typedef enum
{
	MEGA_UART_CLOCK_RISING,		// Rising Clock
	MEGA_UART_CLOCK_FALLING		// Falling Clock
} MEGA_UART_ClockPolarity;


/* ================= FUNCTION RETURN STATUS ================= */

typedef enum
{
	MEGA_OK = 0,     // Operation completed successfully
	MEGA_ERROR,      // Invalid configuration or hardware-related error
	MEGA_BUSY        // UART is currently busy with an operation

} MEGA_StatusType;


/* ================= REGISTER MAPPING STRUCT =================
 * Holds pointers to all hardware registers associated with a UART port.
 * This allows the same driver to work on older and newer AVR devices.
 */
typedef struct
{
	volatile uint8_t* ucsra;   // Control & Status Register A
	volatile uint8_t* ucsrb;   // Control & Status Register B
	volatile uint8_t* ucsrc;   // Control & Status Register C
	volatile uint8_t* ubrrh;   // Baud rate register (high byte)
	volatile uint8_t* ubrrl;   // Baud rate register (low byte)
	volatile uint8_t* udr;     // Data register

} MEGA_UART_RegType;


/* ================= AVAILABLE UART DETECTION =================
 * Different AVR MCUs support different numbers of UART modules.
 * This section automatically detects how many UART ports exist
 * and maps the registers accordingly.
 */

#if defined(UDR3)
#define MEGA_UART_AVAILABLE_PORTS 4
static const MEGA_UART_RegType UART_REGS[MEGA_UART_AVAILABLE_PORTS] =
{
	{ &UCSR0A, &UCSR0B, &UCSR0C, &UBRR0H, &UBRR0L, &UDR0 },
	{ &UCSR1A, &UCSR1B, &UCSR1C, &UBRR1H, &UBRR1L, &UDR1 },
	{ &UCSR2A, &UCSR2B, &UCSR2C, &UBRR2H, &UBRR2L, &UDR2 },
	{ &UCSR3A, &UCSR3B, &UCSR3C, &UBRR3H, &UBRR3L, &UDR3 }
};

#elif defined(UDR2)
#define MEGA_UART_AVAILABLE_PORTS 3
static const MEGA_UART_RegType UART_REGS[MEGA_UART_AVAILABLE_PORTS] =
{
	{ &UCSR0A, &UCSR0B, &UCSR0C, &UBRR0H, &UBRR0L, &UDR0 },
	{ &UCSR1A, &UCSR1B, &UCSR1C, &UBRR1H, &UBRR1L, &UDR1 },
	{ &UCSR2A, &UCSR2B, &UCSR2C, &UBRR2H, &UBRR2L, &UDR2 }
};

#elif defined(UDR1)
#define MEGA_UART_AVAILABLE_PORTS 2
static const MEGA_UART_RegType UART_REGS[MEGA_UART_AVAILABLE_PORTS] =
{
	{ &UCSR0A, &UCSR0B, &UCSR0C, &UBRR0H, &UBRR0L, &UDR0 },
	{ &UCSR1A, &UCSR1B, &UCSR1C, &UBRR1H, &UBRR1L, &UDR1 }
};

#elif defined(UDR0)
#define MEGA_UART_AVAILABLE_PORTS 1
static const MEGA_UART_RegType UART_REGS[MEGA_UART_AVAILABLE_PORTS] =
{
	{ &UCSR0A, &UCSR0B, &UCSR0C, &UBRR0H, &UBRR0L, &UDR0 }
};

#elif defined(UDR)
#define MEGA_UART_AVAILABLE_PORTS 1
static const MEGA_UART_RegType UART_REGS[MEGA_UART_AVAILABLE_PORTS] =
{
	{ &UCSRA, &UCSRB, &UCSRC, &UBRRH, &UBRRL, &UDR }
};
#else
#error "No UART peripheral found on this MCU"
#endif


/* ================= UART PORT ENUM =================
 * Abstracts UART ports into a clean index-based API.
 */

typedef enum
{
	MEGA_UART_0 = 0,
	#if MEGA_UART_AVAILABLE_PORTS > 1
	MEGA_UART_1,
	#endif
	#if MEGA_UART_AVAILABLE_PORTS > 2
	MEGA_UART_2,
	#endif
	#if MEGA_UART_AVAILABLE_PORTS > 3
	MEGA_UART_3
	#endif

} MEGA_UART_Port;


/* ================= USER CONFIGURATION STRUCT =================
 * This struct is passed to MEGA_UART_Init() by the user.
 * It defines the entire UART configuration in one place.
 */
typedef struct
{
	MEGA_UART_Port Port;						// UART instance to configure
	uint32_t BaudRate;							// Desired baud rate

	MEGA_UART_Parity Parity;					// Parity setting
	MEGA_UART_StopBits StopBits;				// Stop bit setting
	MEGA_UART_DataBits DataBits;				// Number of data bits
	MEGA_UART_Mode Mode;						// UART mode (sync/async)
	MEGA_UART_ClockPolarity	ClockPolarity;		// ClockPolarity (Rising/Falling)
	
	uint8_t DoubleSpeed;						// U2X bit (enables double-speed mode)
	uint8_t RxEnable;							// Enable receiver
	uint8_t TxEnable;							// Enable transmitter
	uint8_t RxInterrupt;						// Enable RX interrupt
	uint8_t TxInterrupt;						// Enable TX complete interrupt

} MEGA_UART_ConfigType;


/* ================= DRIVER INTERNAL HANDLE =================
 * This structure stores driver state for each UART port,
 * including transmit buffer, indices, and RX ring buffer.
 */
typedef struct
{
	// Transmit buffer and state
	const uint8_t *txBuffer;        // Pointer to current TX buffer
	volatile uint8_t txLength;     // Number of bytes to send
	volatile uint8_t txIndex;      // Current position in TX buffer
	
	// Ring buffer for interrupt-driven RX
	volatile uint8_t  rxBuffer[MEGA_UART_RX_BUFFER_SIZE];
	volatile uint8_t rxHead;       // Write index
	volatile uint8_t rxTail;       // Read index
	volatile uint8_t  rxBusy;       // Driver state flag

} MEGA_UART_HandleType;


/* ================= PUBLIC API ================= */

MEGA_StatusType MEGA_UART_Init(const MEGA_UART_ConfigType* Config);  

MEGA_StatusType MEGA_UART_Transmit(MEGA_UART_Port Port, const char *Data);  

MEGA_StatusType MEGA_UART_Receive(MEGA_UART_Port Port, uint8_t *DataOut);  

MEGA_StatusType MEGA_UART_Transmit_IT(MEGA_UART_Port Port, const char *Data, uint16_t Length);

uint16_t MEGA_UART_Receive_IT(MEGA_UART_Port port, uint8_t *buffer, uint16_t length);


/* ================= CALLBACKS =================
 * These callbacks are weakly defined so the user can override them.
 * They allow application-level handling of TX/RX completion events.
 */

__attribute__((weak))
void MEGA_UART_TxCpltCallback(MEGA_UART_Port port);


__attribute__((weak))
void MEGA_UART_RxCpltCallback(MEGA_UART_Port port);

__attribute__((weak))
void MEGA_UART_RxOverflowCallback(MEGA_UART_Port port);

__attribute__((weak))
void MEGA_UART_RxErrorCpltCallback(MEGA_UART_Port port, uint8_t errorflags);


#endif
