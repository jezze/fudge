void pic_isr0(void);
void pic_isr1(void);
unsigned int pic_setroutine(unsigned int irq, void (*routine)(unsigned int irq));
unsigned int pic_unsetroutine(unsigned int irq, void (*routine)(unsigned int irq));
void pic_disable(void);
