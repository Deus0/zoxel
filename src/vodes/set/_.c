// block health (vodes3: a damaged block's health, its regen and its cracks)
byte block_crack_frames = 10;           // its cracks' stages, its health picks one, the last black as it breaks (models: vox_crack_system)
float block_crack_frame_rate = 16;      // frames a second its cracks grow or heal by
float block_health_regen = 2.5f;        // its health regen stat (health a second: times regen_rate), slow: a block heals over a while
// setting "Vox Cracks" (video): a hit block's cracks a vox of its model in its place (on), or a see through textured cube
//  over it (off, the low option: flat, no remesh); cracks already there keep their kind
byte block_vox_cracks = 1;
