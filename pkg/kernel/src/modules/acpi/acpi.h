struct acpi_sdth
{

    char signature[4];
    unsigned int length;
    unsigned char revision;
    unsigned char checksum;
    char oem[6];
    char oemTable[8];
    unsigned int oemRevision;
    unsigned int creator;
    unsigned int creatorRevision;

};

struct acpi_fadt
{

    struct acpi_sdth base;
    unsigned int firmwarectrl;
    unsigned int dsdt;

};

struct acpi_madt
{

    struct acpi_sdth base;
    unsigned int lica;
    unsigned int flags;

};

struct acpi_madt_entry
{

    unsigned char type;
    unsigned char length;

};

struct acpi_madt_lapic
{

    struct acpi_madt_entry base;
    unsigned char processor;
    unsigned char id;
    unsigned int flags;

};

struct acpi_madt_ioapic
{

    struct acpi_madt_entry base;
    unsigned char id;
    unsigned char reserved;
    unsigned int address;
    unsigned int gsibase;

};

struct acpi_madt_ioapic_iso
{

    struct acpi_madt_entry base;
    unsigned char bus;
    unsigned char irq;
    unsigned int gsi;
    unsigned short flags;

};

struct acpi_madt_x2apic
{

    struct acpi_madt_entry base;
    unsigned short reserved;
    unsigned int id;
    unsigned int flags;
    unsigned int processor;

};

struct acpi_madt_lapic_nmi
{

    struct acpi_madt_entry base;
    unsigned char processor;
    unsigned short flags;
    unsigned char lint;

};

struct acpi_srat_entry
{

    unsigned char type;
    unsigned char length;

};

struct acpi_srat_apic
{

    struct acpi_srat_entry base;
    char domain;
    char id;
    unsigned int flags;

};

struct acpi_srat
{

    struct acpi_sdth base;
    unsigned int reserved0;
    unsigned int reserved1;
    unsigned int reserved2;

};

struct acpi_hpet
{

    struct acpi_sdth base;
    unsigned int id;
    unsigned char addressspace;
    unsigned char bitwidth;
    unsigned char bitoffset;
    unsigned char accesssize;
    unsigned char address[8];
    unsigned char number;
    unsigned char minimumtick[2];
    unsigned char protection;

};

struct acpi_rsdt
{

    struct acpi_sdth base;

};

struct acpi_rsdp
{

    unsigned char signature[8];
    unsigned char checksum;
    unsigned char oem[6];
    unsigned char revision;
    unsigned char rsdt[4];

};

struct acpi_xsdt
{

    struct acpi_sdth base;

};

struct acpi_xsdp
{

    unsigned char length[4];
    unsigned char xsdt[8];
    unsigned char checksum;
    unsigned char reserved[3];

};

struct acpi_field
{

    unsigned int found;
    unsigned int value;

};

struct acpi_sdth *acpi_findheader(char *name, unsigned int index);
struct acpi_field acpi_readfield(char *name);
struct acpi_field acpi_readname(char *name);
unsigned int acpi_hasmethod(char *name);
void acpi_reset(void);
void acpi_poweroff(void);
