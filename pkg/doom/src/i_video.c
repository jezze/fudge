#include <fudge.h>
#include <abi.h>
#include "config.h"
#include "doomtype.h"
#include "doomdef.h"
#include "doomstat.h"
#include "d_main.h"
#include "d_event.h"
#include "v_video.h"
#include "r_draw.h"
#include "r_plane.h"
#include "r_things.h"
#include "r_main.h"
#include "f_wipe.h"
#include "st_stuff.h"
#include "am_map.h"
#include "w_wad.h"
#include "i_video.h"
#include "i_joy.h"
#include "lprintf.h"
#include "i_main.h"
#include "glue.h"

#define EVENTS                          64
#define RESOLUTIONS                     8
#define LINESIZE                        4096
#define PALETTESIZE                     256
#define TRANSLATIONS                    256
#define BUTTONS                         4
#define SCREENS                         16
#define STICKLIMIT                      (GAMEPAD_STICK_MAX / 2)

int use_fullscreen;
int desired_fullscreen;
int render_vsync;
int render_screen_multiply = 1;
int process_priority;
dboolean window_focused = true;
const char *sdl_video_window_pos;
const char *screen_resolution;
const char *screen_resolutions_list[RESOLUTIONS] = {"320x200", "640x400", NULL};
int usejoystick;
int joyleft;
int joyright;
int joyup;
int joydown;
static struct keys keys;
static event_t events[EVENTS];
static unsigned int eventhead;
static unsigned int eventtail;
static unsigned int videotarget;
static unsigned int keyboard;
static unsigned int mousetarget;
static struct mouse_state *mouse;
static struct mouse_state seen;
static int mousebuttons;
static const int buttonbits[BUTTONS] = {0, 1, 4, 2};
static unsigned int gamepadtarget;
static unsigned int gamepadused;
static unsigned int *framebuffer;
static unsigned int fbwidth;
static unsigned int fbheight;
static unsigned int *colours;
static unsigned int npalettes;
static int cachedgamma = -1;
static int newpal;
static unsigned int columns[LINESIZE];
static unsigned int outwidth;
static unsigned int outheight;
static unsigned int outx;
static unsigned int outy;
static unsigned int wm;
static unsigned int fullscreen;
static unsigned int wanted;
static unsigned int *shownpalette;
static unsigned int screentarget;
static unsigned int screenid;
static unsigned int screenwidth;
static unsigned int screenheight;
static unsigned int *screen;
static char screenname[32];

static unsigned short translations[TRANSLATIONS] = {
    0,
    /* 0x01 */ KEYD_ESCAPE,
    /* 0x02 */ '1',
    /* 0x03 */ '2',
    /* 0x04 */ '3',
    /* 0x05 */ '4',
    /* 0x06 */ '5',
    /* 0x07 */ '6',
    /* 0x08 */ '7',
    /* 0x09 */ '8',
    /* 0x0A */ '9',
    /* 0x0B */ '0',
    /* 0x0C */ KEYD_MINUS,
    /* 0x0D */ KEYD_EQUALS,
    /* 0x0E */ KEYD_BACKSPACE,
    /* 0x0F */ KEYD_TAB,
    /* 0x10 */ 'q',
    /* 0x11 */ 'w',
    /* 0x12 */ 'e',
    /* 0x13 */ 'r',
    /* 0x14 */ 't',
    /* 0x15 */ 'y',
    /* 0x16 */ 'u',
    /* 0x17 */ 'i',
    /* 0x18 */ 'o',
    /* 0x19 */ 'p',
    /* 0x1A */ '[',
    /* 0x1B */ ']',
    /* 0x1C */ KEYD_ENTER,
    /* 0x1D */ KEYD_RCTRL,
    /* 0x1E */ 'a',
    /* 0x1F */ 's',
    /* 0x20 */ 'd',
    /* 0x21 */ 'f',
    /* 0x22 */ 'g',
    /* 0x23 */ 'h',
    /* 0x24 */ 'j',
    /* 0x25 */ 'k',
    /* 0x26 */ 'l',
    /* 0x27 */ ';',
    /* 0x28 */ '\'',
    /* 0x29 */ '`',
    /* 0x2A */ KEYD_RSHIFT,
    /* 0x2B */ '\\',
    /* 0x2C */ 'z',
    /* 0x2D */ 'x',
    /* 0x2E */ 'c',
    /* 0x2F */ 'v',
    /* 0x30 */ 'b',
    /* 0x31 */ 'n',
    /* 0x32 */ 'm',
    /* 0x33 */ ',',
    /* 0x34 */ '.',
    /* 0x35 */ '/',
    /* 0x36 */ KEYD_RSHIFT,
    /* 0x37 */ KEYD_KEYPADMULTIPLY,
    /* 0x38 */ KEYD_RALT,
    /* 0x39 */ KEYD_SPACEBAR,
    /* 0x3A */ KEYD_CAPSLOCK,
    /* 0x3B */ KEYD_F1,
    /* 0x3C */ KEYD_F2,
    /* 0x3D */ KEYD_F3,
    /* 0x3E */ KEYD_F4,
    /* 0x3F */ KEYD_F5,
    /* 0x40 */ KEYD_F6,
    /* 0x41 */ KEYD_F7,
    /* 0x42 */ KEYD_F8,
    /* 0x43 */ KEYD_F9,
    /* 0x44 */ KEYD_F10,
    /* 0x45 */ KEYD_NUMLOCK,
    /* 0x46 */ KEYD_SCROLLLOCK,
    /* 0x47 */ KEYD_KEYPAD7,
    /* 0x48 */ KEYD_KEYPAD8,
    /* 0x49 */ KEYD_KEYPAD9,
    /* 0x4A */ KEYD_KEYPADMINUS,
    /* 0x4B */ KEYD_KEYPAD4,
    /* 0x4C */ KEYD_KEYPAD5,
    /* 0x4D */ KEYD_KEYPAD6,
    /* 0x4E */ KEYD_KEYPADPLUS,
    /* 0x4F */ KEYD_KEYPAD1,
    /* 0x50 */ KEYD_KEYPAD2,
    /* 0x51 */ KEYD_KEYPAD3,
    /* 0x52 */ KEYD_KEYPAD0,
    /* 0x53 */ KEYD_KEYPADPERIOD,
    0, 0, 0,
    /* 0x57 */ KEYD_F11,
    /* 0x58 */ KEYD_F12,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0,
    /* 0x80 + 0x1C */ KEYD_KEYPADENTER,
    /* 0x80 + 0x1D */ KEYD_RCTRL,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    /* 0x80 + 0x35 */ KEYD_KEYPADDIVIDE,
    0, 0,
    /* 0x80 + 0x38 */ KEYD_RALT,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    /* 0x80 + 0x47 */ KEYD_HOME,
    /* 0x80 + 0x48 */ KEYD_UPARROW,
    /* 0x80 + 0x49 */ KEYD_PAGEUP,
    0,
    /* 0x80 + 0x4B */ KEYD_LEFTARROW,
    0,
    /* 0x80 + 0x4D */ KEYD_RIGHTARROW,
    0,
    /* 0x80 + 0x4F */ KEYD_END,
    /* 0x80 + 0x50 */ KEYD_DOWNARROW,
    /* 0x80 + 0x51 */ KEYD_PAGEDOWN,
    /* 0x80 + 0x52 */ KEYD_INSERT,
    /* 0x80 + 0x53 */ KEYD_DEL
};

static void post(evtype_t type, int data1, int data2, int data3)
{

    unsigned int next = (eventhead + 1) % EVENTS;

    if (next == eventtail)
        return;

    events[eventhead].type = type;
    events[eventhead].data1 = data1;
    events[eventhead].data2 = data2;
    events[eventhead].data3 = data3;
    eventhead = next;

}

static void push(evtype_t type, int key)
{

    if (key)
        post(type, key, 0, 0);

}

static int translate(unsigned int id)
{

    if (!id)
        return 0;

    return translations[((id & 0xF000) == 0x2000 ? 128 : 0) + (id & 0x7F)];

}

/* Alt+F and Alt+W ask for the screen or the window, when there is a window */
static void press(unsigned int id, unsigned int mod)
{

    if (screen && (mod & KEYS_MOD_ALT) && (id == KEYS_KEY_F || id == KEYS_KEY_W))
        wanted = (id == KEYS_KEY_F);
    else
        push(ev_keydown, translate(id));

}

static void onkeypress(struct message *message)
{

    struct message_keypress *keypress = message->data;
    unsigned int id = keys_getcode(&keys, keypress->scancode, keypress->locks);

    press(id, keys.mod);

}

static void onkeyrelease(struct message *message)
{

    struct message_keyrelease *keyrelease = message->data;

    push(ev_keyup, translate(keys_getcode(&keys, keyrelease->scancode, keyrelease->locks)));

}

static void onwmkeypress(struct message *message)
{

    struct message_wmkeypress *wmkeypress = message->data;

    if (!fullscreen)
        press(wmkeypress->id, wmkeypress->keymod);

}

static void onwmkeyrelease(struct message *message)
{

    struct message_wmkeyrelease *wmkeyrelease = message->data;

    if (!fullscreen)
        push(ev_keyup, translate(wmkeyrelease->id));

}

static void skipmouse(void)
{

    unsigned int i;

    seen.point.x = mouse->point.x;
    seen.point.y = mouse->point.y;
    seen.z = mouse->z;

    for (i = 1; i < BUTTONS; i++)
    {

        seen.buttons[i - 1].count = mouse->buttons[i - 1].count;

        if (seen.buttons[i - 1].count & 1)
            mousebuttons |= buttonbits[i];

    }

}

/* the mouse can be unplugged and its place taken by another */
static void findmouse(void)
{

    if (mousebuttons)
        post(ev_mouse, 0, 0, 0);

    mouse = page_state(mousetarget);
    mousebuttons = 0;

    if (mouse)
        skipmouse();

}

/* buttons go as upstream maps sdl's: left 1, middle 2, right 4; one press or release a tic, so a quick click is still seen */
static void readbutton(unsigned int button)
{

    if (mouse->buttons[button - 1].count != seen.buttons[button - 1].count)
    {

        seen.buttons[button - 1].count++;
        mousebuttons ^= buttonbits[button];

        post(ev_mouse, mousebuttons, 0, 0);

    }

}

static void readmouse(void)
{

    int relx = mouse->point.x - seen.point.x;
    int rely = mouse->point.y - seen.point.y;
    int relz = mouse->z - seen.z;
    unsigned int i;

    seen.point.x += relx;
    seen.point.y += rely;
    seen.z += relz;

    for (i = 1; i < BUTTONS; i++)
        readbutton(i);

    if (relz)
    {

        int key = (relz < 0) ? KEYD_MWHEELUP : KEYD_MWHEELDOWN;

        push(ev_keydown, key);
        push(ev_keyup, key);

    }

    if (relx || rely)
        post(ev_mouse, mousebuttons, relx << 4, -rely << 4);

}

static int getdirection(int axis, unsigned int less, unsigned int more)
{

    if (axis < -STICKLIMIT || (less & 1))
        return -1;

    if (axis > STICKLIMIT || (more & 1))
        return 1;

    return 0;

}

/* posted every tic like upstream does, since the menus repeat a held direction from it, and once more when the gamepad is gone */
static void readgamepad(void)
{

    struct gamepad_state *gamepad = (usejoystick) ? page_state(gamepadtarget) : 0;

    if (gamepad)
    {

        struct gamepad_stick *stick = &gamepad->sticks[GAMEPAD_STICK_LEFT];
        unsigned int *directions = gamepad->directions;
        int buttons = 0;
        unsigned int i;

        for (i = 0; i < GAMEPAD_BUTTONS; i++)
            buttons |= (gamepad->buttons[i] & 1) << i;

        post(ev_joystick, buttons, getdirection(stick->x, directions[GAMEPAD_LEFT], directions[GAMEPAD_RIGHT]), getdirection(stick->y, directions[GAMEPAD_UP], directions[GAMEPAD_DOWN]));

        gamepadused = 1;

    }

    else if (gamepadused)
    {

        post(ev_joystick, 0, 0, 0);

        gamepadused = 0;

    }

}

void I_StartFrame(void)
{

}

/* every palette of PLAYPAL through the gamma table, as 0xFFRRGGBB (the wm needs the alpha) */
static void loadpalettes(void)
{

    int pplump = W_GetNumForName("PLAYPAL");
    int gtlump = (W_CheckNumForName)("GAMMATBL", ns_prboom);
    const byte *palette = W_CacheLumpNum(pplump);
    const byte *gtable = (const byte *)W_CacheLumpNum(gtlump) + 256 * usegamma;
    unsigned int i;

    npalettes = W_LumpLength(pplump) / (3 * PALETTESIZE);

    if (!colours)
        colours = malloc(sizeof (unsigned int) * PALETTESIZE * npalettes);

    for (i = 0; i < PALETTESIZE * npalettes; i++)
        colours[i] = 0xFF000000 | (gtable[palette[i * 3]] << 16) | (gtable[palette[i * 3 + 1]] << 8) | gtable[palette[i * 3 + 2]];

    W_UnlockLumpNum(pplump);
    W_UnlockLumpNum(gtlump);

    cachedgamma = usegamma;

}

void I_SetPalette(int pal)
{

    newpal = pal;

}

void I_UpdateNoBlit(void)
{

}

/* the largest size of the screen's shape that fits, centered: 320x200 and 640x400 shown 4:3 as upstream's SetRatio takes them, other sizes with square pixels */
static void setscale(void)
{

    unsigned int aspectw = SCREENWIDTH;
    unsigned int aspecth = SCREENHEIGHT;
    unsigned int i;

    if ((SCREENWIDTH == 320 && SCREENHEIGHT == 200) || (SCREENWIDTH == 640 && SCREENHEIGHT == 400))
    {

        aspectw = 4;
        aspecth = 3;

    }

    if (fbwidth * aspecth <= fbheight * aspectw)
    {

        outwidth = fbwidth;
        outheight = fbwidth * aspecth / aspectw;

    }

    else
    {

        outwidth = fbheight * aspectw / aspecth;
        outheight = fbheight;

    }

    if (outwidth > LINESIZE)
        outwidth = LINESIZE;

    outx = (fbwidth - outwidth) / 2;
    outy = (fbheight - outheight) / 2;

    for (i = 0; i < outwidth; i++)
        columns[i] = i * SCREENWIDTH / outwidth;

}

/* the screen is converted as it is (the wm scales it), unless its size changed since the window was made */
static void flush(void)
{

    char *id = "screen";
    unsigned int y;

    if (!screen || (unsigned int)SCREENWIDTH != screenwidth || (unsigned int)SCREENHEIGHT != screenheight)
        return;

    for (y = 0; y < screenheight; y++)
    {

        byte *source = screens[0].data + y * screens[0].byte_pitch;
        unsigned int *line = screen + y * screenwidth;
        unsigned int x;

        for (x = 0; x < screenwidth; x++)
            line[x] = shownpalette[source[x]];

    }

    channel_sendtext(wm, MESSAGE_TYPE_WMFLUSH, id);

}

static void present(unsigned int *palette)
{

    shownpalette = palette;

    flush();

}

/* each row of the screen is converted once and copied to every line it covers */
void I_FinishUpdate(void)
{

    struct message_videoflush videoflush;
    unsigned int *palette;
    unsigned int *previous = 0;
    int lastrow = -1;
    unsigned int y;

    if (cachedgamma != usegamma)
        loadpalettes();

    palette = colours + PALETTESIZE * (((unsigned int)newpal < npalettes) ? newpal : 0);

    if (!fullscreen)
    {

        present(palette);

        return;

    }

    if (!framebuffer || !outwidth)
        return;

    for (y = 0; y < outheight; y++)
    {

        int row = y * SCREENHEIGHT / outheight;
        unsigned int *line = framebuffer + (outy + y) * fbwidth + outx;

        if (row == lastrow)
        {

            buffer_copy(line, previous, outwidth * 4);

        }

        else
        {

            byte *source = screens[0].data + row * screens[0].byte_pitch;
            unsigned int x;

            for (x = 0; x < outwidth; x++)
                line[x] = palette[source[columns[x]]];

        }

        previous = line;
        lastrow = row;

    }

    videoflush.x = outx;
    videoflush.y = outy;
    videoflush.width = outwidth;
    videoflush.height = outheight;

    channel_send(videotarget, MESSAGE_TYPE_VIDEOFLUSH, sizeof (struct message_videoflush), &videoflush);

}

int I_ScreenShot(const char *fname)
{

    return 0;

}

static void setmode(void)
{

    struct message_videoconf videoconf;
    struct video_state *state;

    videoconf.width = config_getdecimal("width");
    videoconf.height = config_getdecimal("height");
    videoconf.bpp = 4;

    channel_send(videotarget, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &videoconf);

    state = page_state(videotarget);

    if (state && state->framebuffer && state->bpp == 4)
    {

        framebuffer = (unsigned int *)state->framebuffer;
        fbwidth = state->width;
        fbheight = state->height;

    }

}

/* only 8-bit rendering, at the size of the options renderwidth and renderheight */
void I_InitScreenResolution(void)
{

    int i;

    desired_screenwidth = BETWEEN(320, LINESIZE, config_getdecimal("renderwidth"));
    desired_screenheight = BETWEEN(200, LINESIZE, config_getdecimal("renderheight"));

    V_InitMode(VID_MODE8);

    SCREENWIDTH = desired_screenwidth;
    SCREENHEIGHT = desired_screenheight;
    SCREENPITCH = SCREENWIDTH;
    REAL_SCREENWIDTH = SCREENWIDTH;
    REAL_SCREENHEIGHT = SCREENHEIGHT;
    REAL_SCREENPITCH = SCREENPITCH;

    V_DestroyUnusedTrueColorPalettes();
    V_FreeScreens();

    for (i = 0; i < 5; i++)
    {

        screens[i].width = REAL_SCREENWIDTH;
        screens[i].height = REAL_SCREENHEIGHT;
        screens[i].byte_pitch = REAL_SCREENPITCH;
        screens[i].short_pitch = REAL_SCREENPITCH / V_GetModePixelDepth(VID_MODE16);
        screens[i].int_pitch = REAL_SCREENPITCH / V_GetModePixelDepth(VID_MODE32);

    }

    R_InitMeltRes();
    R_InitSpritesRes();
    R_InitBuffersRes();
    R_InitPlanesRes();
    R_InitVisplanesRes();

    lprintf(LO_INFO, "I_InitScreenResolution: Using resolution %dx%d\n", REAL_SCREENWIDTH, REAL_SCREENHEIGHT);

}

static void enterfullscreen(void)
{

    if (wm)
    {

        channel_request(wm, MESSAGE_TYPE_WMGRAB, 0, 0, MESSAGE_TYPE_WMACK, 0, 0);

    }

    setmode();
    setscale();

    keys.mod = 0;
    fullscreen = 1;
    wanted = 1;

    channel_send(keyboard, MESSAGE_TYPE_LINK, 0, 0);

    if (mouse)
        skipmouse();

}

/* buttons still held go up, since the mouse is only read in fullscreen */
static void leavefullscreen(void)
{

    channel_send(keyboard, MESSAGE_TYPE_UNLINK, 0, 0);

    if (mousebuttons)
    {

        mousebuttons = 0;

        post(ev_mouse, 0, 0, 0);

    }

    framebuffer = 0;
    fullscreen = 0;
    wanted = 0;

    if (wm)
    {

        channel_request(wm, MESSAGE_TYPE_WMUNGRAB, 0, 0, MESSAGE_TYPE_WMACK, 0, 0);

    }

}

/* the grab is answered on channel 1, so channel 0 must have room for what the wm sends before answering: I_StartTic switches right after a drain, when its slots are free (nothing ticks here) */
static void switchscreen(unsigned int on)
{

    if (on)
        enterfullscreen();
    else
        leavefullscreen();

}

/* the messages already waiting are handled without sleeping, so a frame never has to wait on the timer for its input; a switch waits until they are, see switchscreen */
void I_StartTic(void)
{

    if (!channel_wait(0))
        I_SafeExit(0);

    if (wanted != fullscreen)
        switchscreen(wanted);

    I_UpdateSound();

    if (mouse != page_state(mousetarget))
        findmouse();

    if (fullscreen && mouse)
        readmouse();

    readgamepad();

    while (eventtail != eventhead)
    {

        D_PostEvent(&events[eventtail]);

        eventtail = (eventtail + 1) % EVENTS;

    }

}

void I_UpdateVideoMode(void)
{

    if (fullscreen && !framebuffer)
        setmode();

    screens[0].not_on_heap = false;

    V_AllocScreens();
    R_InitBuffer(SCREENWIDTH, SCREENHEIGHT);
    R_ExecuteSetViewSize();
    V_SetPalette(0);
    loadpalettes();
    setscale();
    ST_SetResolution();
    AM_SetResolution();

}

/* a mem: file the wm shows in a window, made as large as the screen by writing its last pixel */
static unsigned int createscreen(void)
{

    unsigned int parent;
    unsigned int zero = 0;
    unsigned int i;

    screenwidth = SCREENWIDTH;
    screenheight = SCREENHEIGHT;
    screentarget = fs_auth("mem:");
    parent = (screentarget) ? fs_walk(screentarget, 0, "mem:") : 0;

    for (i = 0; i < SCREENS && parent && !screenid; i++)
    {

        cstring_write_fmt(screenname, 32, 0, "doomscreen%u\\0", &i);

        screenid = fs_create(screentarget, parent, RECORD_TYPE_NORMAL, screenname, cstring_length(screenname));

    }

    if (screenid && fs_write(screentarget, screenid, &zero, 4, screenwidth * screenheight * 4 - 4) == 4)
        screen = fs_mmap(screentarget, screenid, 0);

    return screen != 0;

}

static void showwindow(void)
{

    char *alfi = "root:data/doom/alfi/doom.alfi";

    channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= screen source \"mem:%s\" width \"%u\" height \"%u\"\n", screenname, &screenwidth, &screenheight);

}

static void shutdowngraphics(void)
{

    if (fullscreen)
        leavefullscreen();

    if (screen)
    {

        channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);
        fs_munmap(screentarget, screenid);

    }

    if (screenid)
        fs_remove(screentarget, fs_walk(screentarget, 0, "mem:"), screenid);

}

void I_InitGraphics(void)
{

    static int firsttime = 1;

    if (!firsttime)
        return;

    firsttime = 0;
    videotarget = channel_lookup(config_getstring("video-service"));
    keyboard = channel_lookup(config_getstring("keyboard-service"));

    if (!videotarget || !keyboard)
        I_Error("I_InitGraphics: could not find the video or keyboard service");

    mousetarget = channel_lookup(config_getstring("mouse-service"));
    mouse = page_state(mousetarget);
    gamepadtarget = channel_lookup(config_getstring("gamepad-service"));
    wm = channel_lookup(config_getstring("wm-service"));

    atexit(shutdowngraphics);
    keys_init(&keys, KEYS_LAYOUT_QWERTY_US, (void *)0);
    channel_bind(MESSAGE_TYPE_KEYPRESS, onkeypress);
    channel_bind(MESSAGE_TYPE_KEYRELEASE, onkeyrelease);
    channel_bind(MESSAGE_TYPE_WMKEYPRESS, onwmkeypress);
    channel_bind(MESSAGE_TYPE_WMKEYRELEASE, onwmkeyrelease);

    if (wm && createscreen())
        showwindow();
    else
        enterfullscreen();

    I_UpdateVideoMode();

}

