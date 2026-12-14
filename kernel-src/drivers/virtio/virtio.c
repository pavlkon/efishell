// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"

#define VIRTIO_PCI_VID 0x1af4u
#define VIRTIO_MMIO_MAGIC 0x74726976u

#define VIRTIO_STATUS_ACK 1u
#define VIRTIO_STATUS_DRIVER 2u
#define VIRTIO_STATUS_DRIVER_OK 4u
#define VIRTIO_STATUS_FEATURES_OK 8u

#define VRING_DESC_F_NEXT 1u
#define VRING_DESC_F_WRITE 2u

#pragma pack(push, 1)
typedef struct {
    UINT64 addr;
    UINT32 len;
    UINT16 flags;
    UINT16 next;
} vring_desc;
#pragma pack(pop)

typedef struct {
    UINT16 bdf;
    UINT16 pci_device;
    UINT32 device_type;
    UINT16 io_base;
    UINT64 mmio_base;
    BOOLEAN modern;
    BOOLEAN active;
    char driver[20];
} virtio_dev;

static virtio_dev vdevs[K_VIRTIO_MAX];
static UINT32 vdev_count;

static const char *virtio_type_name(UINT32 type)
{
    switch (type) {
    case K_VIRTIO_NET: return "virtio-net";
    case K_VIRTIO_BLK: return "virtio-blk";
    case K_VIRTIO_CONSOLE: return "virtio-console";
    case K_VIRTIO_RNG: return "virtio-rng";
    case K_VIRTIO_GPU: return "virtio-gpu";
    case K_VIRTIO_INPUT: return "virtio-input";
    default: return "virtio-dev";
    }
}

static UINT32 pci_id_to_type(UINT16 did)
{
    /* transitional ids 0x1000..0x103f, modern ids 0x1040 + device_id */
    if (did >= 0x1040u)
        return (UINT32)(did - 0x1040u);
    switch (did) {
    case 0x1000u: return K_VIRTIO_NET;
    case 0x1001u: return K_VIRTIO_BLK;
    case 0x1003u: return K_VIRTIO_CONSOLE;
    case 0x1005u: return K_VIRTIO_RNG;
    default: return 0;
    }
}

static void virtio_rng_harvest_legacy(UINT16 io)
{
    /* legacy pci virtio-rng queue 0 single-descriptor harvest */
    arch_out8((UINT16)(io + 18), 0);
    arch_out8((UINT16)(io + 18), VIRTIO_STATUS_ACK | VIRTIO_STATUS_DRIVER);
    arch_out32((UINT16)(io + 4), 0);
    arch_out16((UINT16)(io + 14), 0);
    UINT16 qsz = arch_in16((UINT16)(io + 12));
    if (!qsz || qsz > 256)
        return;
    UINT64 qphys = k_pmm_alloc_pages(2, 0x100000000ULL);
    UINT64 bphys = k_pmm_alloc_pages(1, 0x100000000ULL);
    if (!qphys || !bphys) {
        if (qphys) k_pmm_free_pages(qphys, 2);
        if (bphys) k_pmm_free_pages(bphys, 1);
        return;
    }
    mem_zero((void *)(UINTN)qphys, 8192);
    mem_zero((void *)(UINTN)bphys, 4096);
    vring_desc *desc = (vring_desc *)(UINTN)qphys;
    desc[0].addr = bphys;
    desc[0].len = 64;
    desc[0].flags = VRING_DESC_F_WRITE;
    desc[0].next = 0;
    UINT16 *avail = (UINT16 *)(UINTN)(qphys + (UINT64)qsz * 16ULL);
    avail[0] = 0;
    avail[1] = 1;
    avail[2] = 0;
    UINT64 used_off = ALIGN_UP((UINT64)qsz * 16ULL + 6ULL + (UINT64)qsz * 2ULL, 4096ULL);
    volatile UINT16 *used_idx = (volatile UINT16 *)(UINTN)(qphys + used_off + 2ULL);

    arch_full_fence();
    arch_out32((UINT16)(io + 8), (UINT32)(qphys >> 12));
    arch_out8((UINT16)(io + 18), VIRTIO_STATUS_ACK | VIRTIO_STATUS_DRIVER | VIRTIO_STATUS_DRIVER_OK);
    arch_out16((UINT16)(io + 16), 0);

    for (UINT32 i = 0; i < 200000 && *used_idx == 0; ++i)
        arch_pause();
    if (*used_idx != 0)
        k_rng_mix((const void *)(UINTN)bphys, 64);

    arch_out8((UINT16)(io + 18), 0);
    k_pmm_free_pages(bphys, 1);
    k_pmm_free_pages(qphys, 2);
}

int k_virtio_probe_mmio(UINT64 base)
{
    if (!base || vdev_count >= K_VIRTIO_MAX)
        return K_EINVAL;
    if (k_mmio_map(base, 4096) != K_OK)
        return K_EIO;
    volatile UINT32 *regs = (volatile UINT32 *)(UINTN)base;
    if (regs[0] != VIRTIO_MMIO_MAGIC)
        return K_ENOENT;
    UINT32 ver = regs[1];
    UINT32 dev_id = regs[2];
    if (!dev_id || (ver != 1u && ver != 2u))
        return K_ENOENT;
    virtio_dev *d = &vdevs[vdev_count++];
    mem_zero(d, sizeof(*d));
    d->device_type = dev_id;
    d->mmio_base = base;
    d->modern = (ver == 2u);
    d->active = TRUE;
    str_copy(d->driver, virtio_type_name(dev_id), sizeof(d->driver));
    return K_OK;
}

int k_virtio_init(void)
{
    vdev_count = 0;
    for (UINT32 bus = 0; bus < 256 && vdev_count < K_VIRTIO_MAX; ++bus) {
        for (UINT32 slot = 0; slot < 32 && vdev_count < K_VIRTIO_MAX; ++slot) {
            for (UINT32 func = 0; func < 8 && vdev_count < K_VIRTIO_MAX; ++func) {
                UINT32 id = pci_read_32((UINT8)bus, (UINT8)slot, (UINT8)func, 0);
                if (id == 0xffffffffu) {
                    if (func == 0)
                        break;
                    continue;
                }
                UINT16 vid = (UINT16)(id & 0xffffu);
                UINT16 did = (UINT16)(id >> 16);
                if (vid != VIRTIO_PCI_VID || did < 0x1000u || did > 0x107fu)
                    continue;
                UINT16 bdf = (UINT16)((bus << 8) | (slot << 3) | func);
                UINT32 bar0 = pci_get(bdf, 0x10);
                UINT32 dtype = pci_id_to_type(did);
                if (!dtype)
                    continue;
                virtio_dev *d = &vdevs[vdev_count++];
                mem_zero(d, sizeof(*d));
                d->bdf = bdf;
                d->pci_device = did;
                d->device_type = dtype;
                d->modern = (did >= 0x1040u);
                str_copy(d->driver, virtio_type_name(dtype), sizeof(d->driver));
                if ((bar0 & 1u) && (bar0 & ~3u)) {
                    d->io_base = (UINT16)(bar0 & ~3u);
                    pci_command(bdf, 0x05, 0);
                    d->active = TRUE;
                    if (dtype == K_VIRTIO_RNG && !d->modern)
                        virtio_rng_harvest_legacy(d->io_base);
                } else {
                    d->mmio_base = pci_mbar(bdf, 0x10);
                    if (!d->mmio_base)
                        d->mmio_base = pci_mbar(bdf, 0x20);
                    if (d->mmio_base && k_mmio_map(d->mmio_base, 4096) == K_OK) {
                        pci_command(bdf, 0x06, 0);
                        d->active = TRUE;
                    }
                }
            }
        }
    }
    return K_OK;
}

UINT32 k_virtio_count(void) { return vdev_count; }

int k_virtio_get(UINT32 index, k_virtio_info *out)
{
    if (!out || index >= vdev_count)
        return K_ENOENT;
    const virtio_dev *d = &vdevs[index];
    mem_zero(out, sizeof(*out));
    out->id = index;
    out->device_type = d->device_type;
    out->pci_bdf = d->bdf;
    out->pci_device = d->pci_device;
    out->io_base = d->io_base;
    out->mmio_base = d->mmio_base;
    out->modern = d->modern;
    out->active = d->active;
    str_copy(out->driver, d->driver, sizeof(out->driver));
    return K_OK;
}
