/* flying through a checkered tunnel that bends */
void mainImage(out vec4 color, in vec2 position)
{

    vec2 p = (2.0 * position - iResolution.xy) / iResolution.y;
    float r;
    float a;
    float d;

    p += 0.3 * vec2(sin(iTime * 0.7), cos(iTime * 0.9));
    r = length(p);
    a = atan(p.y, p.x) / 3.14159265;
    d = 0.5 / r;

    vec2 cell = floor(vec2(d * 4.0 + iTime * 3.0, a * 8.0 + d + iTime * 0.5));
    float check = mod(cell.x + cell.y, 2.0);
    vec3 tint = 0.5 + 0.5 * cos(cell.x * 0.4 + vec3(0.0, 2.0, 4.0));

    color = vec4(mix(vec3(0.05), tint, check) * smoothstep(0.0, 0.6, r), 1.0);

}
