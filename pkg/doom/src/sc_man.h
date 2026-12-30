#ifndef __SC_MAN__
#define __SC_MAN__

void SC_OpenLump(const char *name);
void SC_OpenLumpByNum(int lump);
void SC_Close(void);
dboolean SC_GetString(void);
dboolean SC_Check(void);
dboolean SC_Compare(const char *text);

extern char *sc_String;
extern int sc_Line;
extern dboolean sc_End;
extern dboolean sc_Crossed;

#endif /* __SC_MAN__ */
