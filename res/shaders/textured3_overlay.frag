// a see through texture over a surface (a block's textured cracks): blended, drawn just in front of what it's over
uniform float brightness;
uniform float alpha;
uniform sampler2D zexture;
in vec3 vertex_color_frag;
in vec2 uv;
out vec4 frag_color;

void main() {
    vec4 texture_color = texture(zexture, uv);
    if (texture_color.a <= 0.0) {
        discard;
    }
    frag_color = vec4(zox_fog(texture_color.xyz * vertex_color_frag * brightness), texture_color.a * alpha);
    gl_FragDepth = gl_FragCoord.z - 0.0001;
}
