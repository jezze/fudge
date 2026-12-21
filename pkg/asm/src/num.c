#include "num.h"

struct num num_make(unsigned int value)
{

    struct num n;

    n.low = value;
    n.high = 0;

    return n;

}

struct num num_makesigned(int value)
{

    struct num n;

    n.low = value;
    n.high = (value < 0) ? 0xFFFFFFFF : 0;

    return n;

}

struct num num_add(struct num a, struct num b)
{

    struct num n;

    n.low = a.low + b.low;
    n.high = a.high + b.high + (n.low < a.low);

    return n;

}

struct num num_sub(struct num a, struct num b)
{

    struct num n;

    n.low = a.low - b.low;
    n.high = a.high - b.high - (a.low < b.low);

    return n;

}

struct num num_not(struct num a)
{

    struct num n;

    n.low = ~a.low;
    n.high = ~a.high;

    return n;

}

struct num num_neg(struct num a)
{

    return num_add(num_not(a), num_make(1));

}

struct num num_and(struct num a, struct num b)
{

    struct num n;

    n.low = a.low & b.low;
    n.high = a.high & b.high;

    return n;

}

struct num num_or(struct num a, struct num b)
{

    struct num n;

    n.low = a.low | b.low;
    n.high = a.high | b.high;

    return n;

}

struct num num_xor(struct num a, struct num b)
{

    struct num n;

    n.low = a.low ^ b.low;
    n.high = a.high ^ b.high;

    return n;

}

static struct num mul32(unsigned int a, unsigned int b)
{

    unsigned int a0 = a & 0xFFFF;
    unsigned int a1 = a >> 16;
    unsigned int b0 = b & 0xFFFF;
    unsigned int b1 = b >> 16;
    unsigned int p00 = a0 * b0;
    unsigned int p01 = a0 * b1;
    unsigned int p10 = a1 * b0;
    unsigned int p11 = a1 * b1;
    unsigned int middle = (p00 >> 16) + (p01 & 0xFFFF) + (p10 & 0xFFFF);
    struct num n;

    n.low = (p00 & 0xFFFF) | (middle << 16);
    n.high = p11 + (p01 >> 16) + (p10 >> 16) + (middle >> 16);

    return n;

}

struct num num_mul(struct num a, struct num b)
{

    struct num n = mul32(a.low, b.low);

    n.high += a.low * b.high + a.high * b.low;

    return n;

}

struct divresult
{

    struct num quotient;
    struct num remainder;

};

static struct divresult divide(struct num a, struct num b)
{

    struct divresult result;

    result.quotient = num_make(0);
    result.remainder = num_make(0);

    if (!num_iszero(b))
    {

        unsigned int i;

        for (i = 0; i < 64; i++)
        {

            result.remainder = num_shl(result.remainder, 1);
            result.remainder.low |= (a.high >> 31) & 1;
            a = num_shl(a, 1);
            result.quotient = num_shl(result.quotient, 1);

            if (!num_lessu(result.remainder, b))
            {

                result.remainder = num_sub(result.remainder, b);
                result.quotient.low |= 1;

            }

        }

    }

    return result;

}

struct num num_div(struct num a, struct num b)
{

    unsigned int na = num_isnegative(a);
    unsigned int nb = num_isnegative(b);
    struct num q = divide((na) ? num_neg(a) : a, (nb) ? num_neg(b) : b).quotient;

    return (na != nb) ? num_neg(q) : q;

}

struct num num_mod(struct num a, struct num b)
{

    unsigned int na = num_isnegative(a);
    unsigned int nb = num_isnegative(b);
    struct num r = divide((na) ? num_neg(a) : a, (nb) ? num_neg(b) : b).remainder;

    return (na) ? num_neg(r) : r;

}

struct num num_shl(struct num a, unsigned int count)
{

    struct num n;

    if (count < 64)
    {

        if (count < 32)
        {

            if (count)
            {

                n.high = (a.high << count) | (a.low >> (32 - count));
                n.low = a.low << count;

            }

            else
            {

                return a;

            }

        }

        else
        {

            n.high = a.low << (count - 32);
            n.low = 0;

        }

    }

    else
    {

        return num_make(0);

    }

    return n;

}

struct num num_shr(struct num a, unsigned int count)
{

    struct num n;

    if (count < 64)
    {

        if (count < 32)
        {

            if (count)
            {

                n.low = (a.low >> count) | (a.high << (32 - count));
                n.high = a.high >> count;

            }

            else
            {

                return a;

            }

        }

        else
        {

            n.low = a.high >> (count - 32);
            n.high = 0;

        }

    }

    else
    {

        return num_make(0);

    }

    return n;

}

struct num num_truncate(struct num a, unsigned int bits)
{

    if (bits >= 64)
        return a;

    return num_and(a, num_sub(num_shl(num_make(1), bits), num_make(1)));

}

struct num num_extend(struct num a, unsigned int bits)
{

    struct num n = num_truncate(a, bits);

    if (bits < 64 && !num_iszero(num_and(n, num_shl(num_make(1), bits - 1))))
        n = num_or(n, num_not(num_sub(num_shl(num_make(1), bits), num_make(1))));

    return n;

}

unsigned int num_iszero(struct num a)
{

    return !a.low && !a.high;

}

unsigned int num_isnegative(struct num a)
{

    return a.high >> 31;

}

unsigned int num_equal(struct num a, struct num b)
{

    return a.low == b.low && a.high == b.high;

}

unsigned int num_lessu(struct num a, struct num b)
{

    return (a.high != b.high) ? a.high < b.high : a.low < b.low;

}

unsigned int num_less(struct num a, struct num b)
{

    return num_lessu(num_xor(a, num_shl(num_make(1), 63)), num_xor(b, num_shl(num_make(1), 63)));

}

unsigned int num_fits(struct num a, unsigned int bits)
{

    return num_equal(num_extend(a, bits), a);

}

unsigned int num_fitsu(struct num a, unsigned int bits)
{

    return num_equal(num_truncate(a, bits), a);

}

unsigned int num_byte(struct num a, unsigned int index)
{

    return ((index < 4) ? a.low >> (index * 8) : a.high >> ((index - 4) * 8)) & 0xFF;

}

