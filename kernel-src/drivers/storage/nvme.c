// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

#define NVME_MAX_CTRL 4u

/* nvme mmio register offsets */
#define NVME_REG_CAP   0x00u
#define NVME_REG_VS    0x08u
#define NVME_REG_CC    0x14u
#define NVME_REG_CSTS  0x1cu
#define NVME_REG_AQA   0x24u
#define NVME_REG_ASQ   0x28u
#define NVME_REG_ACQ   0x30u

static k_nvme_info nvme_ctrls[NVME_MAX_CTRL];
static UINT32 nvme_count;

#if KCFG_ENABLE_NVME
static UINT32 nvme_r32(UINT64 base, UINT32 off)
{
    return *(volatile UINT32 *)(UINTN)(base + off);
}

static UINT64 nvme_r64(UINT64 base, UINT32 off)
{
    UINT32 lo = nvme_r32(base, off);
    UINT32 hi = nvme_r32(base, off + 4u);
    return ((UINT64)hi << 32) | lo;
}

static void nvme_w32(UINT64 base, UINT32 off, UINT32 v)
{
    *(volatile UINT32 *)(UINTN)(base + off) = v;
}

static void nvme_w64(UINT64 base, UINT32 off, UINT64 v)
{
    nvme_w32(base, off, (UINT32)(v & 0xffffffffu));
    nvme_w32(base, off + 4u, (UINT32)(v >> 32));
}
#endif

int k_nvme_init(void)
{
    nvme_count = 0;
#if !KCFG_ENABLE_NVME
    return K_OK;
#else
    for (UINT32 bus = 0; bus < 256 && nvme_count < NVME_MAX_CTRL; ++bus) {
        for (UINT32 slot = 0; slot < 32 && nvme_count < NVME_MAX_CTRL; ++slot) {
            for (UINT32 func = 0; func < 8 && nvme_count < NVME_MAX_CTRL; ++func) {
                UINT32 id = pci_read_32((UINT8)bus, (UINT8)slot, (UINT8)func, 0);
                if (id == 0xffffffffu) {
                    if (func == 0)
                        break;
                    continue;
                }
                UINT32 class_reg = pci_read_32((UINT8)bus, (UINT8)slot, (UINT8)func, 0x08);
                /* class 0x01 (mass storage), subclass 0x08 (nvm), progif 0x02 (nvme) */
                if (((class_reg >> 8) & 0xffffffu) != 0x010802u)
                    continue;
                UINT16 bdf = (UINT16)((bus << 8) | (slot << 3) | func);
                UINT32 bar0 = pci_get(bdf, 0x10);
                UINT32 bar1 = pci_get(bdf, 0x14);
                if (bar0 & 1u)
                    continue;
                UINT64 mmio = ((bar0 & 6u) == 4u)
                    ? (((UINT64)bar1 << 32) | (bar0 & ~0xfu))
                    : (UINT64)(bar0 & ~0xfu);
                if (!mmio)
                    continue;
                pci_command(bdf, 0x06, 0);
                k_nvme_info *c = &nvme_ctrls[nvme_count];
                mem_zero(c, sizeof(*c));
                c->id = nvme_count;
                c->pci_bdf = bdf;
                c->vendor = (UINT16)(id & 0xffffu);
                c->device = (UINT16)(id >> 16);
                c->mmio_base = mmio;
                UINT64 cap = nvme_r64(mmio, NVME_REG_CAP);
                c->version = nvme_r32(mmio, NVME_REG_VS);
                c->mqes = (UINT16)((cap & 0xffffu) + 1u);
                c->dstrd = (UINT8)((cap >> 32) & 0xfu);

                /* reset controller before configuring admin queues */
                UINT32 cc = nvme_r32(mmio, NVME_REG_CC);
                if (cc & 1u) {
                    nvme_w32(mmio, NVME_REG_CC, cc & ~1u);
                    for (UINT32 t = 0; t < 200000 && (nvme_r32(mmio, NVME_REG_CSTS) & 1u); ++t)
                        arch_pause();
                }
                UINT64 asq = k_pmm_alloc_aligned(1, 1, 0xffffffffULL);
                UINT64 acq = k_pmm_alloc_aligned(1, 1, 0xffffffffULL);
                if (asq && acq) {
                    mem_zero((void *)(UINTN)asq, 4096);
                    mem_zero((void *)(UINTN)acq, 4096);
                    /* 16-entry admin sq/cq */
                    nvme_w32(mmio, NVME_REG_AQA, (15u << 16) | 15u);
                    nvme_w64(mmio, NVME_REG_ASQ, asq);
                    nvme_w64(mmio, NVME_REG_ACQ, acq);
                    /* iosqes=6 (64B), iocqes=4 (16B), en=1 */
                    nvme_w32(mmio, NVME_REG_CC, (4u << 20) | (6u << 16) | 1u);
                    for (UINT32 t = 0; t < 200000 && !(nvme_r32(mmio, NVME_REG_CSTS) & 1u); ++t)
                        arch_pause();
                    c->ready = (nvme_r32(mmio, NVME_REG_CSTS) & 1u) != 0;
                }
                str_copy(c->driver, "nvme-pci", sizeof(c->driver));
                ++nvme_count;
            }
        }
    }
    return K_OK;
#endif
}

UINT32 k_nvme_count(void) { return nvme_count; }

int k_nvme_get(UINT32 index, k_nvme_info *out)
{
    if (!out || index >= nvme_count)
        return K_ENOENT;
    *out = nvme_ctrls[index];
    return K_OK;
}
