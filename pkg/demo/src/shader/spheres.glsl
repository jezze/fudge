/* raymarched: a ring of spheres melting together above a floor, with shadows */
float scene(vec3 p)
{

    float d = 100.0;

    for (int i = 0; i < 6; i++)
    {

        float a = float(i) * 1.0471976 + iTime * 0.6;
        vec3 c = vec3(1.5 * cos(a), 0.5 + 0.5 * sin(a * 2.0 + iTime), 1.5 * sin(a));
        float s = length(p - c) - 0.65;
        float h = clamp(0.5 + 0.5 * (s - d) / 0.5, 0.0, 1.0);

        d = mix(s, d, h) - 0.5 * h * (1.0 - h);

    }

    return min(d, p.y + 0.9);

}

vec3 normal(vec3 p)
{

    vec2 e = vec2(0.002, 0.0);

    return normalize(vec3(scene(p + e.xyy) - scene(p - e.xyy), scene(p + e.yxy) - scene(p - e.yxy), scene(p + e.yyx) - scene(p - e.yyx)));

}

void mainImage(out vec4 color, in vec2 position)
{

    vec2 p = (2.0 * position - iResolution.xy) / iResolution.y;
    vec3 eye = vec3(4.5 * sin(iTime * 0.2), 2.2, 4.5 * cos(iTime * 0.2));
    vec3 front = normalize(-eye);
    vec3 right = normalize(cross(front, vec3(0.0, 1.0, 0.0)));
    vec3 ray = normalize(p.x * right + p.y * cross(right, front) + 1.8 * front);
    vec3 light = normalize(vec3(0.6, 0.9, 0.3));
    vec3 result = vec3(0.45, 0.6, 0.8) - 0.4 * ray.y;
    float t = 0.0;

    for (int i = 0; i < 64; i++)
    {

        float d = scene(eye + ray * t);

        if (d < 0.001 || t > 20.0)
            break;

        t += d;

    }

    if (t < 20.0)
    {

        vec3 at = eye + ray * t;
        vec3 n = normal(at);
        vec3 base = (at.y < -0.88) ? vec3(0.3 + 0.2 * mod(floor(at.x) + floor(at.z), 2.0)) : 0.5 + 0.5 * cos(at.x + vec3(0.0, 2.0, 4.0));
        float shadow = 1.0;
        float s = 0.02;

        for (int i = 0; i < 24; i++)
        {

            float d = scene(at + n * 0.01 + light * s);

            shadow = min(shadow, 10.0 * d / s);
            s += clamp(d, 0.03, 0.4);

        }

        shadow = clamp(shadow, 0.0, 1.0);

        vec3 lit = base * (0.25 + 0.9 * max(dot(n, light), 0.0) * shadow) + 0.4 * shadow * pow(max(dot(reflect(ray, n), light), 0.0), 32.0);

        result = mix(lit, result, smoothstep(8.0, 20.0, t));

    }

    color = vec4(sqrt(result), 1.0);

}
