struct gpio_pad
{

    unsigned long community;
    unsigned long dw0;
    unsigned int reg;
    unsigned int bit;

};

struct gpio_pad gpio_findpad(unsigned int group, unsigned int pad);
unsigned int gpio_setinterrupt(struct gpio_pad *pad, unsigned int (*routine)(void));
void gpio_unsetinterrupt(struct gpio_pad *pad);
void gpio_maskinterrupt(struct gpio_pad *pad);
void gpio_unmaskinterrupt(struct gpio_pad *pad);
