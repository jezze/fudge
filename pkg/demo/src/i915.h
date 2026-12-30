#define I915_WORDS                      (MESSAGE_SIZE / 4)
#define I915_VERTICES                   48
#define I915_VERTEXWORDS                8
#define I915_COMMANDS                   I915_ADDRESS(0)
#define I915_ADDRESS(x)                 (0x40000000 + (x) * 0x04000000)
#define I915_COMPARE_ALWAYS             0
#define I915_COMPARE_LESS               2
#define I915_COMPARE_LESSEQUAL          4

struct i915_stream
{

    unsigned int words[I915_WORDS];
    unsigned int count;
    unsigned int vertices;

};

void i915_init(struct i915_stream *stream, unsigned int width, unsigned int height);
void i915_setdepth(struct i915_stream *stream, unsigned int resource, unsigned int width, unsigned int height);
void i915_cleardepth(struct i915_stream *stream);
void i915_setshader(struct i915_stream *stream, unsigned int resource, unsigned int offset, unsigned int wide);
void i915_addvertex(struct i915_stream *stream, float x, float y, float z, float *values);
void i915_draw(struct i915_stream *stream, unsigned int start, unsigned int count, unsigned int compare);
void i915_drawdepth(struct i915_stream *stream, unsigned int start, unsigned int count, unsigned int compare);
unsigned int i915_submit(struct i915_stream *stream, unsigned int target);
unsigned int i915_write(struct i915_stream *stream, unsigned int target, unsigned int resource, unsigned int offset, unsigned int count, unsigned int *words);
