void *memcpy(void *out, const void *in, __SIZE_TYPE__ count)
{

    unsigned char *op = out;
    const unsigned char *ip = in;
    __SIZE_TYPE__ i;

    for (i = 0; i < count; i++)
        op[i] = ip[i];

    return out;

}

void *memset(void *out, int value, __SIZE_TYPE__ count)
{

    unsigned char *op = out;
    __SIZE_TYPE__ i;

    for (i = 0; i < count; i++)
        op[i] = value;

    return out;

}

