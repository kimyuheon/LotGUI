#version 450

layout(location = 0) in vec4 fragmentColor;
layout(location = 1) in vec2 fragmentPosition;
layout(location = 2) in vec2 rectangleSize;
layout(location = 3) in float cornerRadius;
layout(location = 4) in vec2 textureCoordinates;
layout(location = 5) in float usesTexture;

layout(set = 0, binding = 0) uniform sampler2D sampledTexture;

// LOTUI_DUAL_SOURCE: the pipeline blends with a second source color
// (ONE, ONE_MINUS_SRC1_COLOR), so subpixel glyphs can cover each stripe of a
// pixel separately. Every path then writes premultiplied color.
#ifdef LOTUI_DUAL_SOURCE
layout(location = 0, index = 0) out vec4 outputColor;
layout(location = 0, index = 1) out vec4 outputBlend;
#else
layout(location = 0) out vec4 outputColor;
#endif

// Glyph coverage drawn into an sRGB target. Blending there happens in linear
// light, which makes light text on dark backgrounds look bold and blurry and
// dark text on light backgrounds look thin. Reshape the coverage so the result
// matches ordinary gamma-space text blending.
float gammaCoverage(float coverage, float lightText) {
    const float k = 1.75;
    return mix(1.0 - pow(1.0 - coverage, k), pow(coverage, k), lightText);
}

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
    float luminance = dot(fragmentColor.rgb, vec3(0.2126, 0.7152, 0.0722));
    float lightText = smoothstep(0.08, 0.30, luminance);

    // usesTexture 3 = subpixel glyph, 4 = subpixel glyph in an sRGB target:
    // red, green and blue hold the coverage of the pixel's three stripes.
    if (usesTexture > 2.5) {
        vec3 stripes = textureColor.rgb;
        if (usesTexture > 3.5) {
            stripes = vec3(gammaCoverage(stripes.r, lightText),
                gammaCoverage(stripes.g, lightText),
                gammaCoverage(stripes.b, lightText));
        }
        float alpha = fragmentColor.a * coverage;
#ifdef LOTUI_DUAL_SOURCE
        vec3 weight = alpha * stripes;
        float total = alpha * max(max(stripes.r, stripes.g), stripes.b);
        outputColor = vec4(fragmentColor.rgb * weight, total);
        outputBlend = vec4(weight, total);
#else
        outputColor = vec4(fragmentColor.rgb,
            alpha * (stripes.r + stripes.g + stripes.b) / 3.0);
#endif
        return;
    }

    float textureAlpha = textureColor.a;
    // usesTexture 2 = glyph coverage drawn into an sRGB target.
    if (usesTexture > 1.5) {
        textureAlpha = gammaCoverage(textureAlpha, lightText);
    }
    vec4 color = vec4(
        fragmentColor.rgb * textureColor.rgb,
        fragmentColor.a * textureAlpha * coverage);
#ifdef LOTUI_DUAL_SOURCE
    outputColor = vec4(color.rgb * color.a, color.a);
    outputBlend = vec4(color.a);
#else
    outputColor = color;
#endif
}
