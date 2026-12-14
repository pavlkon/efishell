// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"
#include "kconfig.h"

#pragma pack(push, 1)
typedef struct {
    char sig[8];
    UINT8 checksum;
    char oem[6];
    UINT8 revision;
    UINT32 rsdt_addr;
    UINT32 length;
    UINT64 xsdt_addr;
    UINT8 ext_checksum;
    UINT8 reserved[3];
} acpi_rsdp;

typedef struct {
    char sig[4];
    UINT32 length;
    UINT8 revision;
    UINT8 checksum;
    char oem[6];
    char oem_table[8];
    UINT32 oem_rev;
    UINT32 creator_id;
    UINT32 creator_rev;
} acpi_sdt_hdr;
#pragma pack(pop)

static UINT64 acpi_root_sdt;
static BOOLEAN acpi_is_xsdt;
static UINT32 acpi_table_count;

static BOOLEAN acpi_eq(const void *a, const void *b, UINT32 n)
{
    const UINT8 *p = (const UINT8 *)a, *q = (const UINT8 *)b;
    for (UINT32 i = 0; i < n; ++i)
        if (p[i] != q[i])
            return FALSE;
    return TRUE;
}

static BOOLEAN acpi_checksum_ok(const void *ptr, UINT32 len)
{
    const UINT8 *p = (const UINT8 *)ptr;
    UINT8 sum = 0;
    for (UINT32 i = 0; i < len; ++i)
        sum = (UINT8)(sum + p[i]);
    return sum == 0;
}

int k_acpi_init_rsdp(const void *rsdp_ptr)
{
    acpi_root_sdt = 0;
    acpi_is_xsdt = FALSE;
    acpi_table_count = 0;
#if !KCFG_ENABLE_ACPI
    (void)rsdp_ptr;
    return K_OK;
#else
    if (!rsdp_ptr)
        return K_EINVAL;
    const acpi_rsdp *r = (const acpi_rsdp *)rsdp_ptr;
    if (!acpi_eq(r->sig, "RSD PTR ", 8))
        return K_EINVAL;
    if (!acpi_checksum_ok(r, 20))
        return K_EINVAL;
    if (r->revision >= 2 && r->xsdt_addr && acpi_checksum_ok(r, r->length >= 36 ? r->length : 36)) {
        const acpi_sdt_hdr *x = (const acpi_sdt_hdr *)(UINTN)r->xsdt_addr;
        if (acpi_eq(x->sig, "XSDT", 4) && x->length >= sizeof(*x) && acpi_checksum_ok(x, x->length)) {
            acpi_root_sdt = r->xsdt_addr;
            acpi_is_xsdt = TRUE;
            acpi_table_count = (x->length - (UINT32)sizeof(*x)) / 8u;
            return K_OK;
        }
    }
    if (r->rsdt_addr) {
        const acpi_sdt_hdr *s = (const acpi_sdt_hdr *)(UINTN)r->rsdt_addr;
        if (acpi_eq(s->sig, "RSDT", 4) && s->length >= sizeof(*s) && acpi_checksum_ok(s, s->length)) {
            acpi_root_sdt = r->rsdt_addr;
            acpi_is_xsdt = FALSE;
            acpi_table_count = (s->length - (UINT32)sizeof(*s)) / 4u;
            return K_OK;
        }
    }
    return K_ENOENT;
#endif
}

const void *k_acpi_find(const char sig[4], UINT32 *len_out)
{
    if (!acpi_root_sdt || !sig)
        return NULL;
    UINTN base = (UINTN)acpi_root_sdt + sizeof(acpi_sdt_hdr);
    for (UINT32 i = 0; i < acpi_table_count; ++i) {
        UINT64 addr = acpi_is_xsdt
            ? *(const UINT64 *)(base + (UINTN)i * 8u)
            : (UINT64)(*(const UINT32 *)(base + (UINTN)i * 4u));
        if (!addr)
            continue;
        const acpi_sdt_hdr *h = (const acpi_sdt_hdr *)(UINTN)addr;
        if (acpi_eq(h->sig, sig, 4) && h->length >= sizeof(*h) && acpi_checksum_ok(h, h->length)) {
            if (len_out)
                *len_out = h->length;
            return h;
        }
    }
    return NULL;
}

UINT32 k_acpi_table_count(void) { return acpi_table_count; }
