# ring-buffer-uart-sim

A pure-C implementation of a **power-of-2 ring buffer** and a **UART frame simulator** built on top of it — demonstrating core embedded systems data structures and serial protocol mechanics without any external dependencies.

## Why this exists

Ring buffers are the backbone of every UART/SPI/I2C driver on every microcontroller that has ever shipped. This project implements them from scratch and then uses the buffer as the transport layer for a bit-accurate UART frame encoder/decoder — the same architecture used in STM32 HAL, ESP-IDF, and Linux serial drivers.

## Features

### Ring Buffer (`ring_buffer.h / .c`)
- Power-of-2 capacity enforced at init — enables branchless index masking (`head & mask`) instead of modulo
- Lock-free single-producer / single-consumer safe (head/tail are `uint32_t`, no ABA problem)
- Bulk `rb_write()` / `rb_read()` with partial-fill semantics
- Overflow and underflow return `-1` (never silently corrupt)
- Wrap-around correctness tested with deliberate mid-buffer writes

### UART Simulator (`uart_sim.h / .c`)
- Configurable: baud rate, **7/8 data bits**, **None/Odd/Even parity**, **1/2 stop bits**
- Bit-accurate frame encoding: START → DATA (LSB-first) → PARITY → STOP
- Full loopback path: TX ring → wire → RX ring
- Error injection and detection: `UART_ERR_PARITY`, `UART_ERR_FRAMING`, `UART_ERR_OVERFLOW`
- Per-instance statistics: TX frames, RX frames, RX error count

## Build

```bash
make
./uart_sim_demo
```

Requires: GCC, standard C library. No external dependencies.

## Test cases included

| Config       | Scenario                         |
|--------------|----------------------------------|
| 115200 8N1   | Clean loopback — "Hello embedUR!"|
| 9600 8E1     | Stop-bit corruption → FRAMING err|
| 57600 7O2    | 2 stop bits, odd parity          |

## Relevance to embedded development

| Concept                  | Where it appears in real firmware        |
|--------------------------|------------------------------------------|
| Ring buffer with masking | STM32 HAL UART RX circular DMA buffer    |
| LSB-first framing        | All UART peripherals (USART, LPUART)     |
| Parity checking          | RS-485 industrial protocols, MODBUS      |
| Error flags bitmask      | Linux `termios`, ESP-IDF `uart_event_t`  |
| Loopback testing         | Hardware-in-loop UART self-test routines |
