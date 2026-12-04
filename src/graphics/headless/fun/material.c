// Materials

static inline void zox_dispose_material(uint value) { }

static inline gint zox_gpu_get_material_property(uint id, const char* name) { return 0; }
static inline gint zox_gpu_get_material_attribute(uint id, const char* name) { return 0; }
static inline gint zox_gpu_get_material_uniform(uint id, const char* name) { return 0; }

static inline void zox_gpu_material(uint material) { }
static inline void zox_disable_material() { }
static inline void zox_gpu_reset_mesh() { }

static inline guint2 spawn_gpu_mesh_buffers() { return (guint2) { zox_gpu_create_buffer(), zox_gpu_create_buffer() }; }
