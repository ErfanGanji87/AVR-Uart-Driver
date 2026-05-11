# MEGA UART Driver

<p align="center">
  <img src="docs/AVR-Uart.png" alt="MEGA UART Driver Banner" width="100%">
</p>

<p align="center">
  Lightweight interrupt‑driven UART library for AVR MEGA microcontrollers
</p>

---

## Overview

MEGA UART Driver is a lightweight and modular UART library designed for AVR MEGA microcontrollers.
It provides a clean configuration interface, interrupt‑based communication, and user‑friendly APIs for both blocking and non‑blocking transmission modes.

The goal of this library is to offer a compact, portable, and practical UART driver suitable for embedded projects where efficiency and clarity matter.

---

## Features

- Interrupt‑driven RX and TX
- Blocking and non‑blocking transmit functions
- Ring‑buffer based reception
- Multi‑UART support (automatic peripheral detection)
- Weak callbacks for user customization
- Clean and portable C++ implementation
- Very low flash and RAM usage

---

## Supported Devices

Compatible with AVR microcontrollers featuring standard USART peripherals, including:

- ATmega16
- ATmega32
- ATmega128
- ATmega2560
- Other AVR MEGA‑series devices

---

Quick Start

Include the driver header:

```cpp
#include "mega_uart_driver.hpp"
```

Create and configure a UART instance:

```cpp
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
```

Initialize the driver and enable global interrupts:

```cpp
MEGA_UART_Init(&cfg);
sei();
```

---

API Reference

Initialization

```cpp
void MEGA_UART_Init(MEGA_UART_ConfigType* cfg);
void MEGA_UART_DeInit(uint8_t port);
```

MEGA_UART_Init() configures and enables the selected UART peripheral.
MEGA_UART_DeInit() disables and resets the UART instance.

---

Transmit Functions

```cpp
void MEGA_UART_Transmit(uint8_t port, const char* str);
void MEGA_UART_Transmit_IT(uint8_t port, const uint8_t* data, uint16_t len);
```

MEGA_UART_Transmit() — Blocking transmit.
MEGA_UART_Transmit_IT() — Interrupt‑driven non‑blocking transmit.

---

Receive Function

```cpp
uint16_t MEGA_UART_Receive_IT(uint8_t port, uint8_t* buffer, uint16_t maxLen);
```

Reads available bytes from the internal RX ring buffer into the user buffer.

---

Callbacks

```cpp
void MEGA_UART_ErrorCallback(uint8_t port, uint8_t error);
void MEGA_UART_TxCpltCallback(uint8_t port);
void MEGA_UART_RxCpltCallback(uint8_t port);
```

These callbacks are declared as weak inside the library and can be overridden in user code.

---

Usage Notes

- Initialize UART before using any transmit or receive function.
- Enable global interrupts using sei().
- Use blocking transmit for simple applications.
- Use interrupt‑driven transmit for asynchronous communication.
- Poll received data regularly to avoid RX buffer overflow.

---

Typical Workflow

1. Set UART configuration parameters
2. Initialize the driver
3. Enable interrupts with sei()
4. Send a startup message
5. Read incoming data in the main loop
6. Transmit responses

---

License

This project is released under the MIT License.
See the LICENSE file for details.

---

Author

[Erfan Ganji](https://github.com/ErfanGanji87/AVR-Uart-Driver)
Embedded Systems Developer
