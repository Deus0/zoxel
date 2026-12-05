static inline byte zox_gpu_compute_supported(void) { return 0; }
static inline guint zox_gpu_compute_program(const char* source) { (void) source; return 0; }
static inline void zox_gpu_dispose_program(guint program) { (void) program; }
static inline guint zox_gpu_storage_buffer(size_t size, const void* data) { (void) size; (void) data; return 0; }
static inline guint zox_gpu_storage_buffer_read(size_t size, const void* data) { (void) size; (void) data; return 0; }
static inline void zox_gpu_storage_upload(guint buffer, size_t size, const void* data) { (void) buffer; (void) size; (void) data; }
static inline void zox_gpu_storage_write(guint buffer, size_t offset, size_t size, const void* data) { (void) buffer; (void) offset; (void) size; (void) data; }
static inline byte zox_gpu_storage_read(guint buffer, size_t offset, size_t size, void* out) { (void) buffer; (void) offset; (void) size; (void) out; return 0; }
static inline void zox_gpu_storage_bind(guint binding, guint buffer) { (void) binding; (void) buffer; }
static inline void zox_gpu_compute_use(guint program) { (void) program; }
static inline void zox_gpu_compute_uniform_int(guint program, const char* name, int value) { (void) program; (void) name; (void) value; }
static inline void zox_gpu_compute_uniform_uint(guint program, const char* name, uint value) { (void) program; (void) name; (void) value; }
static inline void zox_gpu_compute_uniform_uint_array(guint program, const char* name, const uint* values, int count) { (void) program; (void) name; (void) values; (void) count; }
static inline void zox_gpu_compute_uniform_float2_array(guint program, const char* name, const float2* values, int count) { (void) program; (void) name; (void) values; (void) count; }
static inline void zox_gpu_compute_dispatch(uint groups_x, uint groups_y, uint groups_z) { (void) groups_x; (void) groups_y; (void) groups_z; }
static inline void zox_gpu_finish(void) { }
static inline ulong zox_gpu_fence(void) { return 0; }
static inline byte zox_gpu_fence_done(ulong fence) { (void) fence; return 1; }
static inline void zox_gpu_fence_dispose(ulong fence) { (void) fence; }
static inline guint zox_gpu_draw_program(const char* vertex_source, const char* fragment_source) { (void) vertex_source; (void) fragment_source; return 0; }
static inline guint zox_gpu_storage_mesh_vao(guint vertices, guint indices, guint location, guint extra, guint extra_location, guint uvs, guint uvs_location, byte extra2) {
    (void) vertices; (void) indices; (void) location; (void) extra; (void) extra_location; (void) uvs; (void) uvs_location; (void) extra2;
    return 0;
}
static inline void zox_gpu_dispose_vao(guint vao) { (void) vao; }
static inline void zox_gpu_draw_indirect(guint vao, guint command, uint direct_count) { (void) vao; (void) command; (void) direct_count; }
static inline void zox_gpu_program_float4x4(guint program, const char* name, float4x4 value) { (void) program; (void) name; (void) value; }
static inline void zox_gpu_program_int(guint program, const char* name, int value) { (void) program; (void) name; (void) value; }
static inline void zox_gpu_program_float4(guint program, const char* name, float4 value) { (void) program; (void) name; (void) value; }
static inline void zox_gpu_program_float4_array(guint program, const char* name, const float4* values, int count) { (void) program; (void) name; (void) values; (void) count; }
