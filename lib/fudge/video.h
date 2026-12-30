#define VIDEO_MODES                     16
#define VIDEO_RESOURCES                 16
#define VIDEO_SCREEN                    1
#define VIDEO_COMMANDS_NONE             0
#define VIDEO_COMMANDS_VIRGL            1
#define VIDEO_COMMANDS_I915             2

struct video_mode
{

    unsigned int width;
    unsigned int height;
    unsigned int bpp;

};

struct video_state
{

    unsigned long framebuffer;
    unsigned int width;
    unsigned int height;
    unsigned int bpp;
    unsigned int connected;
    unsigned int commands;
    unsigned int nmodes;
    struct video_mode modes[VIDEO_MODES];

};
