// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"

#define COM1_BASE 0x3f8u

static k_spinlock serial_lock = K_SPINLOCK_INIT;
static BOOLEAN serial_ready;
static UINT16 serial_port = COM1_BASE;
static UINT64 serial_mmio;
static UINT32 serial_stride = 1;
static UINT64 serial_tx_bytes;
static UINT64 serial_rx_bytes;

static UINT8 uart_in(UINT32 reg)
{
    if (serial_mmio) {
        volatile UINT8 *p = (volatile UINT8 *)(UINTN)(serial_mmio + (UINT64)reg * serial_stride);
        return *p;
    }
    return arch_in8((UINT16)(serial_port + reg));
}

static void uart_out(UINT32 reg, UINT8 v)
{
    if (serial_mmio) {
        volatile UINT8 *p = (volatile UINT8 *)(UINTN)(serial_mmio + (UINT64)reg * serial_stride);
        *p = v;
        return;
    }
    arch_out8((UINT16)(serial_port + reg), v);
}

int k_serial_init(void)
{
    UINT64 flags = k_spin_lock(&serial_lock);
    /* ns16550a 115200 8n1 with fifo enabled */
    uart_out(1, 0x00);
    uart_out(3, 0x80);
    uart_out(0, 0x01);
    uart_out(1, 0x00);
    uart_out(3, 0x03);
    uart_out(2, 0xc7);
    uart_out(4, 0x0b);
    /* loopback scratch check to confirm uart presence */
    uart_out(4, 0x1e);
    uart_out(0, 0xae);
    BOOLEAN ok = (uart_in(0) == 0xae);
    uart_out(4, 0x0f);
    serial_ready = ok;
    k_spin_unlock(&serial_lock, flags);
    return ok ? K_OK : K_ENOENT;
}

int k_serial_init_mmio(UINT64 base, UINT32 stride)
{
    if (!base || !stride)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&serial_lock);
    serial_mmio = base;
    serial_stride = stride;
    uart_out(1, 0x00);
    uart_out(3, 0x03);
    uart_out(2, 0x07);
    serial_ready = TRUE;
    k_spin_unlock(&serial_lock, flags);
    return K_OK;
}

void k_serial_putc(char c)
{
    if (!serial_ready)
        return;
    UINT64 flags = k_spin_lock(&serial_lock);
    if (c == '\n') {
        for (UINT32 i = 0; i < 65536 && !(uart_in(5) & 0x20); ++i)
            arch_pause();
        uart_out(0, '\r');
    }
    for (UINT32 i = 0; i < 65536 && !(uart_in(5) & 0x20); ++i)
        arch_pause();
    uart_out(0, (UINT8)c);
    ++serial_tx_bytes;
    k_spin_unlock(&serial_lock, flags);
}

void k_serial_write(const char *s, UINT64 len)
{
    if (!s || !serial_ready)
        return;
    for (UINT64 i = 0; i < len; ++i)
        k_serial_putc(s[i]);
}

int k_serial_getc(void)
{
    if (!serial_ready)
        return K_EAGAIN;
    UINT64 flags = k_spin_lock(&serial_lock);
    int ch = K_EAGAIN;
    if (uart_in(5) & 0x01) {
        ch = uart_in(0);
        ++serial_rx_bytes;
    }
    k_spin_unlock(&serial_lock, flags);
    return ch;
}

int k_serial_info_get(k_serial_info *out)
{
    if (!out)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&serial_lock);
    mem_zero(out, sizeof(*out));
    out->ready = serial_ready;
    out->mmio = serial_mmio != 0;
    out->base = serial_mmio ? serial_mmio : serial_port;
    out->baud = 115200;
    out->tx_bytes = serial_tx_bytes;
    out->rx_bytes = serial_rx_bytes;
    str_copy(out->driver, "ns16550a", sizeof(out->driver));
    k_spin_unlock(&serial_lock, flags);
    return K_OK;
}
