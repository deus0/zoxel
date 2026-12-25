// a portal (src/portals): its view's picture, where this pixel is on it, so it lines up from anywhere; without one its
//  colour turning slowly. A rim of its colour round both
in vec2 place;
in highp vec3 view_point;
flat in highp vec2 view_across;
flat in highp vec4 view_plane;
uniform sampler2D view_texture;
uniform vec4 size;
uniform vec4 tint;
uniform float open;     // 1 shows its view
uniform float time;     // seconds, 0 to 2 pi
out vec4 frag_color;
#ifdef zox_outlines
// its view's outlines (doc/features/outlines.md): the picture has none itself
uniform sampler2D depth_texture;
precision highp usampler2D;
uniform usampler2D mask_texture;
uniform vec4 outline_data;      // as render_texture_rgba.frag's: on, and a line's width
#endif

const float CORNER = 0.2;   // its corners' radius, metres, and of its width at most
const float CORNER_MOST = 0.35;
const float RIM = 0.06;     // the rim's width
const float RIM_MOST = 0.08;
const float RIM_GLOW = 1.4;

vec3 swirl() {
    vec2 p = place / size.xy * 2.0;
    float away = length(p);
    float bands = sin(atan(p.y, p.x) * 3.0 + away * 7.0 - time * 2.0) * 0.5 + 0.5;
    return tint.rgb * mix(0.12, 0.45, bands * smoothstep(0.0, 0.5, away));
}

vec3 picture() {
    highp vec2 at = view_point.xy / view_point.z * 0.5 + 0.5;
    at.x = clamp(at.x, view_across.x, view_across.y);
    vec3 color = texture(view_texture, at).rgb;
#ifdef zox_outlines
    if (outline_data.x > 0.0) {
        color = zox_outline(view_texture, depth_texture, mask_texture, at, color, view_plane, outline_data.w);
    }
#endif
    return color;
}

void main() {
    float narrow = min(size.x, size.y);
    float corner = min(CORNER, narrow * CORNER_MOST), wide = min(RIM, narrow * RIM_MOST);
    vec2 q = abs(place) - size.xy * 0.5 + corner;
    float edge = length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - corner;    // metres past its edge
    if (edge > 0.0) {
        discard;
    }
    // its view's picture has its fog already, the way there and all
    vec3 inside = open > 0.5 ? picture() : zox_fog(swirl());
    float rim = smoothstep(-wide, -wide * 0.5, edge);
    frag_color = vec4(mix(inside, zox_fog(tint.rgb * RIM_GLOW), rim), 1.0);
}
