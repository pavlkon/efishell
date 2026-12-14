// SPDX-License-Identifier: GPL-2.0-only
#ifndef KERNEL_FEATURES_H
#define KERNEL_FEATURES_H

#define K_CPU_XSAVE 1u
#define K_CPU_AVX 2u
#define K_CPU_AVX2 4u
#define K_CPU_INVARIANT_TSC 8u
#define K_CPU_HWP 16u
#define K_CPU_AMD_PSTATE 32u
#define K_CPU_THERMAL 64u
#define K_CPU_APERF 128u
typedef struct {
    char vendor[16], brand[48];
    UINT32 family, model, stepping, features, xstate_bytes, cpu;
    UINT64 xstate_mask;
} k_cpu_features;
UINT16 k_architecture(void);
int k_cpu_features_get(k_cpu_features *);
int k_cpu_vector_test(void); /* Preserves caller state; checks vector state across yields. */

typedef struct {
    UINT64 committed_bytes, live_bytes, allocations, errors;
} k_heap_info;
UINT64 k_pmm_alloc_aligned(UINT32 pages, UINT32 alignment_pages, UINT64 maximum);
void *k_heap_alloc(UINT64 bytes, UINT32 alignment);
int k_heap_free(void *);
int k_heap_get(k_heap_info *);
#define K_VM_LAZY 1u
#define K_VM_HUGE 2u
int k_as_alloc_ex(k_address_space *, UINT64 bytes, UINT64 alignment, UINT32 rwx, UINT32 options,
                  UINT64 *base);
int k_as_mapping_size(k_address_space *, UINT64 address, UINT64 *bytes);

typedef struct {
    UINT32 cpu, features, current_level, minimum_level, maximum_level, preference;
    INT32 temperature_millic;
    UINT32 throttled;
    UINT64 actual_cycles, reference_cycles;
} k_power_info;
int k_power_get(k_power_info *); /* Snapshot of the calling CPU. */
int k_power_set(UINT32 minimum, UINT32 maximum, UINT32 preference);
int k_tickless_set(BOOLEAN enabled);
BOOLEAN k_tickless_enabled(void);
#define K_PERF_CYCLES 1u
#define K_PERF_INSTRUCTIONS 2u
typedef struct {
    UINT32 cpu, active, width, reserved;
    UINT64 cycles, instructions;
} k_perf_info;
int k_perf_start(void);
int k_perf_read(k_perf_info *);
int k_perf_stop(void);

#define K_AUDIO_PLAYBACK 1u
#define K_AUDIO_CAPTURE 2u
#define K_AUDIO_DIGITAL 4u
typedef struct {
    UINT32 id, capabilities, codec, pin, converter, rate, channels, bits;
    UINT16 vendor, device;
    INT32 error;
    char driver[24];
} k_audio_info;
int k_audio_init(void);
int k_usb_storage_init(void);
int k_usb_rescan(void);
UINT32 k_audio_count(void);
int k_audio_get(UINT32, k_audio_info *);
int k_audio_transfer(UINT32, UINT32 direction, void *pcm, UINT32 bytes, UINT32 timeout_ms);

#define K_AUDIO_SINK_DIGITAL 1u
#define K_AUDIO_SINK_PRESENT 2u
#define K_AUDIO_SINK_ELD 4u
#define K_AUDIO_SINK_PCM48 8u
typedef struct {
    UINT32 pin, flags, connection, channels, rates, sample_bits;
    char name[32];
} k_audio_sink;
int k_audio_eld_decode(const void *, UINT32, k_audio_sink *);
int k_audio_output_get(UINT32 device, UINT32 index, k_audio_sink *);
int k_audio_select_output(UINT32 device, UINT32 pin);

#define K_DISPLAY_BOOT 1u
#define K_DISPLAY_MODESET 2u
#define K_DISPLAY_VGA 4u
typedef struct {
    UINT32 id, width, height, pitch, bits, capabilities;
    UINT64 framebuffer, bytes;
    UINT8 red_shift, green_shift, blue_shift, reserved;
    char driver[24];
} k_display_info;
int k_display_init(UINT64 framebuffer_bytes, UINT8 red, UINT8 green, UINT8 blue);
UINT32 k_display_count(void);
int k_display_get(UINT32, k_display_info *);
int k_display_mode(UINT32 id, UINT32 width, UINT32 height, UINT32 bits);
int k_display_write(UINT32 id, UINT32 x, UINT32 y, UINT32 width, UINT32 height, const UINT32 *argb,
                    UINT32 stride);
int k_display_restore(UINT32 id);


typedef struct {
    BOOLEAN ready, mmio;
    UINT64 base;
    UINT32 baud;
    UINT64 tx_bytes, rx_bytes;
    char driver[16];
} k_serial_info;
int k_serial_init(void);
int k_serial_init_mmio(UINT64 base, UINT32 stride);
void k_serial_putc(char c);
void k_serial_write(const char *s, UINT64 len);
int k_serial_getc(void);
int k_serial_info_get(k_serial_info *out);

typedef struct {
    UINT16 year;
    UINT8 month, day, hour, minute, second, reserved;
    UINT64 epoch;
    char driver[16];
} k_rtc_time;
int k_rtc_init(void);
int k_rtc_get(k_rtc_time *out);
UINT64 k_rtc_epoch(void);

int k_rng_init(void);
void k_rng_mix(const void *entropy, UINT64 bytes);
int k_rng_fill(void *buf, UINT64 bytes);
UINT64 k_rng_u64(void);
BOOLEAN k_rng_hw_backed(void);

typedef struct {
    BOOLEAN armed, hardware;
    UINT32 timeout_ms;
    UINT64 kicks, last_kick_ms;
    char driver[16];
} k_wdt_info;
int k_wdt_init(void);
int k_wdt_arm(UINT32 timeout_ms);
int k_wdt_kick(void);
int k_wdt_stop(void);
int k_wdt_status(k_wdt_info *out);

int k_fdt_validate(const void *dtb, UINT32 *total_size);
int k_fdt_find_prop(const void *dtb, const char *node_prefix, const char *prop_name,
                    const void **value, UINT32 *len);
int k_fdt_memory(const void *dtb, UINT64 *base_out, UINT64 *size_out);

#define K_VIRTIO_MAX 16u
#define K_VIRTIO_NET 1u
#define K_VIRTIO_BLK 2u
#define K_VIRTIO_CONSOLE 3u
#define K_VIRTIO_RNG 4u
#define K_VIRTIO_GPU 16u
#define K_VIRTIO_INPUT 18u
typedef struct {
    UINT32 id, device_type;
    UINT16 pci_bdf, pci_device, io_base, reserved;
    UINT64 mmio_base;
    BOOLEAN modern, active;
    char driver[20];
} k_virtio_info;
int k_virtio_init(void);
int k_virtio_probe_mmio(UINT64 base);
UINT32 k_virtio_count(void);
int k_virtio_get(UINT32 index, k_virtio_info *out);

#define K_LOG_DBG 0u
#define K_LOG_INF 1u
#define K_LOG_WRN 2u
#define K_LOG_ERR 3u
typedef struct {
    UINT64 capacity, used, total_written, dropped;
} k_log_info;
int k_log_write(UINT32 level, const char *msg);
int k_log_read(UINT64 offset, char *out, UINT64 cap, UINT64 *read_out);
int k_log_stats(k_log_info *out);

int k_pipe_create(UINT32 *id_out);
int k_pipe_write(UINT32 id, const void *src, UINT32 len, UINT32 *written_out);
int k_pipe_read(UINT32 id, void *dst, UINT32 cap, UINT32 *read_out);
int k_pipe_close(UINT32 id);

typedef struct {
    UINT32 id, refs;
    UINT64 phys, bytes;
    char name[32];
} k_shm_desc;
int k_shm_create(const char *name, UINT32 pages, UINT32 *id_out);
int k_shm_info(UINT32 id, k_shm_desc *out);
int k_shm_destroy(UINT32 id);

const k_arch_desc *k_arch_current(void);


typedef struct {
    UINT32 id, version;
    UINT16 pci_bdf, vendor, device, mqes;
    UINT8 dstrd, reserved;
    UINT64 mmio_base;
    BOOLEAN ready;
    char driver[16];
} k_nvme_info;
int k_nvme_init(void);
UINT32 k_nvme_count(void);
int k_nvme_get(UINT32 index, k_nvme_info *out);

typedef struct {
    UINT32 id, version, ports_implemented, max_ports, active_ports;
    UINT16 pci_bdf, vendor, device, reserved;
    UINT64 abar;
    char driver[16];
} k_ahci_info;
int k_ahci_init(void);
UINT32 k_ahci_count(void);
int k_ahci_get(UINT32 index, k_ahci_info *out);

int k_acpi_init_rsdp(const void *rsdp_ptr);
const void *k_acpi_find(const char sig[4], UINT32 *len_out);
UINT32 k_acpi_table_count(void);

int k_gpio_register(UINT64 mmio_base, UINT32 pins, UINT32 *bank_out);
int k_gpio_dir(UINT32 bank, UINT32 pin, BOOLEAN output);
int k_gpio_write(UINT32 bank, UINT32 pin, BOOLEAN high);
int k_gpio_read(UINT32 bank, UINT32 pin, BOOLEAN *val_out);

int k_spi_register(UINT64 mmio_base, UINT32 hz, UINT8 mode, UINT32 *bus_out);
int k_spi_xfer(UINT32 bus, UINT8 cs, const UINT8 *tx, UINT8 *rx, UINT32 len);

int k_i2c_register(UINT64 mmio_base, UINT32 khz, UINT32 *bus_out);
int k_i2c_xfer(UINT32 bus, UINT8 addr7, const UINT8 *tx, UINT32 tx_len, UINT8 *rx, UINT32 rx_len);

int k_pwm_register(UINT64 mmio_base, UINT32 *ch_out);
int k_pwm_config(UINT32 ch, UINT32 period_ns, UINT32 duty_ns, BOOLEAN enable);

typedef struct {
    UINT32 pools, slots_per_pool;
    UINT64 allocs, frees, live_bytes, arena_bytes;
} k_slab_info;
void *k_slab_alloc(UINT32 bytes);
int k_slab_free(void *ptr);
int k_slab_info_get(k_slab_info *out);

#define K_RAMFS_FILE 1u
#define K_RAMFS_DEV  2u
typedef struct {
    UINT32 type, size, capacity;
} k_ramfs_stat_info;
int k_ramfs_init(void);
int k_ramfs_create(const char *path, UINT32 type);
int k_ramfs_write(const char *path, const void *src, UINT32 len);
int k_ramfs_read(const char *path, void *dst, UINT32 cap, UINT32 *read_out);
int k_ramfs_stat(const char *path, k_ramfs_stat_info *out);
UINT32 k_ramfs_node_count(void);

typedef void (*k_timer_cb)(void *ctx);
int k_tw_add(UINT64 delay_ticks, UINT64 period_ticks, k_timer_cb cb, void *ctx, UINT32 *id_out);
int k_tw_cancel(UINT32 id);
void k_tw_tick(UINT64 delta);
UINT64 k_tw_fired_count(void);

typedef struct {
    UINT16 version_major, version_minor, architecture, flags;
    UINT32 region_count, reloc_count, import_count, export_count, entry_region;
    UINT64 entry_offset, total_memsz;
} k_rief_info;
int k_rief_inspect(const void *image, UINT64 size, k_rief_info *out);

typedef struct {
    UINT32 profile_id, klog_cap, vfs_max_nodes, slab_pools, slab_slots, timer_max;
    UINT64 ram_budget_bytes;
    char name[16];
} k_profile_info;
int k_profile_info_get(k_profile_info *out);

#endif
