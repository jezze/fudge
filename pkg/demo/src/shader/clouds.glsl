/* layered noise, bent by itself */
float hash(vec2 p)
{

    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);

    return fract(p.x * p.y);

}

float noise(vec2 p)
{

    vec2 i = floor(p);
    vec2 f = fract(p);

    f = f * f * (3.0 - 2.0 * f);

    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);

}

float layers(vec2 p)
{

    float sum = 0.0;
    float size = 0.5;

    for (int i = 0; i < 5; i++)
    {

        sum += size * noise(p);
        p = mat2(1.6, 1.2, -1.2, 1.6) * p;
        size *= 0.5;

    }

    return sum;

}

void mainImage(out vec4 color, in vec2 position)
{

    vec2 p = 3.0 * position / iResolution.y;
    vec2 q = vec2(layers(p + iTime * 0.1), layers(p + vec2(5.2, 1.3) - iTime * 0.12));
    float v = layers(p + 3.0 * q);

    color = vec4(mix(mix(vec3(0.05, 0.1, 0.25), vec3(0.9, 0.45, 0.2), v * v * 1.6), vec3(1.0, 0.95, 0.8), q.x * q.x * v * 1.5), 1.0);

}
