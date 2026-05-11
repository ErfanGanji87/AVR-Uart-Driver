# MEGA UART Driver

<p align="center">
  <img src="docs/AVR-Uart.png" alt="MEGA UART Driver Banner" width="100%">
</p>

<p align="center">
  Lightweight interrupt-driven UART library for AVR MEGA microcontrollers
</p>

---

## Overview

MEGA UART Driver is a lightweight and modular UART library for AVR MEGA microcontrollers.  
It provides a clean configuration interface, interrupt-based communication, and simple APIs for both blocking and non-blocking transmission.

This library is designed for embedded applications that need a compact, portable, and practical UART driver without unnecessary complexity.

---

## Features

- Interrupt-driven RX and TX
- Blocking and non-blocking transmit functions
- Ring buffer-based reception
- Multi-UART support with automatic peripheral detection
- Weak callbacks for user customization
- Compact and portable C++ design

---

## Supported Devices

This library is intended for AVR microcontrollers with compatible USART peripherals, including:

- ATmega16
- ATmega32
- ATmega128
- ATmega2560
- Other AVR MEGA-family devices

---

## Quick Start

Include the driver header:

    #include "mega_uart_driver.hpp"

Create and configure a UART instance:

    MEGA_UART_ConfigType cfg;

    cfg.Port        = MEGA_UART_0;
    cfg.BaudRate    = 9600;
    cfg.DataBits    = MEGA_UART_DATA_8;
    cfg.StopBits    = MEGA_UART_STOP_1;
    cfg.Parity      = MEGA_UART_PARITY_NONE;
    cfg.Mode        = MEGA_UART_MODE_ASYNC;
    cfg.DoubleSpeed = 1;

    cfg.RxEnable    = 1;
    cfg.TxEnable    = 1;
    cfg.RxInterrupt = 1;
    cfg.TxInterrupt = 1;

Initialize the driver and enable global interrupts:

    MEGA_UART_Init(&cfg);
    sei();

---

## API Reference

### Initialization

    void MEGA_UART_Init(MEGA_UART_ConfigType* cfg);
    void MEGA_UART_DeInit(uint8_t port);

- `MEGA_UART_Init()` initializes and configures the selected UART peripheral.
- `MEGA_UART_DeInit()` disables and resets the selected UART instance.

### Transmit

    void MEGA_UART_Transmit(uint8_t port, const char* str);
    void MEGA_UART_Transmit_IT(uint8_t port, const uint8_t* data, uint16_t len);

- `MEGA_UART_Transmit()` sends data in blocking mode.
- `MEGA_UART_Transmit_IT()` sends data in interrupt-driven non-blocking mode.

### Receive

    uint16_t MEGA_UART_Receive_IT(uint8_t port, uint8_t* buffer, uint16_t maxLen);

- Reads available bytes from the RX buffer and stores them in the user buffer.

### Callbacks

    void MEGA_UART_ErrorCallback(uint8_t port, uint8_t error);
    void MEGA_UART_TxCpltCallback(uint8_t port);
    void MEGA_UART_RxCpltCallback(uint8_t port);

These callbacks are defined as weak and can be overridden in user code if needed.

---

## Usage Notes

- Initialize the UART before using any transmit or receive function.
- Enable global interrupts with `sei()` if interrupt mode is used.
- Use `MEGA_UART_Transmit()` for simple blocking transmission.
- Use `MEGA_UART_Transmit_IT()` for non-blocking transmission.
- Use `MEGA_UART_Receive_IT()` to retrieve received data from the internal buffer.
- Make sure your application handles received data regularly to avoid buffer overflow.

---

## Typical Use Case

A common workflow is:

1. Configure UART parameters
2. Initialize the driver
3. Enable interrupts
4. Send a startup message
5. Read incoming data in the main loop
6. Respond using either blocking or interrupt-based transmit

---

## License

This project is released under the MIT License.

---

## Author

Your Name / GitHub Username  
Embedded Systems Developer
