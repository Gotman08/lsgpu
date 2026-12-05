/**
 * @file lsgpu_nvidia_query.c
 * @brief NVIDIA GPU enumeration for lsgpu.
 *
 * The CUDA driver API (libcuda.so.1) is loaded at run time with dlopen, so
 * lsgpu has no link-time dependency on the CUDA toolkit and works with any
 * driver / any GPU generation (Kepler to Blackwell). Device attributes are
 * queried with their stable numeric CUdevice_attribute values (part of the
 * driver ABI) so that building against an old or a new cuda.h does not matter.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>

#include "lsgpu.h"
#include "lsgpu_type.h"
#include "nvidia/lsgpu_nvidia_type.h"
#include "nvidia/lsgpu_nvidia_utils.h"

typedef int lsgpu_cu_result_t;
typedef int lsgpu_cu_device_t;
typedef struct { char bytes[16]; } lsgpu_cu_uuid_t;

typedef lsgpu_cu_result_t (*cuInit_t)(unsigned int);
typedef lsgpu_cu_result_t (*cuDriverGetVersion_t)(int*);
typedef lsgpu_cu_result_t (*cuDeviceGetCount_t)(int*);
typedef lsgpu_cu_result_t (*cuDeviceGet_t)(lsgpu_cu_device_t*, int);
typedef lsgpu_cu_result_t (*cuDeviceGetName_t)(char*, int, lsgpu_cu_device_t);
typedef lsgpu_cu_result_t (*cuDeviceTotalMem_t)(size_t*, lsgpu_cu_device_t);
typedef lsgpu_cu_result_t (*cuDeviceGetAttribute_t)(int*, int, lsgpu_cu_device_t);
typedef lsgpu_cu_result_t (*cuDeviceGetUuid_t)(lsgpu_cu_uuid_t*, lsgpu_cu_device_t);
typedef lsgpu_cu_result_t (*cuDeviceGetPCIBusId_t)(char*, int, lsgpu_cu_device_t);

static struct {
    void* handle;
    cuInit_t               cuInit;
    cuDriverGetVersion_t   cuDriverGetVersion;
    cuDeviceGetCount_t     cuDeviceGetCount;
    cuDeviceGet_t          cuDeviceGet;
    cuDeviceGetName_t      cuDeviceGetName;
    cuDeviceTotalMem_t     cuDeviceTotalMem;
    cuDeviceGetAttribute_t cuDeviceGetAttribute;
    cuDeviceGetUuid_t      cuDeviceGetUuid;
    cuDeviceGetPCIBusId_t  cuDeviceGetPCIBusId;
    int initialized;
} cu = {0};

/* CUdevice_attribute values (stable driver ABI). */
enum {
    A_MAX_THREADS_PER_BLOCK          = 1,
    A_MAX_BLOCK_DIM_X                = 2,
    A_MAX_BLOCK_DIM_Y                = 3,
    A_MAX_BLOCK_DIM_Z                = 4,
    A_MAX_GRID_DIM_X                 = 5,
    A_MAX_GRID_DIM_Y                 = 6,
    A_MAX_GRID_DIM_Z                 = 7,
    A_MAX_SHARED_MEMORY_PER_BLOCK    = 8,
    A_TOTAL_CONSTANT_MEMORY          = 9,
    A_WARP_SIZE                      = 10,
    A_MAX_REGISTERS_PER_BLOCK        = 12,
    A_CLOCK_RATE                     = 13,
    A_MULTIPROCESSOR_COUNT           = 16,
    A_INTEGRATED                     = 18,
    A_CONCURRENT_KERNELS             = 31,
    A_ECC_ENABLED                    = 32,
    A_MEMORY_CLOCK_RATE              = 36,
    A_GLOBAL_MEMORY_BUS_WIDTH        = 37,
    A_L2_CACHE_SIZE                  = 38,
    A_MAX_THREADS_PER_MULTIPROCESSOR = 39,
    A_ASYNC_ENGINE_COUNT             = 40,
    A_UNIFIED_ADDRESSING             = 41,
    A_COMPUTE_CAPABILITY_MAJOR       = 75,
    A_COMPUTE_CAPABILITY_MINOR       = 76,
    A_MAX_SHARED_MEMORY_PER_SM       = 81,
    A_MAX_REGISTERS_PER_SM           = 82,
    A_MANAGED_MEMORY                 = 83,
    A_MULTI_GPU_BOARD                = 84,
    A_COOPERATIVE_LAUNCH             = 95,
    A_MAX_SHARED_MEMORY_PER_BLOCK_OPTIN = 97,
    A_MAX_BLOCKS_PER_MULTIPROCESSOR  = 106,
    A_HOST_NUMA_ID                   = 134,
};

static const char* lsgpu_nv_family(int major, int minor)
{
    switch (major) {
        case 1:  return "Tesla";
        case 2:  return "Fermi";
        case 3:  return "Kepler";
        case 5:  return "Maxwell";
        case 6:  return "Pascal";
        case 7:  return (minor >= 5) ? "Turing" : "Volta";
        case 8:  return (minor == 9) ? "Ada Lovelace" : "Ampere";
        case 9:  return "Hopper";
        case 10: case 11: case 12: return "Blackwell";
        default: return "Unknown";
    }
}

static int attr(lsgpu_cu_device_t dev, int a)
{
    int v = 0;
    if (cu.cuDeviceGetAttribute(&v, a, dev) != 0) return 0;
    return v;
}

#define LOAD(sym, alt) do {                                             \
        cu.sym = (sym##_t)dlsym(cu.handle, alt);                        \
        if (!cu.sym) cu.sym = (sym##_t)dlsym(cu.handle, #sym);          \
    } while (0)

int lsgpu_query_init()
{
    if (cu.initialized) return 0;
    cu.handle = dlopen("libcuda.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!cu.handle) cu.handle = dlopen("libcuda.so", RTLD_NOW | RTLD_GLOBAL);
    if (!cu.handle) {
        fprintf(stderr, "[lsgpu] cannot load the CUDA driver (libcuda.so.1): %s\n", dlerror());
        return -1;
    }
    LOAD(cuInit,               "cuInit");
    LOAD(cuDriverGetVersion,   "cuDriverGetVersion");
    LOAD(cuDeviceGetCount,     "cuDeviceGetCount");
    LOAD(cuDeviceGet,          "cuDeviceGet");
    LOAD(cuDeviceGetName,      "cuDeviceGetName");
    LOAD(cuDeviceTotalMem,     "cuDeviceTotalMem_v2");
    LOAD(cuDeviceGetAttribute, "cuDeviceGetAttribute");
    LOAD(cuDeviceGetUuid,      "cuDeviceGetUuid_v2");
    LOAD(cuDeviceGetPCIBusId,  "cuDeviceGetPCIBusId");

    if (!cu.cuInit || !cu.cuDeviceGetCount || !cu.cuDeviceGet || !cu.cuDeviceGetAttribute) {
        fprintf(stderr, "[lsgpu] incomplete CUDA driver API\n");
        return -1;
    }
    int r = cu.cuInit(0);
    if (r != 0) {
        /* No GPU (or no permission): an empty list is reported. */
        fprintf(stderr, "[lsgpu] cuInit failed (CUresult %d), no NVIDIA GPU will be reported\n", r);
    }
    cu.initialized = 1;
    return 0;
}

int lsgpu_query_fini()
{
    /* The driver handle is kept: the profiled application uses it too. */
    return 0;
}

static void fill_device(struct lsgpu_gpu_data_s* g, int ordinal, lsgpu_cu_device_t dev)
{
    memset(g, 0, sizeof(*g));
    g->device_type = 1;
    g->node = (u32)ordinal;

    if (cu.cuDeviceGetName) cu.cuDeviceGetName(g->name, (int)sizeof(g->name), dev);
    g->name[sizeof(g->name) - 1] = '\0';

    if (cu.cuDeviceGetUuid) {
        lsgpu_cu_uuid_t u;
        if (cu.cuDeviceGetUuid(&u, dev) == 0) {
            const unsigned char* b = (const unsigned char*)u.bytes;
            snprintf(g->uuid, sizeof(g->uuid),
                     "GPU-%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
                     b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7],
                     b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
        }
    }
    if (cu.cuDeviceGetPCIBusId) cu.cuDeviceGetPCIBusId(g->pci_bus_id, (int)sizeof(g->pci_bus_id), dev);
    g->pci_bus_id[sizeof(g->pci_bus_id) - 1] = '\0';

    int numa = -1;
    if (cu.cuDeviceGetAttribute(&numa, A_HOST_NUMA_ID, dev) != 0) numa = -1;
    g->numa_node = (u32)numa;

    int major = attr(dev, A_COMPUTE_CAPABILITY_MAJOR);
    int minor = attr(dev, A_COMPUTE_CAPABILITY_MINOR);
    snprintf(g->arch, sizeof(g->arch), "sm_%d%d (%s)", major, minor, lsgpu_nv_family(major, minor));
    snprintf(g->compute_capability, sizeof(g->compute_capability), "%d.%d", major, minor);

    int drv = 0;
    if (cu.cuDriverGetVersion) cu.cuDriverGetVersion(&drv);
    g->driver_version = (u32)drv;

    size_t total = 0;
    if (cu.cuDeviceTotalMem) cu.cuDeviceTotalMem(&total, dev);
    g->global_mem_mib       = (u32)(total >> 20);
    g->l2_cache_size        = (u32)attr(dev, A_L2_CACHE_SIZE);
    g->mem_bus_width        = (u32)attr(dev, A_GLOBAL_MEMORY_BUS_WIDTH);
    g->max_mem_clock        = (u32)(attr(dev, A_MEMORY_CLOCK_RATE) / 1000);
    g->smem_per_block       = (u32)attr(dev, A_MAX_SHARED_MEMORY_PER_BLOCK);
    g->smem_per_block_optin = (u32)attr(dev, A_MAX_SHARED_MEMORY_PER_BLOCK_OPTIN);
    g->smem_per_sm          = (u32)attr(dev, A_MAX_SHARED_MEMORY_PER_SM);
    g->const_mem            = (u32)attr(dev, A_TOTAL_CONSTANT_MEMORY);
    g->managed_memory       = (u32)attr(dev, A_MANAGED_MEMORY);
    g->unified_addressing   = (u32)attr(dev, A_UNIFIED_ADDRESSING);
    g->ecc_enabled          = (u32)attr(dev, A_ECC_ENABLED);

    g->warp_size            = (u32)attr(dev, A_WARP_SIZE);
    g->max_threads_per_block= (u32)attr(dev, A_MAX_THREADS_PER_BLOCK);
    g->max_block_dim[0]     = (u32)attr(dev, A_MAX_BLOCK_DIM_X);
    g->max_block_dim[1]     = (u32)attr(dev, A_MAX_BLOCK_DIM_Y);
    g->max_block_dim[2]     = (u32)attr(dev, A_MAX_BLOCK_DIM_Z);
    g->max_grid_dim[0]      = (u32)attr(dev, A_MAX_GRID_DIM_X);
    g->max_grid_dim[1]      = (u32)attr(dev, A_MAX_GRID_DIM_Y);
    g->max_grid_dim[2]      = (u32)attr(dev, A_MAX_GRID_DIM_Z);
    g->regs_per_block       = (u32)attr(dev, A_MAX_REGISTERS_PER_BLOCK);
    g->regs_per_sm          = (u32)attr(dev, A_MAX_REGISTERS_PER_SM);
    g->max_threads_per_sm   = (u32)attr(dev, A_MAX_THREADS_PER_MULTIPROCESSOR);
    g->max_blocks_per_sm    = (u32)attr(dev, A_MAX_BLOCKS_PER_MULTIPROCESSOR);
    g->cooperative_launch   = (u32)attr(dev, A_COOPERATIVE_LAUNCH);
    g->concurrent_kernels   = (u32)attr(dev, A_CONCURRENT_KERNELS);

    g->sm_count             = (u32)attr(dev, A_MULTIPROCESSOR_COUNT);
    g->async_engines        = (u32)attr(dev, A_ASYNC_ENGINE_COUNT);
    g->integrated           = (u32)attr(dev, A_INTEGRATED);
    g->multi_gpu_board      = (u32)attr(dev, A_MULTI_GPU_BOARD);
    g->max_clock_freq       = (u32)(attr(dev, A_CLOCK_RATE) / 1000);
}

int lsgpu_query_gpus_data(lsgpu_gpu_list_t* gpu_list)
{
    gpu_list->count = 0;
    gpu_list->entries = NULL;
    if (!cu.initialized && lsgpu_query_init() != 0) return -1;

    int n = 0;
    if (cu.cuDeviceGetCount(&n) != 0 || n <= 0) {
        gpu_list->entries = (lsgpu_gpu_data_t*)calloc(1, sizeof(lsgpu_gpu_data_t));
        return gpu_list->entries ? 0 : -1;
    }

    gpu_list->entries = (lsgpu_gpu_data_t*)calloc((size_t)n, sizeof(lsgpu_gpu_data_t));
    if (!gpu_list->entries) return -1;

    for (int i = 0; i < n; i++) {
        lsgpu_cu_device_t dev;
        if (cu.cuDeviceGet(&dev, i) != 0) continue;
        struct lsgpu_gpu_data_s* g = NULL;
        lsgpu_create_gpu_data(&g);
        if (!g) {
            for (size_t k = 0; k < gpu_list->count; k++)
                lsgpu_destroy_gpu_data(gpu_list->entries[k]);
            free(gpu_list->entries);
            gpu_list->entries = NULL;
            gpu_list->count = 0;
            return -1;
        }
        fill_device(g, i, dev);
        gpu_list->entries[gpu_list->count++] = g;
    }
    return 0;
}
