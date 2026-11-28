// NOTE: Assume Max Depth
typedef struct {
    byte3 position;
    float damage;
    float3 hit;         // where it hit, in the world (its cracks start there), with its side's normal
    float3 normal;      // zero: no place, its cracks start on its top's middle
} BlockDamageUpdate;

zoxc_queue(BlockDamageQueue, BlockDamageUpdate, 1);
zoxc_queue_remove(BlockDamageQueue, BlockDamageUpdate);