#define EXPR_FLAG_SYMBOLIC              1
#define EXPR_MODIFIER_NONE              0
#define EXPR_MODIFIER_PLT               1

struct expr
{

    struct num value;
    unsigned int add;
    unsigned int sub;
    unsigned int flags;
    unsigned int modifier;

};

struct expr expr_make(struct num value);
struct expr expr_reduce(struct expr expr);
unsigned int expr_isconstant(struct expr expr);
unsigned int expr_isplain(struct expr expr);
struct expr expr_parse(struct line *line);
struct expr expr_parseconstant(struct line *line);
