#define DEFLATE_OK                      1
#define DEFLATE_FULL                    2
#define DEFLATE_INVALID                 3
#define DEFLATE_COUNTS                  16
#define DEFLATE_LITERALS                288
#define DEFLATE_FASTBITS                9
#define DEFLATE_WINDOW                  0x8000
#define DEFLATE_HASHSIZE                0x8000
#define DEFLATE_BUFFER                  (DEFLATE_WINDOW * 3 + 258)
#define DEFLATE_BOUND(count)            ((count) + 258 + ((count) + 258) / 8 + 16)

struct deflate_huffman
{

    unsigned short count[DEFLATE_COUNTS];
    unsigned short symbol[DEFLATE_LITERALS];
    unsigned short fast[1 << DEFLATE_FASTBITS];

};

struct deflate
{

    unsigned char *out;
    unsigned int ocount;
    unsigned int ooffset;
    unsigned char *in;
    unsigned int icount;
    unsigned int ioffset;
    unsigned int bits;
    unsigned int nbits;
    unsigned int status;
    unsigned int ring;
    unsigned int (*refill)(struct deflate *d);
    unsigned int last;
    unsigned int block;
    unsigned int length;
    unsigned int distance;
    struct deflate_huffman literals;
    struct deflate_huffman distances;

};

struct deflate_compressor
{

    unsigned char window[DEFLATE_BUFFER];
    unsigned int head[DEFLATE_HASHSIZE];
    unsigned int prev[DEFLATE_WINDOW];
    unsigned int count;
    unsigned int position;
    unsigned int distance;
    unsigned int bits;
    unsigned int nbits;
    unsigned char *out;
    unsigned int ooffset;

};

unsigned int deflate_inflate(struct deflate *d, unsigned int count);
unsigned int deflate_decompress(struct deflate *d);
void deflate_init(struct deflate *d, void *out, unsigned int ocount, void *in, unsigned int icount);
void deflate_initring(struct deflate *d, void *window, unsigned int count, unsigned int (*refill)(struct deflate *d));
unsigned int deflate_compress(struct deflate_compressor *c, void *in, unsigned int icount, unsigned int last, void *out);
void deflate_initcompressor(struct deflate_compressor *c);
