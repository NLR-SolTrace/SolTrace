VARYING float colorCoordinate;

void MAIN()
{
    vec4 center = VIEW_MATRIX * INSTANCE_MODEL_MATRIX * vec4(0.0, 0.0, 0.0, 1.0);
    vec4 clipCenter = PROJECTION_MATRIX * center;
    vec2 viewport = max(viewportPixels, vec2(1.0));
    vec2 projectionScale = abs(vec2(PROJECTION_MATRIX[0][0], PROJECTION_MATRIX[1][1]));
    // Convert the marker diameter in screen pixels to a radius in view space.
    vec2 radius = markerSize * clipCenter.w / (viewport * projectionScale);
    vec3 offset = VERTEX * vec3(radius, radius.y);
    POSITION = PROJECTION_MATRIX * (center + vec4(offset, 0.0));
    if (markerSize == 1.0 && clipCenter.w > 0.0) {
        // Keep one-pixel markers from falling between pixel centers.
        vec2 pixel = (clipCenter.xy / clipCenter.w * 0.5 + 0.5) * viewport;
        vec2 shift = floor(pixel) + 0.5 - pixel;
        POSITION.xy += 2.0 * shift / viewport * POSITION.w;
    }
    colorCoordinate = INSTANCE_DATA.x;
}
