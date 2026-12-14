// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

/* generic mmio spi master: +0x00 ctrl, +0x04 status, +0x08 tx, +0x0c rx, +0x10 cs */
typedef struct {
    UINT64 mmio_base;
    UINT32 hz;
    UINT8 mode;
    BOOLEAN used;
} spi_bus;

static k_spinlock spi_lock = K_SPINLOCK_INIT;
static spi_bus spi_buses[KCFG_SPI_MAX];

int k_spi_register(UINT64 mmio_base, UINT32 hz, UINT8 mode, UINT32 *bus_out)
{
    if (mode > 3)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&spi_lock);
    for (UINT32 i = 0; i < KCFG_SPI_MAX; ++i) {
        if (!spi_buses[i].used) {
            spi_buses[i].mmio_base = mmio_base;
            spi_buses[i].hz = hz;
            spi_buses[i].mode = mode;
            spi_buses[i].used = TRUE;
            if (mmio_base)
                *(volatile UINT32 *)(UINTN)(mmio_base + 0x00u) = (UINT32)mode | 0x80u;
            if (bus_out)
                *bus_out = i;
            k_spin_unlock(&spi_lock, fl);
            return K_OK;
        }
    }
    k_spin_unlock(&spi_lock, fl);
    return K_ENOMEM;
}

int k_spi_xfer(UINT32 bus, UINT8 cs, const UINT8 *tx, UINT8 *rx, UINT32 len)
{
    if (bus >= KCFG_SPI_MAX || !spi_buses[bus].used)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&spi_lock);
    UINT64 base = spi_buses[bus].mmio_base;
    if (base)
        *(volatile UINT32 *)(UINTN)(base + 0x10u) = (1u << (cs & 7u));
    for (UINT32 i = 0; i < len; ++i) {
        UINT8 outb = tx ? tx[i] : 0xffu;
        UINT8 inb = outb;
        if (base) {
            for (UINT32 t = 0; t < 65536 && (*(volatile UINT32 *)(UINTN)(base + 0x04u) & 1u); ++t)
                ;
            *(volatile UINT32 *)(UINTN)(base + 0x08u) = outb;
            for (UINT32 t = 0; t < 65536 && !(*(volatile UINT32 *)(UINTN)(base + 0x04u) & 2u); ++t)
                ;
            inb = (UINT8)*(volatile UINT32 *)(UINTN)(base + 0x0cu);
        }
        if (rx)
            rx[i] = inb;
    }
    if (base)
        *(volatile UINT32 *)(UINTN)(base + 0x10u) = 0;
    k_spin_unlock(&spi_lock, fl);
    return K_OK;
}
