VARYING float colorCoordinate;

void MAIN()
{
    vec4 color = useColorMap ? texture(colorMap, vec2(colorCoordinate, 0.0)) : markerColor;
    FRAGCOLOR = vec4(color.rgb, color.a * markerOpacity);
}
