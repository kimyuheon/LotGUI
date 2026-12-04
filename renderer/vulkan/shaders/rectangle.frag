#version 450

layout(location = 0) in vec4 fragmentColor;
layout(location = 1) in vec2 fragmentPosition;
layout(location = 2) in vec2 rectangleSize;
layout(location = 3) in float cornerRadius;
layout(location = 4) in vec2 textureCoordinates;
layout(location = 5) in float usesTexture;

layout(set = 0, binding = 0) uniform sampler2D sampledTexture;

layout(location = 0) out vec4 outputColor;

void main() {
    vec2 halfSize = rectangleSize * 0.5;
    float radius = clamp(cornerRadius, 0.0, min(halfSize.x, halfSize.y));
    vec2 offset = abs(fragmentPosition - halfSize) - (halfSize - vec2(radius));
    float distanceToEdge = length(max(offset, vec2(0.0)))
        + min(max(offset.x, offset.y), 0.0) - radius;
    float antialiasWidth = max(fwidth(distanceToEdge), 0.75);
    float coverage = usesTexture > 0.5 && radius == 0.0
        ? 1.0
        : 1.0 - smoothstep(-antialiasWidth, antialiasWidth, distanceToEdge);

    vec4 textureColor = usesTexture > 0.5
        ? texture(sampledTexture, textureCoordinates)
        : vec4(1.0);
    float textureAlpha = textureColor.a;
    // usesTexture 2 = glyph coverage drawn into an sRGB target. Blending there
    // happens in linear light, which makes light text on dark backgrounds look
    // bold and blurry and dark text on light backgrounds look thin. Reshape the
    // coverage so the result matches ordinary gamma-space text blending.
    if (usesTexture > 1.5) {
        float luminance = dot(fragmentColor.rgb, vec3(0.2126, 0.7152, 0.0722));
        float lightText = smoothstep(0.08, 0.30, luminance);
        const float k = 1.75;
        textureAlpha = mix(1.0 - pow(1.0 - textureAlpha, k),
            pow(textureAlpha, k), lightText);
    }
    outputColor = vec4(
        fragmentColor.rgb * textureColor.rgb,
        fragmentColor.a * textureAlpha * coverage);
}
