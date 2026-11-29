// a vox lit as the block it stands in for would be (a cracked block's vox): each face blends its 4 corner lights, the
//  terrain's smooth lights for that block's face (lights3 build_smooth.c), so it matches the terrain round it
//  - its face from the screen's derivatives (as colored3D_lit), its place on it from the block's centre and size
//  - a face's corners along its two axes (left right: y z, down up: x z, back front: x y): x --, y -+, z ++, w +-
in vec4 vertex_color_frag;
in vec3 world_position;
const float GLOW = 3.0;   // a vertex's glow (its colour's alpha, doc/plans/hdr.md): up to this much past white
uniform float alpha;
uniform vec4 cube;              // the block: its centre (xyz) and size (w)
uniform vec4 sky_lights[6];     // each face's corners' sky light, 0 to 1 (direction_*: left right down up back front)
uniform vec4 block_lights[6];   // and blocks' light (glow stones, lamps)
#ifdef zox_outlines
layout(location=0) out vec4 frag_color;
layout(location=1) out uvec2 frag_mask;
uniform float outline;
#else
out vec4 frag_color;
#endif

// a face's corners blended at uv (0 to 1 along its axes)
float face_light(vec4 corners, vec2 uv) {
    return mix(mix(corners.x, corners.w, uv.x), mix(corners.y, corners.z, uv.x), uv.y);
}

void main() {
    vec3 normal = cross(dFdx(world_position), dFdy(world_position));
    if (dot(normal, camera_position.xyz - world_position) < 0.0) {
        normal = -normal;
    }
    vec3 p = clamp((world_position - cube.xyz) / cube.w + 0.5, 0.0, 1.0);
    vec3 a = abs(normal);
    int face;
    vec2 uv;
    if (a.x >= a.y && a.x >= a.z) {
        face = normal.x < 0.0 ? 0 : 1;
        uv = p.yz;
    } else if (a.y >= a.z) {
        face = normal.y < 0.0 ? 2 : 3;
        uv = p.xz;
    } else {
        face = normal.z < 0.0 ? 4 : 5;
        uv = p.xy;
    }
    float sky = face_light(sky_lights[face], uv);
    float block = face_light(block_lights[face], uv);
    float glow = vertex_color_frag.a;
    vec3 color = vertex_color_frag.rgb * (1.0 + glow * GLOW) * zox_lit(sky, block, glow);
    frag_color = vec4(zox_fog(color), alpha);
#ifdef zox_outlines
    frag_mask = uvec2(uint(outline * 255.0 + 0.5), floatBitsToUint(gl_FragCoord.z));
#endif
}
