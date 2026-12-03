struct num
{

    unsigned int low;
    unsigned int high;

};

struct num num_make(unsigned int value);
struct num num_makesigned(int value);
struct num num_add(struct num a, struct num b);
struct num num_sub(struct num a, struct num b);
struct num num_neg(struct num a);
struct num num_not(struct num a);
struct num num_and(struct num a, struct num b);
struct num num_or(struct num a, struct num b);
struct num num_xor(struct num a, struct num b);
struct num num_mul(struct num a, struct num b);
struct num num_div(struct num a, struct num b);
struct num num_mod(struct num a, struct num b);
struct num num_shl(struct num a, unsigned int count);
struct num num_shr(struct num a, unsigned int count);
struct num num_truncate(struct num a, unsigned int bits);
struct num num_extend(struct num a, unsigned int bits);
unsigned int num_iszero(struct num a);
unsigned int num_isnegative(struct num a);
unsigned int num_equal(struct num a, struct num b);
unsigned int num_less(struct num a, struct num b);
unsigned int num_lessu(struct num a, struct num b);
unsigned int num_fits(struct num a, unsigned int bits);
unsigned int num_fitsu(struct num a, unsigned int bits);
unsigned int num_byte(struct num a, unsigned int index);
