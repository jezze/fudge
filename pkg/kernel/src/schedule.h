struct core *schedule_getcore(void);
unsigned int schedule_continue(struct core *core);
void schedule_switch(struct core *core, unsigned int counter);
void schedule_setcallback(struct core *(*getcore)(void), void (*assigncore)(unsigned int itask));
void schedule_setup(void);
