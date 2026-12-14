// SPDX-License-Identifier: GPL-2.0-only
#ifndef KCONFIG_H
#define KCONFIG_H

#define K_PROFILE_TINY   1u
#define K_PROFILE_SMALL  2u
#define K_PROFILE_MEDIUM 3u
#define K_PROFILE_NORMAL 4u

#ifndef K_PROFILE
#define K_PROFILE K_PROFILE_NORMAL
#endif

#if K_PROFILE == K_PROFILE_TINY
/* fits small fpga bsram (~40-50 kb, e.g. tang nano 9k) */
#define KCFG_PROFILE_NAME      "tiny"
#define KCFG_RAM_BUDGET_BYTES  (48ULL * 1024ULL)
#define KCFG_KLOG_CAP          512u
#define KCFG_SLAB_POOLS        2u
#define KCFG_SLAB_SLOTS        8u
#define KCFG_VFS_MAX_NODES     8u
#define KCFG_VFS_NODE_DATA     128u
#define KCFG_TIMER_MAX         8u
#define KCFG_GPIO_MAX          4u
#define KCFG_SPI_MAX           2u
#define KCFG_I2C_MAX           2u
#define KCFG_PWM_MAX           2u
#define KCFG_ENABLE_NVME       0
#define KCFG_ENABLE_AHCI       0
#define KCFG_ENABLE_ACPI       0
#define KCFG_ENABLE_VIRTIO     0
#elif K_PROFILE == K_PROFILE_SMALL
/* 1-4 mb embedded / small-ram footprint */
#define KCFG_PROFILE_NAME      "small"
#define KCFG_RAM_BUDGET_BYTES  (4ULL * 1024ULL * 1024ULL)
#define KCFG_KLOG_CAP          4096u
#define KCFG_SLAB_POOLS        4u
#define KCFG_SLAB_SLOTS        32u
#define KCFG_VFS_MAX_NODES     32u
#define KCFG_VFS_NODE_DATA     512u
#define KCFG_TIMER_MAX         32u
#define KCFG_GPIO_MAX          8u
#define KCFG_SPI_MAX           4u
#define KCFG_I2C_MAX           4u
#define KCFG_PWM_MAX           4u
#define KCFG_ENABLE_NVME       1
#define KCFG_ENABLE_AHCI       1
#define KCFG_ENABLE_ACPI       1
#define KCFG_ENABLE_VIRTIO     1
#elif K_PROFILE == K_PROFILE_MEDIUM
/* up to 300 mb workstation / vm footprint */
#define KCFG_PROFILE_NAME      "medium"
#define KCFG_RAM_BUDGET_BYTES  (300ULL * 1024ULL * 1024ULL)
#define KCFG_KLOG_CAP          16384u
#define KCFG_SLAB_POOLS        6u
#define KCFG_SLAB_SLOTS        64u
#define KCFG_VFS_MAX_NODES     128u
#define KCFG_VFS_NODE_DATA     2048u
#define KCFG_TIMER_MAX         128u
#define KCFG_GPIO_MAX          16u
#define KCFG_SPI_MAX           8u
#define KCFG_I2C_MAX           8u
#define KCFG_PWM_MAX           8u
#define KCFG_ENABLE_NVME       1
#define KCFG_ENABLE_AHCI       1
#define KCFG_ENABLE_ACPI       1
#define KCFG_ENABLE_VIRTIO     1
#else
/* normal: unrestricted ram and full subsystem capacity */
#define KCFG_PROFILE_NAME      "normal"
#define KCFG_RAM_BUDGET_BYTES  0ULL
#define KCFG_KLOG_CAP          65536u
#define KCFG_SLAB_POOLS        6u
#define KCFG_SLAB_SLOTS        128u
#define KCFG_VFS_MAX_NODES     256u
#define KCFG_VFS_NODE_DATA     4096u
#define KCFG_TIMER_MAX         256u
#define KCFG_GPIO_MAX          32u
#define KCFG_SPI_MAX           16u
#define KCFG_I2C_MAX           16u
#define KCFG_PWM_MAX           16u
#define KCFG_ENABLE_NVME       1
#define KCFG_ENABLE_AHCI       1
#define KCFG_ENABLE_ACPI       1
#define KCFG_ENABLE_VIRTIO     1
#endif

#endif
