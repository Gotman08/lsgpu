#ifndef LSGPU_NVIDIA_TYPE_H
#define LSGPU_NVIDIA_TYPE_H

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "lsgpu_type.h"

/* Device type: always "GPU" for NVIDIA (kept as first field, see lsgpu.h offsets). */
static inline const char* lsgpu_nv_device_type(uint32_t id) {
    static const char* device_types[] = { "CPU", "GPU" };
    return (id < 2) ? device_types[id] : "-";
}
typedef u32 device_type_t;
LSGPU_HELPER_API void print_device_type_t(FILE* fp, u32 v)    { fprintf(fp, "%s", lsgpu_nv_device_type(v)); }
LSGPU_HELPER_API void tojson_device_type_t(FILE* fp, u32 v)   { fprintf(fp, "\"%s\"", lsgpu_nv_device_type(v)); }
LSGPU_HELPER_API int  write_device_type_t(FILE *fp, u32* v)   { return write_u32(fp, v); }
LSGPU_HELPER_API void read_device_type_t(uint8_t **buf, u32* v) { read_u32(buf, v); }

/* Boolean attribute. */
typedef u32 bool_t;
LSGPU_HELPER_API void print_bool_t(FILE* fp, u32 v)    { fprintf(fp, "%s", v ? "Yes" : "No"); }
LSGPU_HELPER_API void tojson_bool_t(FILE* fp, u32 v)   { fprintf(fp, "%s", v ? "true" : "false"); }
LSGPU_HELPER_API int  write_bool_t(FILE *fp, u32* v)   { return write_u32(fp, v); }
LSGPU_HELPER_API void read_bool_t(uint8_t **buf, u32* v) { read_u32(buf, v); }

/* Size in bytes printed with a human readable unit. */
typedef u32 bytes_t;
static inline void lsgpu_nv_fmt_bytes(char* out, size_t n, uint32_t v) {
    if (v >= (1u << 20) && v % (1u << 20) == 0) snprintf(out, n, "%u (%u MiB)", v, v >> 20);
    else if (v >= 1024 && v % 1024 == 0)        snprintf(out, n, "%u (%u KiB)", v, v >> 10);
    else                                        snprintf(out, n, "%u", v);
}
LSGPU_HELPER_API void print_bytes_t(FILE* fp, u32 v)  { char s[64]; lsgpu_nv_fmt_bytes(s, sizeof(s), v); fprintf(fp, "%s B", s); }
LSGPU_HELPER_API void tojson_bytes_t(FILE* fp, u32 v) { fprintf(fp, "%u", v); }
LSGPU_HELPER_API int  write_bytes_t(FILE *fp, u32* v) { return write_u32(fp, v); }
LSGPU_HELPER_API void read_bytes_t(uint8_t **buf, u32* v) { read_u32(buf, v); }

/* Memory size in MiB (global memory exceeds 32 bits in bytes). */
typedef u32 mib_t;
LSGPU_HELPER_API void print_mib_t(FILE* fp, u32 v)  { fprintf(fp, "%u MiB (%.2f GiB)", v, v / 1024.0); }
LSGPU_HELPER_API void tojson_mib_t(FILE* fp, u32 v) { fprintf(fp, "%u", v); }
LSGPU_HELPER_API int  write_mib_t(FILE *fp, u32* v) { return write_u32(fp, v); }
LSGPU_HELPER_API void read_mib_t(uint8_t **buf, u32* v) { read_u32(buf, v); }

/* CUDA driver version encoded as 1000*major + 10*minor. */
typedef u32 cuda_version_t;
LSGPU_HELPER_API void print_cuda_version_t(FILE* fp, u32 v)  { fprintf(fp, "%u.%u", v / 1000, (v % 1000) / 10); }
LSGPU_HELPER_API void tojson_cuda_version_t(FILE* fp, u32 v) { fprintf(fp, "\"%u.%u\"", v / 1000, (v % 1000) / 10); }
LSGPU_HELPER_API int  write_cuda_version_t(FILE *fp, u32* v) { return write_u32(fp, v); }
LSGPU_HELPER_API void read_cuda_version_t(uint8_t **buf, u32* v) { read_u32(buf, v); }

#endif // LSGPU_NVIDIA_TYPE_H
