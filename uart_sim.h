#ifndef UART_SIM_H
#define UART_SIM_H

#include <stdint.h>
#include <stdbool.h>
#include "ring_buffer.h"

/* ── UART configuration ───────────────────────────────────────────── */
typedef enum {
    PARITY_NONE = 0,
    PARITY_ODD,
    PARITY_EVEN
} UartParity;

typedef enum {
    STOP_BITS_1 = 1,
    STOP_BITS_2 = 2
} UartStopBits;

typedef struct {
    uint32_t     baud;        /* e.g. 9600, 115200               */
    uint8_t      data_bits;   /* 7 or 8                          */
    UartParity   parity;
    UartStopBits stop_bits;
} UartConfig;

/* ── Error/event flags (can be OR'd) ─────────────────────────────── */
#define UART_ERR_NONE      0x00
#define UART_ERR_PARITY    0x01   /* parity mismatch                 */
#define UART_ERR_FRAMING   0x02   /* stop bit not 1                  */
#define UART_ERR_OVERFLOW  0x04   /* RX ring buffer full             */

/* ── UART peripheral context ─────────────────────────────────────── */
typedef struct {
    UartConfig cfg;

    /* TX path */
    RingBuffer tx_rb;
    uint8_t    tx_buf[256];

    /* RX path */
    RingBuffer rx_rb;
    uint8_t    rx_buf[256];

    /* Statistics */
    uint32_t tx_frames;
    uint32_t rx_frames;
    uint32_t rx_errors;

    /* Last error bitmask */
    uint8_t  last_error;
} UartSim;

/* ── API ─────────────────────────────────────────────────────────── */
void uart_init(UartSim *u, UartConfig cfg);

/*
 * uart_transmit_byte()
 *  Encodes one data byte into a UART frame (start + data + parity + stop
 *  bits), pushes each bit into the TX ring buffer as an ASCII '0'/'1'.
 *  Returns 0 on success, -1 if TX buffer full.
 */
int  uart_transmit_byte(UartSim *u, uint8_t data);

/*
 * uart_receive_frame()
 *  Pops one complete frame from the TX ring buffer, validates parity and
 *  stop bits, stores decoded byte in *out.
 *  Returns UART_ERR_* flags (0 = OK, -1 = no frame available).
 */
int  uart_receive_frame(UartSim *u, uint8_t *out);

/* Drain everything from TX → RX (simulates loopback / wire) */
void uart_loopback(UartSim *u);

void uart_print_frame_bits(UartSim *u, uint8_t data);   /* debug helper */
void uart_print_stats(const UartSim *u);

#endif /* UART_SIM_H */
