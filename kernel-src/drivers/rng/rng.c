// SPDX-License-Identifier: GPL-2.0-only
#include "kernel_internal.h"

static k_spinlock rng_lock = K_SPINLOCK_INIT;
static UINT32 rng_state[16];
static UINT32 rng_counter;
static BOOLEAN rng_hw_backed;
static BOOLEAN rng_seeded;

static UINT32 rotl32(UINT32 v, UINT32 n) { return (v << n) | (v >> (32u - n)); }

static void qr(UINT32 *x, UINT32 a, UINT32 b, UINT32 c, UINT32 d)
{
    x[a] += x[b]; x[d] = rotl32(x[d] ^ x[a], 16);
    x[c] += x[d]; x[b] = rotl32(x[b] ^ x[c], 12);
    x[a] += x[b]; x[d] = rotl32(x[d] ^ x[a], 8);
    x[c] += x[d]; x[b] = rotl32(x[b] ^ x[c], 7);
}

static void chacha20_block(UINT32 out[16], const UINT32 in[16])
{
    UINT32 x[16];
    for (int i = 0; i < 16; ++i)
        x[i] = in[i];
    for (int i = 0; i < 10; ++i) {
        qr(x, 0, 4, 8, 12); qr(x, 1, 5, 9, 13);
        qr(x, 2, 6, 10, 14); qr(x, 3, 7, 11, 15);
        qr(x, 0, 5, 10, 15); qr(x, 1, 6, 11, 12);
        qr(x, 2, 7, 8, 13); qr(x, 3, 4, 9, 14);
    }
    for (int i = 0; i < 16; ++i)
        out[i] = x[i] + in[i];
}

void k_rng_mix(const void *entropy, UINT64 bytes)
{
    if (!entropy || !bytes)
        return;
    const UINT8 *p = entropy;
    UINT64 flags = k_spin_lock(&rng_lock);
    for (UINT64 i = 0; i < bytes; ++i) {
        UINT32 idx = 4u + (UINT32)(i % 12u);
        rng_state[idx] = rotl32(rng_state[idx] ^ ((UINT32)p[i] * 0x9e3779b1u), 5);
    }
    rng_seeded = TRUE;
    k_spin_unlock(&rng_lock, flags);
}

int k_rng_init(void)
{
    UINT64 flags = k_spin_lock(&rng_lock);
    /* chacha20 sigma constant */
    rng_state[0] = 0x61707865u;
    rng_state[1] = 0x3320646eu;
    rng_state[2] = 0x79622d32u;
    rng_state[3] = 0x6b206574u;
    BOOLEAN hw = FALSE;
    for (int i = 4; i < 16; ++i) {
        UINT64 v = 0;
        if (arch_random64(&v)) {
            hw = TRUE;
        } else {
            v = arch_cycle_count() ^ (arch_identity_seed() + (UINT64)i * 0x9e3779b97f4a7c15ULL);
        }
        rng_state[i] ^= (UINT32)(v ^ (v >> 32));
    }
    rng_counter = 1;
    rng_hw_backed = hw;
    rng_seeded = TRUE;
    k_spin_unlock(&rng_lock, flags);
    return K_OK;
}

int k_rng_fill(void *buf, UINT64 bytes)
{
    if (!buf && bytes)
        return K_EINVAL;
    if (!rng_seeded)
        k_rng_init();
    UINT8 *dst = buf;
    UINT64 flags = k_spin_lock(&rng_lock);
    while (bytes) {
        UINT64 hw = 0;
        if (rng_hw_backed && arch_random64(&hw)) {
            rng_state[14] ^= (UINT32)hw;
            rng_state[15] ^= (UINT32)(hw >> 32);
        }
        rng_state[12] = ++rng_counter;
        rng_state[13] ^= (UINT32)arch_cycle_count();
        UINT32 block[16];
        chacha20_block(block, rng_state);
        UINT64 take = bytes < 64 ? bytes : 64;
        mem_copy(dst, block, (UINTN)take);
        dst += take;
        bytes -= take;
    }
    k_spin_unlock(&rng_lock, flags);
    return K_OK;
}

UINT64 k_rng_u64(void)
{
    UINT64 v = 0;
    k_rng_fill(&v, sizeof(v));
    return v;
}

BOOLEAN k_rng_hw_backed(void) { return rng_hw_backed; }
