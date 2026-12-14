// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

/* generic mmio gpio bank layout: +0x00 dir, +0x04 out, +0x08 in, +0x0c irq_mask */
typedef struct {
    UINT64 mmio_base;
    UINT32 pins;
    UINT32 sw_dir;
    UINT32 sw_out;
    UINT32 sw_in;
    BOOLEAN used;
} gpio_bank;

static k_spinlock gpio_lock = K_SPINLOCK_INIT;
static gpio_bank gpio_banks[KCFG_GPIO_MAX];

int k_gpio_register(UINT64 mmio_base, UINT32 pins, UINT32 *bank_out)
{
    if (!pins || pins > 32)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&gpio_lock);
    for (UINT32 i = 0; i < KCFG_GPIO_MAX; ++i) {
        if (!gpio_banks[i].used) {
            mem_zero(&gpio_banks[i], sizeof(gpio_banks[i]));
            gpio_banks[i].mmio_base = mmio_base;
            gpio_banks[i].pins = pins;
            gpio_banks[i].used = TRUE;
            if (bank_out)
                *bank_out = i;
            k_spin_unlock(&gpio_lock, fl);
            return K_OK;
        }
    }
    k_spin_unlock(&gpio_lock, fl);
    return K_ENOMEM;
}

int k_gpio_dir(UINT32 bank, UINT32 pin, BOOLEAN output)
{
    if (bank >= KCFG_GPIO_MAX || !gpio_banks[bank].used || pin >= gpio_banks[bank].pins)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&gpio_lock);
    gpio_bank *b = &gpio_banks[bank];
    if (output)
        b->sw_dir |= (1u << pin);
    else
        b->sw_dir &= ~(1u << pin);
    if (b->mmio_base)
        *(volatile UINT32 *)(UINTN)(b->mmio_base + 0x00u) = b->sw_dir;
    k_spin_unlock(&gpio_lock, fl);
    return K_OK;
}

int k_gpio_write(UINT32 bank, UINT32 pin, BOOLEAN high)
{
    if (bank >= KCFG_GPIO_MAX || !gpio_banks[bank].used || pin >= gpio_banks[bank].pins)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&gpio_lock);
    gpio_bank *b = &gpio_banks[bank];
    if (high)
        b->sw_out |= (1u << pin);
    else
        b->sw_out &= ~(1u << pin);
    if (b->mmio_base)
        *(volatile UINT32 *)(UINTN)(b->mmio_base + 0x04u) = b->sw_out;
    else
        b->sw_in = (b->sw_in & ~b->sw_dir) | (b->sw_out & b->sw_dir);
    k_spin_unlock(&gpio_lock, fl);
    return K_OK;
}

int k_gpio_read(UINT32 bank, UINT32 pin, BOOLEAN *val_out)
{
    if (!val_out || bank >= KCFG_GPIO_MAX || !gpio_banks[bank].used || pin >= gpio_banks[bank].pins)
        return K_EINVAL;
    UINT64 fl = k_spin_lock(&gpio_lock);
    gpio_bank *b = &gpio_banks[bank];
    UINT32 v = b->mmio_base ? *(volatile UINT32 *)(UINTN)(b->mmio_base + 0x08u) : b->sw_in;
    *val_out = ((v >> pin) & 1u) != 0;
    k_spin_unlock(&gpio_lock, fl);
    return K_OK;
}
