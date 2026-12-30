/* a julia set whose constant moves around */
void mainImage(out vec4 color, in vec2 position)
{

    vec2 z = 1.3 * (2.0 * position - iResolution.xy) / iResolution.y;
    vec2 c = vec2(-0.76 + 0.06 * cos(iTime * 0.5), 0.17 * sin(iTime * 0.6));
    float n = 0.0;

    for (int i = 0; i < 96; i++)
    {

        z = vec2(z.x * z.x - z.y * z.y, 2.0 * z.x * z.y) + c;

        if (dot(z, z) > 64.0)
            break;

        n += 1.0;

    }

    float s = (n >= 96.0) ? 0.0 : (n - log2(log2(dot(z, z))) + 4.0) / 96.0;

    color = vec4(sqrt(max(s, 0.0)) * (0.5 + 0.5 * cos(s * 18.0 + iTime * 0.3 + vec3(0.2, 0.9, 1.8))) * step(0.001, s), 1.0);

}
