// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"

/* intel 6300esb pci watchdog (0x8086:0x25ab) */
#define WDT_PCI_VID 0x8086u
#define WDT_PCI_DID 0x25abu

static k_spinlock wdt_lock = K_SPINLOCK_INIT;
static BOOLEAN wdt_hw;
static BOOLEAN wdt_armed;
static UINT16 wdt_bdf;
static UINT64 wdt_mmio;
static UINT32 wdt_timeout_ms;
static UINT64 wdt_last_kick_ms;
static UINT64 wdt_kicks;

static void esb_unlock(void)
{
    volatile UINT32 *reload = (volatile UINT32 *)(UINTN)(wdt_mmio + 0x0cu);
    *reload = 0x80u;
    *reload = 0x86u;
}

int k_wdt_init(void)
{
    UINT64 flags = k_spin_lock(&wdt_lock);
    wdt_hw = FALSE;
    wdt_armed = FALSE;
    for (UINT32 bus = 0; bus < 256; ++bus) {
        for (UINT32 slot = 0; slot < 32; ++slot) {
            for (UINT32 func = 0; func < 8; ++func) {
                UINT32 id = pci_read_32((UINT8)bus, (UINT8)slot, (UINT8)func, 0);
                if (id == 0xffffffffu) {
                    if (func == 0)
                        break;
                    continue;
                }
                if ((id & 0xffffu) == WDT_PCI_VID && (id >> 16) == WDT_PCI_DID) {
                    UINT16 bdf = (UINT16)((bus << 8) | (slot << 3) | func);
                    UINT64 bar = pci_mbar(bdf, 0x10);
                    if (bar && k_mmio_map(bar, 4096) == K_OK) {
                        pci_command(bdf, 0x02, 0);
                        wdt_bdf = bdf;
                        wdt_mmio = bar;
                        wdt_hw = TRUE;
                        goto done;
                    }
                }
            }
        }
    }
done:
    k_spin_unlock(&wdt_lock, flags);
    return K_OK;
}

int k_wdt_arm(UINT32 timeout_ms)
{
    if (timeout_ms < 100 || timeout_ms > 600000)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&wdt_lock);
    wdt_timeout_ms = timeout_ms;
    wdt_last_kick_ms = k_uptime_ms();
    wdt_armed = TRUE;
    if (wdt_hw) {
        /* 33 mhz / 2^15 ~= 1007 hz preload tick */
        UINT32 ticks = (timeout_ms > 524000u) ? 0xfffffu : (timeout_ms * 1007u) / 1000u;
        esb_unlock();
        *(volatile UINT32 *)(UINTN)(wdt_mmio + 0x00u) = ticks & 0xfffffu;
        esb_unlock();
        *(volatile UINT32 *)(UINTN)(wdt_mmio + 0x04u) = ticks & 0xfffffu;
        pci_put(wdt_bdf, 0x60, 0x0002u);
        esb_unlock();
        *(volatile UINT32 *)(UINTN)(wdt_mmio + 0x0cu) = 0x100u;
    }
    k_spin_unlock(&wdt_lock, flags);
    return K_OK;
}

int k_wdt_kick(void)
{
    UINT64 flags = k_spin_lock(&wdt_lock);
    if (!wdt_armed) {
        k_spin_unlock(&wdt_lock, flags);
        return K_EINVAL;
    }
    wdt_last_kick_ms = k_uptime_ms();
    ++wdt_kicks;
    if (wdt_hw) {
        esb_unlock();
        *(volatile UINT32 *)(UINTN)(wdt_mmio + 0x0cu) = 0x100u;
    }
    k_spin_unlock(&wdt_lock, flags);
    return K_OK;
}

int k_wdt_stop(void)
{
    UINT64 flags = k_spin_lock(&wdt_lock);
    wdt_armed = FALSE;
    if (wdt_hw)
        pci_put(wdt_bdf, 0x60, 0x0000u);
    k_spin_unlock(&wdt_lock, flags);
    return K_OK;
}

int k_wdt_status(k_wdt_info *out)
{
    if (!out)
        return K_EINVAL;
    UINT64 flags = k_spin_lock(&wdt_lock);
    mem_zero(out, sizeof(*out));
    out->armed = wdt_armed;
    out->hardware = wdt_hw;
    out->timeout_ms = wdt_timeout_ms;
    out->kicks = wdt_kicks;
    out->last_kick_ms = wdt_last_kick_ms;
    str_copy(out->driver, wdt_hw ? "i6300esb" : "soft-wdt", sizeof(out->driver));
    k_spin_unlock(&wdt_lock, flags);
    return K_OK;
}
