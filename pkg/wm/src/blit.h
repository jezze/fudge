#define BLIT_MOUSE_ARROW                0
#define BLIT_MOUSE_TEXT                 1
#define BLIT_MOUSE_HAND                 2
#define BLIT_MOUSES                     3
#define BLIT_ICON_ARROWDOWN             0
#define BLIT_ICON_HAMBURGER             1
#define BLIT_ICON_MAXIMIZE              2
#define BLIT_ICON_X                     3
#define BLIT_ICON_ARROWLEFT             4
#define BLIT_ICON_ARROWRIGHT            5
#define BLIT_ICON_DIRECTORY             6
#define BLIT_ICON_FILE                  7
#define BLIT_ICON_POWER                 8
#define BLIT_ICON_SETTINGS              9
#define BLIT_ICON_CRITICAL              10
#define BLIT_ICON_ERROR                 11
#define BLIT_ICON_WARNING               12
#define BLIT_ICON_INFO                  13
#define BLIT_ICONS                      14

struct blit_image
{

    unsigned int *pixels;
    unsigned int width;
    unsigned int height;

};

struct blit_display
{

    void *framebuffer;
    struct util_region region;
    unsigned int bpp;
    unsigned int *linebuffer;
    unsigned int opaque;

};

void blit_line(struct blit_display *display, unsigned int color, int x0, int x2);
void blit_alphaline(struct blit_display *display, unsigned int color, int x0, int x2);
void blit_tintline(struct blit_display *display, unsigned int color, int x0, int x2);
void blit_text(struct blit_display *display, struct text_font *font, char *text, unsigned int length, int rx, int ry, int line, int x0, int x2, unsigned int ms, unsigned int me, unsigned int color);
void blit_iconarrowdown(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconarrowleft(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconarrowright(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconcritical(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_icondirectory(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconerror(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconfile(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconcursor(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconhamburger(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconinfo(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconmaximize(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconpower(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconsettings(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconwarning(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
void blit_iconx(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int color);
struct util_region blit_getmouseregion(unsigned int type, int mx, int my);
void blit_mouse(struct blit_display *display, unsigned int type, int mx, int my, int line, int x0, int x2);
void blit_frame(struct blit_display *display, struct util_region *region, int line, int x0, int x2, unsigned int frame, unsigned int inset, unsigned int body);
void blit_raw(struct blit_display *display, unsigned int *data, unsigned int *palette, unsigned int colors, unsigned int width, unsigned int height, int line, int x, int y, unsigned int w, unsigned int h, int x0, int x2);
void blit_setmouse(unsigned int type, struct blit_image *image, int hotx, int hoty);
void blit_seticon(unsigned int type, struct blit_image *image);
void blit_initdisplay(struct blit_display *display, void *framebuffer, int x, int y, unsigned int w, unsigned int h, unsigned int bpp, unsigned int *linebuffer);
void blit(struct blit_display *display, int line, int x0, int x2);
