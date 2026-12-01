#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
out vec4 finalColor;

void main() {
    vec4 pixel = texture(texture0, fragTexCoord);
    // Recolour the blue scales while preserving neutral shadows and pale highlights.
    float value = max(pixel.r, max(pixel.g, pixel.b));
    float blue = smoothstep(0.025, 0.16, pixel.b - pixel.r);
    vec3 gold = mix(vec3(0.25, 0.09, 0.015), vec3(1.0, 0.73, 0.15), value);
    gold = mix(gold, vec3(1.0, 0.95, 0.68), smoothstep(0.62, 1.0, pixel.g));
    finalColor = vec4(mix(pixel.rgb, gold, blue), pixel.a) * fragColor;
}
