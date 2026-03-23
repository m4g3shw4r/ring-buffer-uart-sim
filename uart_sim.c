#include "uart_sim.h"
#include <stdio.h>
#include <string.h>

/* ── helpers ──────────────────────────────────────────────────────── */
static uint8_t calc_parity(uint8_t data, uint8_t bits, UartParity mode) {
    if (mode == PARITY_NONE) return 0;
    uint8_t ones = 0;
    for (uint8_t i = 0; i < bits; i++) ones += (data >> i) & 1;
    if (mode == PARITY_EVEN) return ones & 1;      /* even: add 1 if odd count */
    else                     return !(ones & 1);   /* odd:  add 1 if even count */
}

/* Bits per frame: 1(start) + data_bits + parity(0/1) + stop_bits */
static uint8_t frame_bits(const UartConfig *c) {
    return 1 + c->data_bits + (c->parity != PARITY_NONE ? 1 : 0) + c->stop_bits;
}

/* ── API ──────────────────────────────────────────────────────────── */
void uart_init(UartSim *u, UartConfig cfg) {
    memset(u, 0, sizeof(*u));
    u->cfg = cfg;
    rb_init(&u->tx_rb, u->tx_buf, 256);
    rb_init(&u->rx_rb, u->rx_buf, 256);
}

int uart_transmit_byte(UartSim *u, uint8_t data) {
    uint8_t par = calc_parity(data, u->cfg.data_bits, u->cfg.parity);
    uint8_t total = frame_bits(&u->cfg);

    /* Check space: each bit stored as one byte ('0' or '1') */
    if (rb_free(&u->tx_rb) < total) return -1;

    /* START bit — always 0 */
    rb_put(&u->tx_rb, '0');

    /* DATA bits — LSB first (standard UART) */
    for (int i = 0; i < u->cfg.data_bits; i++)
        rb_put(&u->tx_rb, ((data >> i) & 1) ? '1' : '0');

    /* PARITY bit */
    if (u->cfg.parity != PARITY_NONE)
        rb_put(&u->tx_rb, par ? '1' : '0');

    /* STOP bit(s) — always 1 */
    for (uint8_t i = 0; i < (uint8_t)u->cfg.stop_bits; i++)
        rb_put(&u->tx_rb, '1');

    u->tx_frames++;
    return 0;
}

int uart_receive_frame(UartSim *u, uint8_t *out) {
    uint8_t total = frame_bits(&u->cfg);
    if (rb_used(&u->rx_rb) < total) return -1;

    u->last_error = UART_ERR_NONE;

    /* START bit */
    uint8_t bit;
    rb_get(&u->rx_rb, &bit);
    if (bit != '0') {
        u->last_error |= UART_ERR_FRAMING;
        u->rx_errors++;
    }

    /* DATA bits */
    uint8_t data = 0;
    for (int i = 0; i < u->cfg.data_bits; i++) {
        rb_get(&u->rx_rb, &bit);
        if (bit == '1') data |= (1 << i);
    }

    /* PARITY bit */
    if (u->cfg.parity != PARITY_NONE) {
        uint8_t rx_par;
        rb_get(&u->rx_rb, &rx_par);
        uint8_t exp_par = calc_parity(data, u->cfg.data_bits, u->cfg.parity);
        if ((rx_par == '1') != exp_par) {
            u->last_error |= UART_ERR_PARITY;
            u->rx_errors++;
        }
    }

    /* STOP bit(s) */
    for (uint8_t i = 0; i < (uint8_t)u->cfg.stop_bits; i++) {
        rb_get(&u->rx_rb, &bit);
        if (bit != '1') {
            u->last_error |= UART_ERR_FRAMING;
            u->rx_errors++;
        }
    }

    *out = data;
    u->rx_frames++;
    return u->last_error;
}

void uart_loopback(UartSim *u) {
    uint8_t b;
    while (rb_get(&u->tx_rb, &b) == 0)
        rb_put(&u->rx_rb, b);
}

void uart_print_frame_bits(UartSim *u, uint8_t data) {
    uint8_t par = calc_parity(data, u->cfg.data_bits, u->cfg.parity);
    printf("  Frame [0x%02X '%c'] @ %u baud | ", data,
           (data >= 32 && data < 127) ? data : '.', u->cfg.baud);
    printf("START=0 | DATA(LSB-first)=");
    for (int i = 0; i < u->cfg.data_bits; i++)
        printf("%d", (data >> i) & 1);
    if (u->cfg.parity != PARITY_NONE)
        printf(" | PAR=%d", par);
    for (uint8_t i = 0; i < (uint8_t)u->cfg.stop_bits; i++)
        printf(" | STOP=1");
    printf("\n");
}

void uart_print_stats(const UartSim *u) {
    printf("\n── UART Stats ──────────────────────────────\n");
    printf("  Baud      : %u\n",  u->cfg.baud);
    printf("  Frame fmt : 1-%d-%s-%d\n",
           u->cfg.data_bits,
           u->cfg.parity == PARITY_NONE ? "N" :
           u->cfg.parity == PARITY_ODD  ? "O" : "E",
           u->cfg.stop_bits);
    printf("  TX frames : %u\n",  u->tx_frames);
    printf("  RX frames : %u\n",  u->rx_frames);
    printf("  RX errors : %u\n",  u->rx_errors);
    printf("────────────────────────────────────────────\n");
}
