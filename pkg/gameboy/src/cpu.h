#define ENABLE_AUDIO 1
#define ENABLE_VIDEO 1

#define WRAM_SIZE                       0x2000
#define VRAM_SIZE                       0x2000
#define HRAM_SIZE                       0x0100
#define OAM_SIZE                        0x00A0
#define RTC_SIZE                        5
#define RTC_SEC                         0
#define RTC_MIN                         1
#define RTC_HOUR                        2
#define RTC_YDAY                        3
#define RTC_HIGH                        4
#define TAC_RATE                        0x03
#define TAC_ENABLE                      0x04
#define JOYPAD_A                        0x01
#define JOYPAD_B                        0x02
#define JOYPAD_SELECT                   0x04
#define JOYPAD_START                    0x08
#define JOYPAD_RIGHT                    0x10
#define JOYPAD_LEFT                     0x20
#define JOYPAD_UP                       0x40
#define JOYPAD_DOWN                     0x80

struct tm
{

    unsigned int tm_sec;
    unsigned int tm_min;
    unsigned int tm_hour;
    unsigned int tm_yday;

};

enum gb_init_error_e
{

    GB_INIT_NO_ERROR,
    GB_INIT_CARTRIDGE_UNSUPPORTED,
    GB_INIT_INVALID_CHECKSUM

};

enum lcd_mode_e
{

    LCD_HBLANK = 0,
    LCD_VBLANK = 1,
    LCD_SEARCH_OAM = 2,
    LCD_TRANSFER = 3

};

enum gb_error_e
{

    GB_UNKNOWN_ERROR,
    GB_INVALID_OPCODE,
    GB_INVALID_READ,
    GB_INVALID_WRITE,
    GB_INVALID_MAX

};

struct cpu_flags_s
{

    unsigned int z : 1;
    unsigned int n : 1;
    unsigned int h : 1;
    unsigned int c : 1;

};

struct cpu_registers_s
{

    unsigned char a;
    struct cpu_flags_s f_bits;
    unsigned char b;
    unsigned char c;
    unsigned char d;
    unsigned char e;
    unsigned char h;
    unsigned char l;
    unsigned short sp;
    unsigned short pc;

};

struct gb_registers_s
{

    unsigned char TIMA, TMA, DIV;
    unsigned char TAC;
    unsigned char LCDC;
    unsigned char STAT;
    unsigned char SCY;
    unsigned char SCX;
    unsigned char LY;
    unsigned char LYC;
    unsigned char DMA;
    unsigned char BGP;
    unsigned char OBP0;
    unsigned char OBP1;
    unsigned char WY;
    unsigned char WX;
    unsigned char P1;
    unsigned char SB;
    unsigned char SC;
    unsigned char IF;
    unsigned char IE;

};

struct count_s
{

    unsigned int lcd_count;
    unsigned int div_count;
    unsigned int tima_count;
    unsigned int serial_count;

};

struct gb_s
{

    unsigned char (*gb_rom_read)(struct gb_s*, const unsigned int addr);
    unsigned char (*gb_cart_ram_read)(struct gb_s*, const unsigned int addr);
    void (*gb_cart_ram_write)(struct gb_s*, const unsigned int addr, const unsigned char val);
    void (*gb_error)(struct gb_s*, const enum gb_error_e, const unsigned short val);
    unsigned char (*gb_serial_transfer)(struct gb_s*, const unsigned char);

    unsigned int gb_halt : 1;
    unsigned int gb_ime : 1;
    unsigned int gb_bios_enable : 1;
    unsigned int gb_frame : 1;
    unsigned int lcd_mode : 2;

    unsigned char mbc;
    unsigned char cart_ram;
    unsigned short num_rom_banks;
    unsigned char num_ram_banks;
    unsigned char selected_rom_bank;
    unsigned char cart_ram_bank;
    unsigned char enable_cart_ram;
    unsigned char cart_mode_select;

    unsigned char cart_rtc[RTC_SIZE];

    struct cpu_registers_s cpu_reg;
    struct gb_registers_s gb_reg;
    struct count_s counter;
    unsigned char wram[WRAM_SIZE];
    unsigned char vram[VRAM_SIZE];
    unsigned char hram[HRAM_SIZE];
    unsigned char oam[OAM_SIZE];

    struct
    {

        unsigned char bg_palette[4];
        unsigned char sp_palette[8];
        unsigned char window_clear;
        unsigned char WY;
        unsigned int frame_skip_count : 1;
        unsigned int interlace_count : 1;

    } display;

    struct
    {

        unsigned int interlace : 1;
        unsigned int frame_skip : 1;
        unsigned char joypad;

    } direct;

};

void gb_tick_rtc(struct gb_s *gb);
void gb_set_rtc(struct gb_s *gb, const struct tm * const time);
enum gb_init_error_e gb_init(struct gb_s *gb, unsigned char (*gb_rom_read)(struct gb_s*, const unsigned int), unsigned char (*gb_cart_ram_read)(struct gb_s*, const unsigned int), void (*gb_cart_ram_write)(struct gb_s*, const unsigned int, const unsigned char), void (*gb_error)(struct gb_s*, const enum gb_error_e, const unsigned short));
void gb_reset(struct gb_s *gb);
void gb_run_frame(struct gb_s *gb);
void gb_init_serial(struct gb_s *gb, unsigned char (*gb_serial_transfer)(struct gb_s*, const unsigned char));
