#include <stdio.h>
#include <string.h>
#include "ring_buffer.h"
#include "uart_sim.h"

/* ── Ring-buffer unit tests ───────────────────────────────────────── */
static void test_ring_buffer(void) {
    printf("╔══════════════════════════════════════════╗\n");
    printf("║        Ring Buffer Unit Tests            ║\n");
    printf("╚══════════════════════════════════════════╝\n\n");

    uint8_t   mem[16];
    RingBuffer rb;

    rb_init(&rb, mem, 16);
    printf("[INIT]  capacity=%u  used=%u  free=%u\n\n",
           rb.capacity, rb_used(&rb), rb_free(&rb));

    /* Fill completely */
    printf("[WRITE] Pushing 0x00..0x0F (16 bytes):\n  ");
    for (uint8_t i = 0; i < 16; i++) {
        rb_put(&rb, i);
        printf("%02X ", i);
    }
    printf("\n  Full? %s  Used=%u\n\n",
           rb_is_full(&rb) ? "YES ✓" : "NO ✗", rb_used(&rb));

    /* Overflow check */
    int r = rb_put(&rb, 0xFF);
    printf("[OVERFLOW] rb_put on full buffer → %s\n\n",
           r == -1 ? "returned -1 ✓" : "BUG");

    /* Drain half */
    printf("[READ]  Draining 8 bytes:\n  ");
    for (int i = 0; i < 8; i++) {
        uint8_t b;
        rb_get(&rb, &b);
        printf("%02X ", b);
    }
    printf("\n  Used=%u  Free=%u\n\n", rb_used(&rb), rb_free(&rb));

    /* Wrap-around: write 8 more to force index wrap */
    printf("[WRAP]  Writing 8 more bytes (0xA0..0xA7) — forces wrap-around:\n  ");
    uint8_t wrap_data[] = {0xA0,0xA1,0xA2,0xA3,0xA4,0xA5,0xA6,0xA7};
    rb_write(&rb, wrap_data, 8);
    uint8_t out[16];
    uint32_t n = rb_read(&rb, out, 16);
    for (uint32_t i = 0; i < n; i++) printf("%02X ", out[i]);
    printf("\n  Read=%u bytes  Empty? %s\n\n",
           n, rb_is_empty(&rb) ? "YES ✓" : "NO ✗");
}

/* ── UART loopback tests ──────────────────────────────────────────── */
static void test_uart(const char *label, UartConfig cfg,
                      const char *msg, bool inject_error) {
    printf("╔══════════════════════════════════════════╗\n");
    printf("║  UART Test: %-29s║\n", label);
    printf("╚══════════════════════════════════════════╝\n\n");

    UartSim u;
    uart_init(&u, cfg);

    printf("[TX] Transmitting: \"%s\"\n", msg);
    for (size_t i = 0; i < strlen(msg); i++) {
        uart_print_frame_bits(&u, (uint8_t)msg[i]);
        uart_transmit_byte(&u, (uint8_t)msg[i]);
    }

    /* Optionally corrupt one stop bit to trigger a framing error */
    if (inject_error) {
        printf("\n[INJECT] Corrupting stop bit of first frame → '0'\n");
        /* Last bit of first frame in TX buffer is stop bit; flip it */
        uint8_t frame_len = 1 + cfg.data_bits +
                            (cfg.parity != PARITY_NONE ? 1 : 0) + cfg.stop_bits;
        /* Access raw buffer via direct index (demonstration only) */
        u.tx_buf[(u.tx_rb.tail + frame_len - 1) & u.tx_rb.mask] = '0';
    }

    uart_loopback(&u);   /* wire TX → RX */

    printf("\n[RX] Receiving:\n");
    uint8_t byte;
    int err;
    while ((err = uart_receive_frame(&u, &byte)) != -1) {
        if (err == UART_ERR_NONE)
            printf("  0x%02X '%c'  ✓\n", byte,
                   (byte >= 32 && byte < 127) ? byte : '.');
        else {
            printf("  0x%02X  ✗  errors: ", byte);
            if (err & UART_ERR_PARITY)  printf("[PARITY] ");
            if (err & UART_ERR_FRAMING) printf("[FRAMING] ");
            printf("\n");
        }
    }

    uart_print_stats(&u);
    printf("\n");
}

int main(void) {
    printf("\n");

    /* ── Ring buffer ── */
    test_ring_buffer();

    /* ── UART: 115200 8N1 (standard embedded config) ── */
    UartConfig cfg_8n1 = {
        .baud      = 115200,
        .data_bits = 8,
        .parity    = PARITY_NONE,
        .stop_bits = STOP_BITS_1
    };
    test_uart("115200 8N1 — clean loopback", cfg_8n1, "Hello embedUR!", false);

    /* ── UART: 9600 8E1 with injected framing error ── */
    UartConfig cfg_8e1 = {
        .baud      = 9600,
        .data_bits = 8,
        .parity    = PARITY_EVEN,
        .stop_bits = STOP_BITS_1
    };
    test_uart("9600 8E1 — framing error injected", cfg_8e1, "Hi", true);

    /* ── UART: 57600 7O2 ── */
    UartConfig cfg_7o2 = {
        .baud      = 57600,
        .data_bits = 7,
        .parity    = PARITY_ODD,
        .stop_bits = STOP_BITS_2
    };
    test_uart("57600 7O2 — clean loopback", cfg_7o2, "OK", false);

    return 0;
}
