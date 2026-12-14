// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"

#define FDT_MAGIC 0xd00dfeedu
#define FDT_BEGIN_NODE 1u
#define FDT_END_NODE 2u
#define FDT_PROP 3u
#define FDT_NOP 4u
#define FDT_END 9u

static UINT32 be32(const void *p)
{
    const UINT8 *b = p;
    return ((UINT32)b[0] << 24) | ((UINT32)b[1] << 16) | ((UINT32)b[2] << 8) | b[3];
}

static UINT64 be64(const void *p)
{
    const UINT8 *b = p;
    return ((UINT64)be32(b) << 32) | be32(b + 4);
}

int k_fdt_validate(const void *dtb, UINT32 *total_size)
{
    if (!dtb)
        return K_EINVAL;
    if (be32(dtb) != FDT_MAGIC)
        return K_ENOEXEC;
    UINT32 size = be32((const UINT8 *)dtb + 4);
    UINT32 off_struct = be32((const UINT8 *)dtb + 8);
    UINT32 off_strings = be32((const UINT8 *)dtb + 12);
    UINT32 ver = be32((const UINT8 *)dtb + 20);
    if (size < 40 || ver < 16 || off_struct >= size || off_strings >= size)
        return K_EINVAL;
    if (total_size)
        *total_size = size;
    return K_OK;
}

static BOOLEAN name_prefix(const char *node, const char *prefix)
{
    while (*prefix) {
        if (*node++ != *prefix++)
            return FALSE;
    }
    return *node == 0 || *node == '@';
}

int k_fdt_find_prop(const void *dtb, const char *node_prefix, const char *prop_name,
                    const void **value, UINT32 *len)
{
    UINT32 total = 0;
    int e = k_fdt_validate(dtb, &total);
    if (e != K_OK)
        return e;
    const UINT8 *base = dtb;
    UINT32 off_struct = be32(base + 8);
    UINT32 off_strings = be32(base + 12);
    UINT32 size_struct = be32(base + 36);
    if (!span_ok(off_struct, size_struct, total))
        return K_EINVAL;
    UINT32 pos = off_struct;
    UINT32 end = off_struct + size_struct;
    int depth = 0;
    int match_depth = -1;
    while (pos + 4 <= end) {
        UINT32 tok = be32(base + pos);
        pos += 4;
        if (tok == FDT_NOP)
            continue;
        if (tok == FDT_END)
            break;
        if (tok == FDT_BEGIN_NODE) {
            const char *nm = (const char *)(base + pos);
            UINT32 nlen = 0;
            while (pos + nlen < end && nm[nlen])
                ++nlen;
            if (pos + nlen >= end)
                return K_EINVAL;
            pos = (UINT32)ALIGN_UP(pos + nlen + 1, 4);
            ++depth;
            if (match_depth < 0 && name_prefix(nm, node_prefix))
                match_depth = depth;
        } else if (tok == FDT_END_NODE) {
            if (depth == match_depth)
                match_depth = -1;
            --depth;
        } else if (tok == FDT_PROP) {
            if (pos + 8 > end)
                return K_EINVAL;
            UINT32 plen = be32(base + pos);
            UINT32 nameoff = be32(base + pos + 4);
            pos += 8;
            if (pos + plen > end || off_strings + nameoff >= total)
                return K_EINVAL;
            const char *pname = (const char *)(base + off_strings + nameoff);
            if (match_depth == depth && str_eq(pname, prop_name)) {
                if (value)
                    *value = base + pos;
                if (len)
                    *len = plen;
                return K_OK;
            }
            pos = (UINT32)ALIGN_UP(pos + plen, 4);
        } else {
            return K_EINVAL;
        }
    }
    return K_ENOENT;
}

int k_fdt_memory(const void *dtb, UINT64 *base_out, UINT64 *size_out)
{
    const void *val = NULL;
    UINT32 len = 0;
    int e = k_fdt_find_prop(dtb, "memory", "reg", &val, &len);
    if (e != K_OK)
        return e;
    if (len >= 16) {
        if (base_out) *base_out = be64(val);
        if (size_out) *size_out = be64((const UINT8 *)val + 8);
        return K_OK;
    }
    if (len >= 8) {
        if (base_out) *base_out = be32(val);
        if (size_out) *size_out = be32((const UINT8 *)val + 4);
        return K_OK;
    }
    return K_EINVAL;
}
