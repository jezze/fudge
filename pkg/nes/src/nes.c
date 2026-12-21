#include <fudge.h>
#include <abi.h>
#include "emulator.h"
#include "glue.h"

#define TICKRATE                        60
#define CATCHUP                         3
#define AUDIOCUSHION                    3
#define AUDIOLIMIT                      8
#define HELD_SPACE                      1
#define HELD_F5                         2
#define SCREENS                         16
#define SCREENSIZE                      (VISIBLE_DOTS * VISIBLE_SCANLINES * 4)
#define VOLUME_FULL                     100
#define KEYNAMES                        60
#define BUTTONS                         10
#define SAVEFRAMES                      120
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
    {"key-up", KEYS_KEY_CURSORUP, UP},
    {"key-down", KEYS_KEY_CURSORDOWN, DOWN},
    {"key-left", KEYS_KEY_CURSORLEFT, LEFT},
    {"key-right", KEYS_KEY_CURSORRIGHT, RIGHT},
    {"key-a", KEYS_KEY_J, BUTTON_A},
    {"key-b", KEYS_KEY_K, BUTTON_B},
    {"key-turbo-a", KEYS_KEY_H, TURBO_A},
    {"key-turbo-b", KEYS_KEY_L, TURBO_B},
    {"key-start", KEYS_KEY_ENTER, START},
    {"key-select", KEYS_KEY_RSHIFT, SELECT}
};

static Emulator emulator;
static struct keys keys;
static unsigned int *framebuffer;
static unsigned int fbwidth;
static unsigned int fbheight;
static unsigned int video;
static unsigned int audio;
static unsigned int keyboard;
static unsigned int timer;
static unsigned int wm;
static unsigned int config;
static unsigned int volume = VOLUME_FULL;
static unsigned int fullscreen;
static unsigned int wanted;
static unsigned int screentarget;
static unsigned int screenid;
static unsigned int *screen;
static char screenname[32];
static unsigned int rate;
static int audioahead;
static unsigned int counter;
static unsigned int ticks;
static unsigned int frames;
static unsigned int counting;
static unsigned int paused;
static unsigned int held;
static unsigned int started;
static unsigned char *saved;
static unsigned int savesize;
static char savepath[SAVEPATHSIZE];
static unsigned char audiobuffer[AUDIO_BUFF_SIZE * 4];
static unsigned int scaled[4096];

static unsigned int getbutton(unsigned int id)
{

    unsigned int i;

    for (i = 0; i < BUTTONS; i++)
    {

        if (buttons[i].key == id)
            return buttons[i].value;

    }

    return 0;

}

static void setbutton(unsigned int id, unsigned int pressed)
{

    unsigned int button = getbutton(id);

    if (button)
    {

        update_joypad(&emulator.mem.joy1, button, pressed);
        update_joypad(&emulator.mem.joy2, button, pressed);

        if ((emulator.mem.joy1.status & 0xC) == 0xC)
            reset_emulator(&emulator);

    }

}

static void flush(void)
{

    char *id = "screen";

    buffer_copy(screen, emulator.ppu.screen, SCREENSIZE);
    channel_sendtext(wm, MESSAGE_TYPE_WMFLUSH, id);

}

static void present(void)
{

    unsigned int scalew = fbwidth / VISIBLE_DOTS;
    unsigned int scaleh = fbheight / VISIBLE_SCANLINES;
    unsigned int scale = (scalew < scaleh) ? scalew : scaleh;
    unsigned int totw = VISIBLE_DOTS * scale;
    unsigned int toth = VISIBLE_SCANLINES * scale;
    unsigned int offx = (fbwidth - totw) / 2;
    unsigned int offy = (fbheight - toth) / 2;

    if (fullscreen)
    {

        if (framebuffer && scale && totw <= 4096)
        {

            struct message_videoflush videoflush;
            unsigned int y;

            for (y = 0; y < VISIBLE_SCANLINES; y++)
            {

                unsigned int *row = emulator.ppu.screen + y * VISIBLE_DOTS;
                unsigned int x;
                unsigned int i;

                for (x = 0; x < VISIBLE_DOTS; x++)
                {

                    for (i = 0; i < scale; i++)
                        scaled[x * scale + i] = row[x];

                }

                for (i = 0; i < scale; i++)
                    buffer_copy(framebuffer + (offy + y * scale + i) * fbwidth + offx, scaled, totw * 4);

            }

            videoflush.x = offx;
            videoflush.y = offy;
            videoflush.width = totw;
            videoflush.height = toth;

            channel_send(video, MESSAGE_TYPE_VIDEOFLUSH, sizeof (struct message_videoflush), &videoflush);

        }

    }

    else
    {

        if (screen)
            flush();

    }

}

static void sendaudio(short *samples, unsigned int count)
{

    if (audioahead <= (int)(rate / TICKRATE * AUDIOLIMIT))
    {

        unsigned int i;

        for (i = 0; i < count; i++)
        {

            short sample = (samples) ? samples[i] * (int)volume / VOLUME_FULL : 0;

            audiobuffer[i * 4] = sample;
            audiobuffer[i * 4 + 1] = sample >> 8;
            audiobuffer[i * 4 + 2] = sample;
            audiobuffer[i * 4 + 3] = sample >> 8;

        }

        channel_send(audio, MESSAGE_TYPE_DATA, count * 4, audiobuffer);

        audioahead += count;

    }

}

static void fillaudio(void)
{

    while (audioahead < (int)(rate / TICKRATE * AUDIOCUSHION))
        sendaudio(0, rate / TICKRATE);

}

static void ontimertick(struct message *message)
{

    struct message_timertick *timertick = message_validate(MESSAGE_TYPE_TIMERTICK, message->data, message->length);
    unsigned int elapsed;

    if (timertick)
    {

        if (!counting)
        {

            counter = timertick->counter;
            counting = 1;

        }

        elapsed = timertick->counter - counter;
        counter = timertick->counter;
        ticks += elapsed;

        if (audio)
        {

            audioahead -= elapsed * (rate / TICKRATE);

            if (audioahead < 0)
                audioahead = 0;

        }

    }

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

}

static void setupaudio(void)
{

    audio = channel_lookup(config_getstring("audio-service"));
    rate = 48000;

}

static void setupvideo(void)
{

    struct message_videoconf videoconf;
    struct message_videoinfo videoinfo;

    videoconf.width = config_getdecimal("width");
    videoconf.height = config_getdecimal("height");
    videoconf.bpp = config_getdecimal("bpp");

    channel_send(video, MESSAGE_TYPE_VIDEOCONF, sizeof (struct message_videoconf), &videoconf);
    if (channel_request(video, MESSAGE_TYPE_INFO, 0, 0, MESSAGE_TYPE_VIDEOINFO, sizeof (struct message_videoinfo), &videoinfo) && videoinfo.bpp == 4)
    {

        framebuffer = (unsigned int *)videoinfo.framebuffer;
        fbwidth = videoinfo.width;
        fbheight = videoinfo.height;

    }

}

static void releaseall(void)
{

    emulator.mem.joy1.status = 0;
    emulator.mem.joy2.status = 0;
    held = 0;

}

static void enterfullscreen(void)
{

    if (wm)
    {

        channel_request(wm, MESSAGE_TYPE_WMGRAB, 0, 0, MESSAGE_TYPE_WMACK, 0, 0);

    }

    setupvideo();
    releaseall();

    keys.mod = 0;
    fullscreen = 1;
    wanted = 1;

    channel_send(keyboard, MESSAGE_TYPE_LINK, 0, 0);

}

static void leavefullscreen(void)
{

    channel_send(keyboard, MESSAGE_TYPE_UNLINK, 0, 0);
    releaseall();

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
        fs_read_full(target, id, emulator.mapper.PRG_RAM, savesize, 0);

    buffer_copy(saved, emulator.mapper.PRG_RAM, savesize);

}

static void writesave(void)
{

    char *name = savepath + fs_dirlength(savepath);
    unsigned int target = fs_auth(savepath);
    unsigned int parent = (target) ? fs_walkparent(target, savepath) : 0;
    unsigned int id = (parent) ? fs_walk(target, 0, savepath) : 0;

    if (parent && !id)
        id = fs_create(target, parent, RECORD_TYPE_NORMAL, name, cstring_length(name));

    if (id && fs_write(target, id, emulator.mapper.PRG_RAM, savesize, 0) == savesize)
        buffer_copy(saved, emulator.mapper.PRG_RAM, savesize);

}

static void checksave(void)
{

    if (savesize && !buffer_match(saved, emulator.mapper.PRG_RAM, savesize))
        writesave();

}

static void run(void)
{

    unsigned int rateframes = (emulator.type == PAL) ? PAL_FRAME_RATE : NTSC_FRAME_RATE;

    while (channel_wait(0))
    {

        unsigned int due;

        if (wanted != fullscreen)
            switchscreen(wanted);

        due = ticks * rateframes / TICKRATE;

        if (paused || due - frames > CATCHUP)
            frames = (paused) ? due : due - 1;

        if (audio)
            fillaudio();

        if (frames < due)
        {

            run_frame(&emulator);

            if (audio)
                sendaudio(emulator.mixer.buff, emulator.mixer.index);

            emulator.mixer.index = 0;
            frames++;

            if (frames == due)
                present();

            if (!(frames % SAVEFRAMES))
                checksave();

        }

        else if (!channel_wait(MESSAGE_FLAG_BLOCK))
            break;

    }

}

static void press(unsigned int id, unsigned int mod)
{

    if (!screen || !(mod & KEYS_MOD_ALT) || (id != KEYS_KEY_F && id != KEYS_KEY_W))
    {

        switch (id)
        {

        case KEYS_KEY_SPACE:
            if (!(held & HELD_SPACE))
                paused = !paused;

            held |= HELD_SPACE;

            break;

        case KEYS_KEY_F5:
            if (!(held & HELD_F5))
                reset_emulator(&emulator);

            held |= HELD_F5;

            break;

        default:
            setbutton(id, 1);

            break;

        }

    }

    else
    {

        wanted = (id == KEYS_KEY_F);

    }

}

static void release(unsigned int id)
{

    switch (id)
    {

    case KEYS_KEY_SPACE:
        held &= ~HELD_SPACE;

        break;

    case KEYS_KEY_F5:
        held &= ~HELD_F5;

        break;

    default:
        setbutton(id, 0);

        break;

    }

}

static void onkeypress(struct message *message)
{

    struct message_keypress *keypress = message_validate(MESSAGE_TYPE_KEYPRESS, message->data, message->length);

    if (keypress)
    {

        unsigned int id = keys_getcode(&keys, keypress->scancode, keypress->locks);

        press(id, keys.mod);

    }

}

static void onkeyrelease(struct message *message)
{

    struct message_keyrelease *keyrelease = message_validate(MESSAGE_TYPE_KEYRELEASE, message->data, message->length);

    if (keyrelease)
    {

        release(keys_getcode(&keys, keyrelease->scancode, keyrelease->locks));

    }

}

static void onwmkeypress(struct message *message)
{

    struct message_wmkeypress *wmkeypress = message_validate(MESSAGE_TYPE_WMKEYPRESS, message->data, message->length);

    if (wmkeypress)
    {

        if (!fullscreen)
            press(wmkeypress->id, wmkeypress->keymod);

    }

}

static void onwmkeyrelease(struct message *message)
{

    struct message_wmkeyrelease *wmkeyrelease = message_validate(MESSAGE_TYPE_WMKEYRELEASE, message->data, message->length);

    if (wmkeyrelease)
    {

        if (!fullscreen)
            release(wmkeyrelease->id);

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

        cstring_write_fmt(screenname, 32, 0, "nesscreen%u\\0", &i);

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

static void showwindow(char *path)
{

    char *alfi = "root:data/nes/alfi/nes.alfi";
    unsigned int width = VISIBLE_DOTS;
    unsigned int height = VISIBLE_SCANLINES;

    channel_send(wm, MESSAGE_TYPE_WMRENDERFILE, cstring_length_zero(alfi), alfi);
    channel_send_fmt(wm, MESSAGE_TYPE_DATA, "= window label \"NES (%s)\"\n= screen source \"mem:%s\" width \"%u\" height \"%u\"\n", path + fs_dirlength(path), screenname, &width, &height);

}

static unsigned int load(unsigned int source, struct message_path *rom)
{

    char *path = rom->path;
    unsigned int target = rom->target;
    unsigned int id = rom->id;
    struct record record;

    if (id && fs_stat(target, id, &record))
    {

        ROMData data;

        data.rom_name = path;
        data.rom_size = record.size;
        data.rom = malloc(record.size);

        if (data.rom && fs_read_full(target, id, data.rom, record.size, 0) == record.size)
        {

            if (init_emulator(&emulator, &data, (audio) ? rate : 48000) >= 0)
            {

                if ((data.rom[6] & 0x02) && emulator.mapper.PRG_RAM)
                {

                    saved = malloc(emulator.mapper.RAM_size);

                    if (saved)
                    {

                        savesize = emulator.mapper.RAM_size;

                        setsavepath(path);
                        readsave();

                    }

                }

            }

            else
            {

                unsigned int mapper = emulator.mapper.mapper_num;

                channel_notify(source, MESSAGE_NOTIFY_ERROR, "Not a supported NES ROM (mapper %u): %s\n", &mapper, path);

                return 0;

            }

        }

        else
        {

            channel_notify(source, MESSAGE_NOTIFY_ERROR, "Could not read: %s\n", path);

            return 0;

        }

    }

    else
    {

        channel_notify(source, MESSAGE_NOTIFY_ERROR, "Path not found: %s\n", path);

        return 0;

    }

    return 1;

}

static void onpath(struct message *message)
{

    struct message_path *path = message_validate(MESSAGE_TYPE_PATH, message->data, message->length);

    if (path && !started)
    {

        started = 1;
        timer = channel_lookup(config_getstring("timer-service"));
        keyboard = channel_lookup(config_getstring("keyboard-service"));
        video = channel_lookup(config_getstring("video-service"));
        wm = channel_lookup(config_getstring("wm-service"));
        config = channel_lookup(config_getstring("config-service"));

        readconfig();

        if (keyboard && timer && video)
        {

            if (port_init())
            {

                setupaudio();

                if (load(message->source, path))
                {

                    channel_bind(MESSAGE_TYPE_TIMERTICK, ontimertick);
                    channel_bind(MESSAGE_TYPE_KEYPRESS, onkeypress);
                    channel_bind(MESSAGE_TYPE_KEYRELEASE, onkeyrelease);
                    channel_bind(MESSAGE_TYPE_WMKEYPRESS, onwmkeypress);
                    channel_bind(MESSAGE_TYPE_WMKEYRELEASE, onwmkeyrelease);

                    if (wm && createscreen())
                        showwindow(path->path);
                    else
                        enterfullscreen();

                    if (config)
                        channel_send(config, MESSAGE_TYPE_LINK, cstring_length("nes"), "nes");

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

                }

                destroyscreen();
                port_destroy();

            }

            else
            {

                channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "No mem: file could be mapped\n");

            }

        }

        else
        {

            channel_notify(message->source, MESSAGE_NOTIFY_ERROR, "Could not find the keyboard, timer or video service\n");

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

