// Buffers
// a fake id that's never 0: uploads skip a mesh whose buffers are 0, so headless meshes never finished (MeshDirty
//  stayed, lod swaps waited forever); nothing is drawn, the cpu side runs as it does with a gpu
uint zox_gpu_headless_buffers = 0;
uint zox_gpu_create_buffer() { return ++zox_gpu_headless_buffers; }
void zox_gpu_bind_buffer_element(uint v) { }
void zox_gpu_bind_buffer_array(uint v) { }
void zox_gpu_set_buffer_element(const void* ptr, uint length) { }
void zox_gpu_set_buffer_array(const void* ptr, uint length) { }
void zox_gpu_dispose_buffer(uint id) { }
static inline void zox_gpu_set_sub_buffer_float3(uint length, const void* ptr) { }
static inline void zox_gpu_set_sub_buffer_color(uint length, const void* ptr) { }


static inline void opengl_enable_vertex_buffer(uint shader_index, uint vertex_buffer) { }
static inline void opengl_enable_uv_buffer(uint shader_index, uint uv_buffer) { }
static inline void opengl_enable_color_buffer(uint shader_index, uint color_buffer) { }
static inline void zox_gpu_array_buffer_byte(uint shader_index, uint buffer) { }
static inline void zox_gpu_array_buffer_byte4(uint shader_index, uint buffer) { }
static inline void zox_gpu_array_buffer_float3_stride(guint shader_index, guint buffer, int stride) { (void) shader_index; (void) buffer; (void) stride; }

static inline void zox_gpu_array_buffer(uint link, int length, byte byte_size, void* ptr) { }
static inline void zox_gpu_element_buffer(uint link, int length, byte byte_size, void* ptr) { }
static inline void zox_gpu_set_sub_buffer_bytes(uint bytes, const void* ptr) { }
