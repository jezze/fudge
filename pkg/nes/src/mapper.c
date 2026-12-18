#include "port.h"

#include "mapper.h"
#include "emulator.h"
#include "utils.h"

static int select_mapper(Mapper *mapper);
static void set_mapping(Mapper *mapper, uint16_t tl, uint16_t tr, uint16_t bl, uint16_t br);

static uint8_t read_PRG(Mapper *mapper, uint16_t address);
static void write_PRG(Mapper *mapper, uint16_t address, uint8_t value);
static uint8_t read_CHR(Mapper *mapper, uint16_t address);
static void write_CHR(Mapper *mapper, uint16_t address, uint8_t value);
static uint8_t read_ROM(Mapper *mapper, uint16_t address);
static void write_ROM(Mapper *mapper, uint16_t address, uint8_t value);
static void set_bus(Mapper * mapper, uint16_t addr);

static int select_mapper(Mapper *mapper) {
    mapper->read_PRG = read_PRG;
    mapper->write_PRG = write_PRG;
    mapper->read_CHR = read_CHR;
    mapper->write_CHR = write_CHR;
    mapper->read_ROM = read_ROM;
    mapper->write_ROM = write_ROM;
    mapper->set_bus = set_bus;
    mapper->clamp = (mapper->PRG_banks * 0x4000) - 1;
    mapper->PRG_RAM_clamp = mapper->RAM_size - 1;

    switch (mapper->mapper_num) {
        case 0: return 0;
        case 1: return load_MMC1(mapper);
        case 2: return load_UXROM(mapper);
        case 3: return load_CNROM(mapper);
        case 4: return load_MMC3(mapper);
        case 7: return load_AOROM(mapper);
        case 11: return load_colordreams(mapper);
        case 13: return load_CPROM(mapper);
        case 46: return load_colordreams46(mapper);
        case 66: return load_GNROM(mapper);
        case 75: return load_VRC1(mapper);
        case 94: return load_UN1ROM(mapper);
        case 180: return load_mapper180(mapper);
        case 185: return load_mapper185(mapper);
        default:
            return -1;
    }
}

static void set_mapping(Mapper *mapper, uint16_t tl, uint16_t tr, uint16_t bl, uint16_t br) {
    mapper->name_table_map[0] = tl;
    mapper->name_table_map[1] = tr;
    mapper->name_table_map[2] = bl;
    mapper->name_table_map[3] = br;
}

void set_mirroring(Mapper *mapper, Mirroring mirroring) {
    if (mirroring == mapper->mirroring)
        return;
    switch (mirroring) {
        case HORIZONTAL:
            set_mapping(mapper, 0, 0, 0x400, 0x400);
            break;
        case VERTICAL:
            set_mapping(mapper, 0, 0x400, 0, 0x400);
            break;
        case ONE_SCREEN_LOWER:
        case ONE_SCREEN:
            set_mapping(mapper, 0, 0, 0, 0);
            break;
        case ONE_SCREEN_UPPER:
            set_mapping(mapper, 0x400, 0x400, 0x400, 0x400);
            break;
        case FOUR_SCREEN:
            set_mapping(mapper, 0, 0x400, 0x800, 0xC00);
            break;
        default:
            set_mapping(mapper, 0, 0, 0, 0);
    }
    mapper->mirroring = mirroring;
}

static void set_bus(Mapper * mapper, uint16_t addr) {
}

static uint8_t read_ROM(Mapper *mapper, uint16_t address) {
    if (address < 0x6000) {
        return mapper->emulator->mem.bus;
    }
    if (address < 0x8000) {
        if (mapper->PRG_RAM != NULL)
            return mapper->PRG_RAM[(address - 0x6000) & mapper->PRG_RAM_clamp];

        return mapper->emulator->mem.bus;
    }

    return mapper->read_PRG(mapper, address);
}

static void write_ROM(Mapper *mapper, uint16_t address, uint8_t value) {
    if (address < 0x6000) {
        return;
    }

    if (address < 0x8000) {
        if (mapper->PRG_RAM != NULL)
            mapper->PRG_RAM[(address - 0x6000) & mapper->PRG_RAM_clamp] = value;
        return;
    }

    mapper->write_PRG(mapper, address, value);
}

static uint8_t read_PRG(Mapper *mapper, uint16_t address) {
    return mapper->PRG_ROM[(address - 0x8000) & mapper->clamp];
}

static void write_PRG(Mapper *mapper, uint16_t address, uint8_t value) {
}

static uint8_t read_CHR(Mapper *mapper, uint16_t address) {
    return mapper->CHR_ROM[address];
}

static void write_CHR(Mapper *mapper, uint16_t address, uint8_t value) {
    if (!mapper->CHR_RAM_size) {
        return;
    }
    mapper->CHR_ROM[address] = value;
}

int load_data(ROMData *rom_data, Mapper *mapper) {
    const uint8_t *header;
    size_t offset;
    uint8_t mapnum;
    uint8_t last_4_zeros;
    size_t i;
    Mirroring mirroring;
    memset(mapper, 0, sizeof(Mapper));
    header = rom_data->rom;
    offset = INES_HEADER_SIZE;

    if (rom_data->rom_size < INES_HEADER_SIZE || strncmp((char *) header, "NES\x1A", 4) != 0) {
        return -1;
    }

    mapnum = header[7] & 0x0C;
    if (mapnum == 0x08) {
        mapper->format = NES2;
    }

    last_4_zeros = 1;
    for (i = 12; i < INES_HEADER_SIZE; i++) {
        if (header[i] != 0) {
            last_4_zeros = 0;
            break;
        }
    }

    if (mapnum == 0x00 && last_4_zeros) {
        mapper->format = INES;
    } else if (mapnum == 0x04) {
        mapper->format = ARCHAIC_INES;
    } else if (mapnum != 0x08) {
        mapper->format = ARCHAIC_INES;
    }

    mapper->PRG_banks = header[4];
    mapper->CHR_banks = header[5];

    if (header[6] & BIT_2) {
        return -1;
    }

    if (header[6] & BIT_3) {
        mirroring = FOUR_SCREEN;
    } else if (header[6] & BIT_0) {
        mirroring = VERTICAL;
    } else {
        mirroring = HORIZONTAL;
    }
    mapper->mapper_num = (header[6] & 0xF0) >> 4;
    mapper->type = NTSC;

    if (mapper->format == INES) {
        mapper->mapper_num |= header[7] & 0xF0;
        mapper->RAM_banks = header[8];

        if (mapper->RAM_banks) {
            mapper->RAM_size = 0x2000 * mapper->RAM_banks;
        }

        if (header[9] & 1) {
            mapper->type = PAL;
        } else {
            mapper->type = NTSC;
        }
    } else if (mapper->format == NES2) {
        mapper->mapper_num |= header[7] & 0xF0;
        mapper->mapper_num |= ((header[8] & 0xf) << 8);
        mapper->submapper = header[8] >> 4;

        mapper->PRG_banks |= ((header[9] & 0x0f) << 8);
        mapper->CHR_banks |= ((header[9] & 0xf0) << 4);

        if (header[10] & 0xf)
            mapper->RAM_size = (64 << (header[10] & 0xf));
        if (header[10] & 0xf0)
            mapper->RAM_size += (64 << ((header[10] & 0xf0) >> 4));

        if (header[11] & 0xf)
            mapper->CHR_RAM_size = (64 << (header[11] & 0xf));
        if (header[11] & 0xf0)
            mapper->CHR_RAM_size += (64 << ((header[11] & 0xf0) >> 4));

        switch (header[12] & 0x3) {
            case 0:
                mapper->type = NTSC;
                break;
            case 1:
                mapper->type = PAL;
                break;
            case 2:
                mapper->type = DUAL;
                break;
            case 3:
                mapper->type = DENDY;
                return -1;
            default:
                break;
        }
    }

    if (!mapper->RAM_banks && mapper->format != NES2) {
        mapper->RAM_size = 0x2000;
    }

    if (mapper->RAM_size) {
        mapper->PRG_RAM = malloc(mapper->RAM_size);
        memset(mapper->PRG_RAM, 0, mapper->RAM_size);
    }

    if (mapper->format != NES2) {
        if (!mapper->CHR_banks) {
            mapper->CHR_RAM_size = 0x2000;
        }

        if (rom_data->rom_name != NULL) {
            if (strstr(rom_data->rom_name, "(E)") != NULL && mapper->type == NTSC) {
                mapper->type = PAL;
            }
        }
    }


    if (rom_data->rom_size < offset + 0x4000 * mapper->PRG_banks + 0x2000 * mapper->CHR_banks) {
        return -1;
    }

    mapper->PRG_ROM = rom_data->rom + offset;
    offset += 0x4000 * mapper->PRG_banks;

    if (mapper->CHR_banks) {
        mapper->CHR_ROM = rom_data->rom + offset;
    } else {
        if (!mapper->CHR_RAM_size) {
            mapper->CHR_RAM_size = 0x2000;
        }
        mapper->CHR_ROM = malloc(mapper->CHR_RAM_size);
        memset(mapper->CHR_ROM, 0, mapper->CHR_RAM_size);
    }

    if (mapper->type == DUAL)
        mapper->type = NTSC;


    if (select_mapper(mapper) < 0)
        return -1;
    set_mirroring(mapper, mirroring);
    return 0;
}

