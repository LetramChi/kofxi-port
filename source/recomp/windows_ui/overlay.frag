#version 450
layout(set = 0, binding = 0) uniform sampler2D artwork;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 colour;
void main() {
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) discard;
    colour = texture(artwork, uv);
}
