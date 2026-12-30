/* four sine waves, colored by where they meet */
void mainImage(out vec4 color, in vec2 position)
{

    vec2 p = (2.0 * position - iResolution.xy) / iResolution.y;
    float v = sin(p.x * 4.0 + iTime) + sin(p.y * 5.0 - iTime * 1.3) + sin((p.x + p.y) * 3.0 + iTime * 0.7) + sin(length(p) * 9.0 - iTime * 2.0);

    color = vec4(0.5 + 0.5 * cos(v * 1.4 + vec3(0.0, 2.1, 4.2)), 1.0);

}
