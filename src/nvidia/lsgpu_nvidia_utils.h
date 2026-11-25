#ifndef LSGPU_NVIDIA_UTILS_H
#define LSGPU_NVIDIA_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "lsgpu_type.h"
#include "nvidia/lsgpu_nvidia_type.h"

/*
 * NVIDIA device description. 'device_type' and 'node' must stay the first two
 * u32 fields (see LSGPU_TYPE_OFFSET / LSGPU_NODE_ID_OFFSET in lsgpu.h).
 * 'node' is the CUDA device ordinal as seen by the profiled process
 * (CUDA_VISIBLE_DEVICES applies).
 */
#define FOR_EACH_FIELD(macro) \
macro("",                      "Device Type",                     device_type_t,  device_type) \
macro("  ",                    "Node",                            u32,            node) \
macro("  ",                    "Name",                            str64,          name) \
macro("  ",                    "UUID",                            str64,          uuid) \
macro("  ",                    "PCI Bus ID",                      str21,          pci_bus_id) \
macro("  ",                    "Host NUMA Node",                  u32,            numa_node) \
macro("",                      "Architecture",                    str64,          arch) \
macro("  ",                    "Compute Capability",              str21,          compute_capability) \
macro("  ",                    "CUDA Driver Version",             cuda_version_t, driver_version) \
macro("Memory:\n  ",           "Global Memory",                   mib_t,          global_mem_mib) \
macro("  ",                    "L2 Cache Size",                   bytes_t,        l2_cache_size) \
macro("  ",                    "Memory Bus Width (bits)",         u32,            mem_bus_width) \
macro("  ",                    "Max Mem Clock (MHz)",             u32,            max_mem_clock) \
macro("  ",                    "Shared Memory per Block",         bytes_t,        smem_per_block) \
macro("  ",                    "Shared Memory per Block Opt-in",  bytes_t,        smem_per_block_optin) \
macro("  ",                    "Shared Memory per SM",            bytes_t,        smem_per_sm) \
macro("  ",                    "Constant Memory",                 bytes_t,        const_mem) \
macro("  ",                    "Managed Memory",                  bool_t,         managed_memory) \
macro("  ",                    "Unified Addressing",              bool_t,         unified_addressing) \
macro("  ",                    "ECC Enabled",                     bool_t,         ecc_enabled) \
macro("Execution Model:\n  ",  "Warp Size",                       u32,            warp_size) \
macro("  ",                    "Max Threads per Block",           u32,            max_threads_per_block) \
macro("  ",                    "Max Block Dim",                   u32_xyz_t,      max_block_dim) \
macro("  ",                    "Max Grid Dim",                    u32_xyz_t,      max_grid_dim) \
macro("  ",                    "Registers per Block",             u32,            regs_per_block) \
macro("  ",                    "Registers per SM",                u32,            regs_per_sm) \
macro("  ",                    "Max Threads per SM",              u32,            max_threads_per_sm) \
macro("  ",                    "Max Blocks per SM",               u32,            max_blocks_per_sm) \
macro("  ",                    "Cooperative Launch",              bool_t,         cooperative_launch) \
macro("  ",                    "Concurrent Kernels",              bool_t,         concurrent_kernels) \
macro("Topology:\n  ",         "SM Count",                        u32,            sm_count) \
macro("  ",                    "Async Copy Engines",              u32,            async_engines) \
macro("  ",                    "Integrated",                      bool_t,         integrated) \
macro("  ",                    "Multi GPU Board",                 bool_t,         multi_gpu_board) \
macro("",                      "Max Clock Freq. (MHz)",           u32,            max_clock_freq)

struct lsgpu_gpu_data_s {
    #define SET_FIELD(_1, _2, type, name) type name;
    FOR_EACH_FIELD(SET_FIELD)
    #undef SET_FIELD
};

#endif // LSGPU_NVIDIA_UTILS_H
