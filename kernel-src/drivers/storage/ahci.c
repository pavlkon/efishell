// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

#define AHCI_MAX_HBA 4u

#define AHCI_GHC_AE  (1u << 31)
#define AHCI_SIG_ATA 0x00000101u
#define AHCI_SIG_ATAPI 0xeb140101u

static k_ahci_info ahci_hbas[AHCI_MAX_HBA];
static UINT32 ahci_count;

#if KCFG_ENABLE_AHCI
static UINT32 ahci_r32(UINT64 base, UINT32 off)
{
    return *(volatile UINT32 *)(UINTN)(base + off);
}

static void ahci_w32(UINT64 base, UINT32 off, UINT32 v)
{
    *(volatile UINT32 *)(UINTN)(base + off) = v;
}
#endif

int k_ahci_init(void)
{
    ahci_count = 0;
#if !KCFG_ENABLE_AHCI
    return K_OK;
#else
    for (UINT32 bus = 0; bus < 256 && ahci_count < AHCI_MAX_HBA; ++bus) {
        for (UINT32 slot = 0; slot < 32 && ahci_count < AHCI_MAX_HBA; ++slot) {
            for (UINT32 func = 0; func < 8 && ahci_count < AHCI_MAX_HBA; ++func) {
                UINT32 id = pci_read_32((UINT8)bus, (UINT8)slot, (UINT8)func, 0);
                if (id == 0xffffffffu) {
                    if (func == 0)
                        break;
                    continue;
                }
                UINT32 class_reg = pci_read_32((UINT8)bus, (UINT8)slot, (UINT8)func, 0x08);
                /* class 0x01 (storage), subclass 0x06 (sata), progif 0x01 (ahci) */
                if (((class_reg >> 8) & 0xffffffu) != 0x010601u)
                    continue;
                UINT16 bdf = (UINT16)((bus << 8) | (slot << 3) | func);
                /* ahci abar is pci bar5 (offset 0x24) */
                UINT32 bar5 = pci_get(bdf, 0x24);
                UINT64 abar = (UINT64)(bar5 & ~0xfu);
                if (!abar)
                    continue;
                pci_command(bdf, 0x06, 0);
                k_ahci_info *h = &ahci_hbas[ahci_count];
                mem_zero(h, sizeof(*h));
                h->id = ahci_count;
                h->pci_bdf = bdf;
                h->vendor = (UINT16)(id & 0xffffu);
                h->device = (UINT16)(id >> 16);
                h->abar = abar;

                UINT32 ghc = ahci_r32(abar, 0x04u);
                if (!(ghc & AHCI_GHC_AE))
                    ahci_w32(abar, 0x04u, ghc | AHCI_GHC_AE);

                UINT32 cap = ahci_r32(abar, 0x00u);
                UINT32 pi = ahci_r32(abar, 0x0cu);
                h->version = ahci_r32(abar, 0x10u);
                h->ports_implemented = pi;
                h->max_ports = (cap & 0x1fu) + 1u;

                for (UINT32 p = 0; p < 32; ++p) {
                    if (!(pi & (1u << p)))
                        continue;
                    UINT32 poff = 0x100u + p * 0x80u;
                    UINT32 ssts = ahci_r32(abar, poff + 0x28u);
                    /* det == 3 (device present + phy communication established) */
                    if ((ssts & 0xfu) == 3u) {
                        UINT32 sig = ahci_r32(abar, poff + 0x24u);
                        if (sig == AHCI_SIG_ATA || sig == AHCI_SIG_ATAPI)
                            ++h->active_ports;
                    }
                }
                str_copy(h->driver, "ahci-sata", sizeof(h->driver));
                ++ahci_count;
            }
        }
    }
    return K_OK;
#endif
}

UINT32 k_ahci_count(void) { return ahci_count; }

int k_ahci_get(UINT32 index, k_ahci_info *out)
{
    if (!out || index >= ahci_count)
        return K_ENOENT;
    *out = ahci_hbas[index];
    return K_OK;
}
