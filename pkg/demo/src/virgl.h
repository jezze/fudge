#define VIRGL_WORDS                     (MESSAGE_SIZE / 4)
#define VIRGL_OBJECT_BLEND              1
#define VIRGL_OBJECT_RASTERIZER         2
#define VIRGL_OBJECT_DEPTH              3
#define VIRGL_OBJECT_SHADER             4
#define VIRGL_OBJECT_VERTEXELEMENTS     5
#define VIRGL_OBJECT_SURFACE            8
#define VIRGL_SHADER_VERTEX             0
#define VIRGL_SHADER_FRAGMENT           1
#define VIRGL_TARGET_BUFFER             0
#define VIRGL_TARGET_TEXTURE2D          2
#define VIRGL_BIND_DEPTH                0x01
#define VIRGL_BIND_RENDERTARGET         0x02
#define VIRGL_BIND_VERTEXBUFFER         0x10
#define VIRGL_FORMAT_B8G8R8X8           2
#define VIRGL_FORMAT_Z24X8              21
#define VIRGL_FORMAT_R32G32B32          30
#define VIRGL_FORMAT_R32G32B32A32       31
#define VIRGL_FORMAT_R8                 64

struct virgl_stream
{

    unsigned int words[VIRGL_WORDS];
    unsigned int count;

};

void virgl_init(struct virgl_stream *stream);
unsigned int virgl_submit(struct virgl_stream *stream, unsigned int target);
void virgl_createblend(struct virgl_stream *stream, unsigned int handle);
void virgl_createrasterizer(struct virgl_stream *stream, unsigned int handle);
void virgl_createdepth(struct virgl_stream *stream, unsigned int handle);
void virgl_createshader(struct virgl_stream *stream, unsigned int handle, unsigned int type, char *text);
unsigned int virgl_writeshader(struct virgl_stream *stream, unsigned int target, unsigned int handle, unsigned int type, unsigned int tokens, unsigned int count, char **lines);
void virgl_createvertexelements(struct virgl_stream *stream, unsigned int handle, unsigned int count, unsigned int format, unsigned int size);
void virgl_createsurface(struct virgl_stream *stream, unsigned int handle, unsigned int resource, unsigned int format);
void virgl_bindobject(struct virgl_stream *stream, unsigned int object, unsigned int handle);
void virgl_bindshader(struct virgl_stream *stream, unsigned int handle, unsigned int type);
void virgl_setframebuffer(struct virgl_stream *stream, unsigned int color, unsigned int depth);
void virgl_setviewport(struct virgl_stream *stream, unsigned int width, unsigned int height);
void virgl_setvertexbuffer(struct virgl_stream *stream, unsigned int resource, unsigned int stride);
void virgl_setconstants(struct virgl_stream *stream, unsigned int type, unsigned int count, float *values);
void virgl_writebuffer(struct virgl_stream *stream, unsigned int resource, unsigned int offset, unsigned int count, float *values);
void virgl_clear(struct virgl_stream *stream, float red, float green, float blue);
void virgl_draw(struct virgl_stream *stream, unsigned int start, unsigned int count);
