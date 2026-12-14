// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"

/* rief v1.0 wire format is always little-endian; enforces w^x */
#define RIEF_MAX_REGIONS  64u
#define RIEF_MAX_SYMS     64u

static BOOLEAN range_ok(UINT64 off, UINT64 len, UINT64 total)
{
    return off <= total && len <= total - off;
}

int k_rief_inspect(const void *image, UINT64 size, k_rief_info *out)
{
    if (!image || !out || size < sizeof(rief_header_t))
        return K_EINVAL;

    const UINT8 *b = (const UINT8 *)image;
    UINT32 magic = rd32(b + 0);
    UINT16 vmajor = rd16(b + 4);
    UINT16 vminor = rd16(b + 6);
    UINT16 arch = rd16(b + 8);
    UINT16 flags = rd16(b + 10);
    UINT32 hsz = rd32(b + 12);
    UINT32 nreg = rd32(b + 16);
    UINT32 nrel = rd32(b + 20);
    UINT32 nimp = rd32(b + 24);
    UINT32 nexp = rd32(b + 28);
    UINT64 reg_off = rd64(b + 32);
    UINT64 rel_off = rd64(b + 40);
    UINT64 imp_off = rd64(b + 48);
    UINT64 exp_off = rd64(b + 56);
    UINT64 str_off = rd64(b + 64);
    UINT64 str_sz = rd64(b + 72);
    UINT32 entry_reg = rd32(b + 80);
    UINT64 entry_off = rd64(b + 88);

    if (magic != RIEF_MAGIC || vmajor != 1u || hsz != sizeof(rief_header_t))
        return K_EINVAL;
    if (nreg == 0u || nreg > RIEF_MAX_REGIONS || nrel > size / sizeof(rief_reloc_t) ||
        (flags & ~RIEF_FLAG_LINUX_ABI) ||
        nimp > RIEF_MAX_SYMS || nexp > RIEF_MAX_SYMS || entry_reg >= nreg)
        return K_EINVAL;

    if (!range_ok(reg_off, (UINT64)nreg * sizeof(rief_region_t), size) ||
        (nrel && !range_ok(rel_off, (UINT64)nrel * sizeof(rief_reloc_t), size)) ||
        (nimp && !range_ok(imp_off, (UINT64)nimp * sizeof(rief_import_t), size)) ||
        (nexp && !range_ok(exp_off, (UINT64)nexp * sizeof(rief_export_t), size)) ||
        (str_sz && !range_ok(str_off, str_sz, size)))
        return K_EINVAL;

    UINT64 total_memsz = 0;
    UINT64 entry_reg_memsz = 0;
    for (UINT32 i = 0; i < nreg; ++i) {
        const UINT8 *r = b + reg_off + (UINT64)i * sizeof(rief_region_t);
        UINT32 rflags = rd32(r + 0);
        UINT64 foff = rd64(r + 8);
        UINT64 fsz = rd64(r + 16);
        UINT64 msz = rd64(r + 24);
        if ((rflags & (RIEF_REGION_W | RIEF_REGION_X)) == (RIEF_REGION_W | RIEF_REGION_X))
            return K_EINVAL;
        if (fsz > msz || !range_ok(foff, fsz, size))
            return K_EINVAL;
        if (msz > (~0ULL) - total_memsz)
            return K_EINVAL;
        total_memsz += msz;
        if (i == entry_reg)
            entry_reg_memsz = msz;
    }
    if (entry_off >= entry_reg_memsz)
        return K_EINVAL;

    mem_zero(out, sizeof(*out));
    out->version_major = vmajor;
    out->version_minor = vminor;
    out->architecture = arch;
    out->flags = flags;
    out->region_count = nreg;
    out->reloc_count = nrel;
    out->import_count = nimp;
    out->export_count = nexp;
    out->entry_region = entry_reg;
    out->entry_offset = entry_off;
    out->total_memsz = total_memsz;
    return K_OK;
}
