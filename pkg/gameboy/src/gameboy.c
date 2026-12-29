#include <fudge.h>
#include <abi.h>
#include "cpu.h"
#include "audio.h"
#include "video.h"

#define SCREENS                         16
#define SCREENSIZE                      (LCD_WIDTH * LCD_HEIGHT * 4)
#define VOLUME_FULL                     100
#define KEYNAMES                        60
#define BUTTONS                         8
#define RAMSIZES                        6
#define SAVEFRAMES                      120
#define CATCHUP                         4
#define SAVEPATHSIZE                    (MESSAGE_PATHSIZE + 8)

struct keyname
{

    unsigned int key;
    char *name;

};

struct button
{

    char *option;
    unsigned int fallback;
    unsigned int value;
    unsigned int key;

};

static struct keyname keynames[KEYNAMES] = {
    {KEYS_KEY_A, "a"},
    {KEYS_KEY_B, "b"},
    {KEYS_KEY_C, "c"},
    {KEYS_KEY_D, "d"},
    {KEYS_KEY_E, "e"},
    {KEYS_KEY_F, "f"},
    {KEYS_KEY_G, "g"},
    {KEYS_KEY_H, "h"},
    {KEYS_KEY_I, "i"},
    {KEYS_KEY_J, "j"},
    {KEYS_KEY_K, "k"},
    {KEYS_KEY_L, "l"},
    {KEYS_KEY_M, "m"},
    {KEYS_KEY_N, "n"},
    {KEYS_KEY_O, "o"},
    {KEYS_KEY_P, "p"},
    {KEYS_KEY_Q, "q"},
    {KEYS_KEY_R, "r"},
    {KEYS_KEY_S, "s"},
    {KEYS_KEY_T, "t"},
    {KEYS_KEY_U, "u"},
    {KEYS_KEY_V, "v"},
    {KEYS_KEY_W, "w"},
    {KEYS_KEY_X, "x"},
    {KEYS_KEY_Y, "y"},
    {KEYS_KEY_Z, "z"},
    {KEYS_KEY_1, "1"},
    {KEYS_KEY_2, "2"},
    {KEYS_KEY_3, "3"},
    {KEYS_KEY_4, "4"},
    {KEYS_KEY_5, "5"},
    {KEYS_KEY_6, "6"},
    {KEYS_KEY_7, "7"},
    {KEYS_KEY_8, "8"},
    {KEYS_KEY_9, "9"},
    {KEYS_KEY_0, "0"},
    {KEYS_KEY_ENTER, "enter"},
    {KEYS_KEY_SPACE, "space"},
    {KEYS_KEY_BACKSPACE, "backspace"},
    {KEYS_KEY_TAB, "tab"},
    {KEYS_KEY_LSHIFT, "lshift"},
    {KEYS_KEY_RSHIFT, "rshift"},
    {KEYS_KEY_LCONTROL, "lcontrol"},
    {KEYS_KEY_RCONTROL, "rcontrol"},
    {KEYS_KEY_LALT, "lalt"},
    {KEYS_KEY_RALT, "ralt"},
    {KEYS_KEY_CURSORUP, "cursorup"},
    {KEYS_KEY_CURSORDOWN, "cursordown"},
    {KEYS_KEY_CURSORLEFT, "cursorleft"},
    {KEYS_KEY_CURSORRIGHT, "cursorright"},
    {KEYS_KEY_HOME, "home"},
    {KEYS_KEY_END, "end"},
    {KEYS_KEY_PAGEUP, "pageup"},
    {KEYS_KEY_PAGEDOWN, "pagedown"},
    {KEYS_KEY_INSERT, "insert"},
    {KEYS_KEY_DELETE, "delete"},
    {KEYS_KEY_COMMA, "comma"},
    {KEYS_KEY_PERIOD, "period"},
    {KEYS_KEY_SLASH, "slash"},
    {KEYS_KEY_SEMICOLON, "semicolon"}
};

static struct button buttons[BUTTONS] = {
    {"key-up", KEYS_KEY_CURSORUP, JOYPAD_UP},
    {"key-down", KEYS_KEY_CURSORDOWN, JOYPAD_DOWN},
    {"key-left", KEYS_KEY_CURSORLEFT, JOYPAD_LEFT},
    {"key-right", KEYS_KEY_CURSORRIGHT, JOYPAD_RIGHT},
    {"key-a", KEYS_KEY_Z, JOYPAD_A},
    {"key-b", KEYS_KEY_X, JOYPAD_B},
    {"key-start", KEYS_KEY_ENTER, JOYPAD_START},
    {"key-select", KEYS_KEY_BACKSPACE, JOYPAD_SELECT}
};

static unsigned char rom[0x80000];
static unsigned char cart_ram[0x20000];
static unsigned char saved[0x20000];
static unsigned int savesize;
static unsigned int saveframes;
static char savepath[SAVEPATHSIZE];
static unsigned int *framebuffer;
static unsigned int w, h, scalew, scaleh, totw, toth, offx, offy;
static struct keys keys;
static char path[128];
static struct gb_s gb;
static unsigned int audio;
static unsigned int video;
static unsigned int keyboard;
static unsigned int timer;
static unsigned int counter;
static unsigned int wm;
static unsigned int config;
static unsigned int volume = VOLUME_FULL;
static unsigned int fullscreen;
static unsigned int wanted;
static unsigned int screentarget;
static unsigned int screenid;
static unsigned int *screen;
static char screenname[32];
static short sound[AUDIO_SAMPLES * 2];
static unsigned char sounddata[AUDIO_SAMPLES * 4];

static unsigned char gb_rom_read(struct gb_s *gb, const unsigned int addr)
{

    return rom[addr];

}

static unsigned char gb_cart_ram_read(struct gb_s *gb, const unsigned int addr)
{

    return cart_ram[addr];

}

static void gb_cart_ram_write(struct gb_s *gb, const unsigned int addr, const unsigned char val)
{

    cart_ram[addr] = val;

}

static unsigned int getsavesize(void)
{

    static const unsigned int sizes[RAMSIZES] = {0x00, 0x800, 0x2000, 0x8000, 0x20000, 0x10000};

    switch (rom[0x0147])
    {

    case 0x03:
    case 0x09:
    case 0x10:
    case 0x13:
    case 0x1B:
    case 0x1E:
        return (rom[0x0149] < RAMSIZES) ? sizes[rom[0x0149]] : 0;

    }

    return 0;

}

static void setsavepath(char *path)
{

    unsigned int length = cstring_length(path);
    unsigned int dot = length;
    unsigned int i;

    for (i = fs_dirlength(path); i < length; i++)
    {

        if (path[i] == '.')
            dot = i;

    }

    cstring_write_fmt(savepath, SAVEPATHSIZE, 0, "%w.sav\\0", path, &dot);

}

static void readsave(void)
{

    unsigned int target = fs_auth(savepath);
    unsigned int id = (target) ? fs_walk(target, 0, savepath) : 0;

    if (id)
        fs_read_full(target, id, cart_ram, savesize, 0);

    buffer_copy(saved, cart_ram, savesize);

}

static void writesave(void)
{

    char *name = savepath + fs_dirlength(savepath);
    unsigned int target = fs_auth(savepath);
    unsigned int parent = (target) ? fs_walkparent(target, savepath) : 0;
    unsigned int id = (parent) ? fs_walk(target, 0, savepath) : 0;

    if (parent && !id)
        id = fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

    if (id && fs_write(target, id, cart_ram, savesize, 0) == savesize)
        buffer_copy(saved, cart_ram, savesize);

}

static void checksave(void)
{

    if (savesize && !buffer_match(saved, cart_ram, savesize))
        writesave();

}

static void gb_error(struct gb_s *gb, const enum gb_error_e gb_err, const unsigned short val)
{

}

static void flush(void)
{

    char *id = "screen";

    video_render(screen, LCD_WIDTH, 1, 1, LCD_WIDTH, LCD_HEIGHT, 0, 0);
    channel_sendtext(wm, MESSAGE_TYPE_WMFLUSH, id);

}

static void setbutton(unsigned int id, unsigned int pressed)
{

    unsigned char mask = 0;
    unsigned int i;

    for (i = 0; i < BUTTONS; i++)
    {

        if (buttons[i].key == id)
            mask = buttons[i].value;

    }

    if (pressed)
        gb.direct.joypad &= ~mask;
    else
        gb.direct.joypad |= mask;

}

static void runframe(void)
{

    gb_run_frame(&gb);

    if (++saveframes == SAVEFRAMES)
    {

        saveframes = 0;

        checksave();

    }

    if (audio)
    {

        unsigned int i;

        audio_render(sound);

        for (i = 0; i < AUDIO_SAMPLES * 2; i++)
        {

            short sample = sound[i] * (int)volume / VOLUME_FULL;

            sounddata[i * 2] = sample;
            sounddata[i * 2 + 1] = sample >> 8;

        }

        channel_send(audio, MESSAGE_TYPE_DATA, AUDIO_SAMPLES * 4, sounddata);

    }

}

static void ontick(void)
{

    struct timer_state *state = page_state(timer);

    if (state)
    {

        unsigned int elapsed = state->counter - counter;

        counter += elapsed;

        if (elapsed > CATCHUP)
            elapsed = 1;

        while (elapsed--)
            runframe();

        if (fullscreen && framebuffer)
        {

            struct message_videoflush videoflush;

            video_render(framebuffer, w, scalew, scaleh, totw, toth, offx, offy);

            videoflush.x = offx;
            videoflush.y = offy;
            videoflush.width = totw;
            videoflush.height = toth;

            channel_send(video, MESSAGE_TYPE_VIDEOFLUSH, sizeof (struct message_videoflush), &videoflush);

        }

        if (!fullscreen && screen)
            flush();

    }

}

static void setupvideo(void)
{

    struct message_videoconf videoconf;
    struct video_state *state;

    videoconf.width = config_getdecimal("width");
    videoconf.height = config_getdecimal("height");
    videoconf.bpp = config_getdecimal("bpp");

    channel_send(video, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &videoconf);

    state = page_state(video);

    if (state && state->framebuffer && state->bpp == 4)
    {

        framebuffer = (unsigned int *)(unsigned long)state->framebuffer;
        w = state->width;
        h = state->height;
        scalew = state->width / LCD_WIDTH;
        scaleh = state->height / LCD_HEIGHT;
        totw = LCD_WIDTH * scalew;
        toth = LCD_HEIGHT * scaleh;
        offx = (w - totw) / 2;
        offy = (h - toth) / 2;

    }

}

static void enterfullscreen(void)
{

    if (wm)
    {

        channel_request(wm, MESSAGE_TYPE_WMGRAB, 0, 0, MESSAGE_TYPE_WMACK, 0, 0);

    }

    setupvideo();

    gb.direct.joypad = 0xFF;
    keys.mod = 0;
    fullscreen = 1;
    wanted = 1;

    channel_send(keyboard, MESSAGE_TYPE_LINK, 0, 0);

}

static void leavefullscreen(void)
{

    channel_send(keyboard, MESSAGE_TYPE_UNLINK, 0, 0);

    gb.direct.joypad = 0xFF;
    framebuffer = 0;
    fullscreen = 0;
    wanted = 0;

    if (wm)
    {

        channel_request(wm, MESSAGE_TYPE_WMUNGRAB, 0, 0, MESSAGE_TYPE_WMACK, 0, 0);

    }

}

static void switchscreen(unsigned int on)
{

    channel_send(timer, MESSAGE_TYPE_UNLINK, 0, 0);

    if (on)
        enterfullscreen();
    else
        leavefullscreen();

    channel_send(timer, MESSAGE_TYPE_LINK, 0, 0);

}

static void run(void)
{

    while (channel_wait(0))
    {

        if (wanted != fullscreen)
            switchscreen(wanted);

        if (!channel_wait(MESSAGE_FLAG_BLOCK))
            break;

    }

}

static void press(unsigned int id, unsigned int mod)
{

    if (screen && (mod & KEYS_MOD_ALT) && (id == KEYS_KEY_F || id == KEYS_KEY_W))
        wanted = (id == KEYS_KEY_F);
    else
        setbutton(id, 1);

}

static void onkeypress(struct message *message)
{

    struct message_keypress *keypress = message_validate(message);

    if (keypress)
    {

        unsigned int id = keys_getcode(&keys, keypress->scancode, keypress->locks);

        press(id, keys.mod);

    }

}

static void onkeyrelease(struct message *message)
{

    struct message_keyrelease *keyrelease = message_validate(message);

    if (keyrelease)
    {

        setbutton(keys_getcode(&keys, keyrelease->scancode, keyrelease->locks), 0);

    }

}

static void onwmkeypress(struct message *message)
{

    struct message_wmkeypress *wmkeypress = message_validate(message);

    if (wmkeypress)
    {

        if (!fullscreen)
            press(wmkeypress->id, wmkeypress->keymod);

    }

}

static void onwmkeyrelease(struct message *message)
{

    struct message_wmkeyrelease *wmkeyrelease = message_validate(message);

    if (wmkeyrelease)
    {

        if (!fullscreen)
            setbutton(wmkeyrelease->id, 0);

    }

}

static void load(unsigned int target, unsigned int id)
{

    fs_read_full(target, id, rom, 0x80000, 0);
    gb_init(&gb, &gb_rom_read, &gb_cart_ram_read, &gb_cart_ram_write, &gb_error);
    audio_init();

    savesize = getsavesize();

    if (savesize)
        readsave();

}

static unsigned int findkey(char *name, unsigned int fallback)
{

    unsigned int i;

    for (i = 0; i < KEYNAMES; i++)
    {

        if (cstring_match(name, keynames[i].name))
            return keynames[i].key;

    }

    return fallback;

}

static void readconfig(void)
{

    unsigned int i;

    volume = (cstring_length(config_getstring("volume"))) ? config_getdecimal("volume") : VOLUME_FULL;

    if (volume > VOLUME_FULL)
        volume = VOLUME_FULL;

    if (cstring_match(config_getstring("enabled"), "off"))
        volume = 0;

    for (i = 0; i < BUTTONS; i++)
        buttons[i].key = findkey(config_getstring(buttons[i].option), buttons[i].fallback);

}

static void onconfig(struct message *message)
{

    readconfig();

}

static void onchange(struct message *message)
{

    if (message->source == config)
        channel_send(config, MESSAGE_TYPE_QUERYREQUEST, 0, 0);
    else if (message->source == timer)
        ontick();

}

static void setupaudio(void)
{

    audio = channel_lookup(config_getstring("audio-service"));

    if (audio)
    {

        unsigned int i;

        buffer_clear(sound, sizeof (sound));

        for (i = 0; i < 3; i++)
            channel_send(audio, MESSAGE_TYPE_DATA, sizeof (sound), sound);

    }

}

static unsigned int createscreen(void)
{

    unsigned int parent;
    unsigned int zero = 0;
    unsigned int i;

    screentarget = fs_auth("mem:");
    parent = (screentarget) ? fs_walk(screentarget, 0, "mem:") : 0;

    for (i = 0; i < SCREENS && parent && !screenid; i++)
    {

        cstring_write_fmt(screenname, 32, 0, "gameboyscreen%u\\0", &i);

        screenid = fs_create(screentarget, parent, RECORD_TYPE_NORMAL, screenname, cstring_length(screenname));

    }

    if (screenid && fs_write(screentarget, screenid, &zero, 4, SCREENSIZE - 4) == 4)
        screen = fs_mmap(screentarget, screenid, 0);

    return screen != 0;

}

static void destroyscreen(void)
{

    if (screen)
        fs_munmap(screentarget, screenid);

    if (screenid)
        fs_remove(screentarget, fs_walk(screentarget, 0, "mem:"), screenid);

}

static void showwindow(void)
{

    char *alfi = "root:data/gameboy/alfi/gameboy.alfi";
    unsigned int width = LCD_WIDTH;
    unsigned int height = LCD_HEIGHT;

    channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"Gameboy (%s)\"\n= screen source \"mem:%s\" width \"%u\" height \"%u\"\n", path + fs_dirlength(path), screenname, &width, &height);

}

static void onpath(struct message *message)
{

    struct message_path *argument = message_validate(message);

    if (argument && !path[0])
    {

        keyboard = channel_lookup(config_getstring("keyboard-service"));
        timer = channel_lookup(config_getstring("timer-service"));
        video = channel_lookup(config_getstring("video-service"));
        wm = channel_lookup(config_getstring("wm-service"));
        config = channel_lookup(config_getstring("config-service"));

        readconfig();
        buffer_write(path, 128, argument->path, cstring_length_zero(argument->path), 0);

        if (keyboard && timer && video)
        {

            if (argument->id)
            {

                setupaudio();
                setsavepath(argument->path);
                load(argument->target, argument->id);
                channel_bind(MESSAGE_TYPE_KEYPRESS, onkeypress);
                channel_bind(MESSAGE_TYPE_KEYRELEASE, onkeyrelease);
                channel_bind(MESSAGE_TYPE_WMKEYPRESS, onwmkeypress);
                channel_bind(MESSAGE_TYPE_WMKEYRELEASE, onwmkeyrelease);

                if (wm && createscreen())
                    showwindow();
                else
                    enterfullscreen();

                if (config)
                    channel_send(config, MESSAGE_TYPE_LINK, cstring_length("gameboy"), "gameboy");

                channel_send(timer, MESSAGE_TYPE_LINK, 0, 0);
                run();
                channel_send(timer, MESSAGE_TYPE_UNLINK, 0, 0);
                checksave();

                if (config)
                    channel_send(config, MESSAGE_TYPE_UNLINK, 0, 0);

                if (fullscreen)
                    leavefullscreen();

                if (screen)
                    channel_send(wm, MESSAGE_TYPE_WMUNMAP, 0, 0);

                destroyscreen();

            }

        }

    }

}

void init(void)
{

    keys_init(&keys, KEYS_LAYOUT_QWERTY_US, (void *)0);
    channel_bind(MESSAGE_TYPE_CHANGE, onchange);
    channel_bind(MESSAGE_TYPE_CONFIG, onconfig);
    channel_bind(MESSAGE_TYPE_PATH, onpath);

}

