// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

/* generic mmio i2c master: +0x00 ctrl, +0x04 status, +0x08 addr, +0x0c data */
typedef struct {
    UINT64 mmio_base;
    UINT32 khz;
    BOOLEAN used;
} i2c_bus;

static k_spinlock i2c_lock = K_SPINLOCK_INIT;
static i2c_bus i2c_buses[KCFG_I2C_MAX];

int k_i2c_register(UINT64 mmio_base, UINT32 khz, UINT32 *bus_out)
{
    if (!khz)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&i2c_lock);
    for (UINT32 i = 0; i < KCFG_I2C_MAX; ++i) {
        if (!i2c_buses[i].used) {
            i2c_buses[i].mmio_base = mmio_base;
            i2c_buses[i].khz = khz;
            i2c_buses[i].used = TRUE;
            if (bus_out)
                *bus_out = i;
            k_spin_unlock(&i2c_lock, fl);
            return K_OK;
        }
    }
    k_spin_unlock(&i2c_lock, fl);
    return K_ENOMEM;
}

int k_i2c_xfer(UINT32 bus, UINT8 addr7, const UINT8 *tx, UINT32 tx_len, UINT8 *rx, UINT32 rx_len)
{
    if (bus >= KCFG_I2C_MAX || !i2c_buses[bus].used || addr7 > 0x7fu)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&i2c_lock);
    UINT64 base = i2c_buses[bus].mmio_base;
    if (base) {
        *(volatile UINT32 *)(UINTN)(base + 0x08u) = (UINT32)(addr7 << 1);
        for (UINT32 i = 0; i < tx_len; ++i) {
            *(volatile UINT32 *)(UINTN)(base + 0x0cu) = tx[i];
            *(volatile UINT32 *)(UINTN)(base + 0x00u) = 1u;
            for (UINT32 t = 0; t < 65536 && (*(volatile UINT32 *)(UINTN)(base + 0x04u) & 1u); ++t)
                ;
        }
        if (rx && rx_len) {
            *(volatile UINT32 *)(UINTN)(base + 0x08u) = (UINT32)((addr7 << 1) | 1u);
            for (UINT32 i = 0; i < rx_len; ++i) {
                *(volatile UINT32 *)(UINTN)(base + 0x00u) = 2u;
                for (UINT32 t = 0; t < 65536 && (*(volatile UINT32 *)(UINTN)(base + 0x04u) & 1u); ++t)
                    ;
                rx[i] = (UINT8)*(volatile UINT32 *)(UINTN)(base + 0x0cu);
            }
        }
    } else if (rx && rx_len) {
        mem_zero(rx, rx_len);
    }
    k_spin_unlock(&i2c_lock, fl);
    return K_OK;
}
