/*************************************************************************** */
/*** */
/*** sc_man.c : Heretic 2 : Raven Software, Corp. */
/*** */
/*** $RCSfile: sc_man.c,v $ */
/*** $Revision: 1.3 $ */
/*** $Date: 96/01/06 03:23:43 $ */
/*** $Author: bgokey $ */
/*** */
/*************************************************************************** */

/* HEADER FILES ------------------------------------------------------------ */

#include "port.h"
#include "doomtype.h"
#include "w_wad.h"
#include "m_misc.h"
#include "z_zone.h"
#include "lprintf.h"

#include "sc_man.h"

/* MACROS ------------------------------------------------------------------ */

#define MAX_STRING_SIZE 256
#define ASCII_COMMENT (';')
#define ASCII_QUOTE (34)

/* TYPES ------------------------------------------------------------------- */

/* EXTERNAL FUNCTION PROTOTYPES -------------------------------------------- */

/* PUBLIC FUNCTION PROTOTYPES ---------------------------------------------- */

/* PRIVATE FUNCTION PROTOTYPES --------------------------------------------- */

static void CheckOpen(void);
static void OpenScript(void);
static void OpenScriptByName(const char *name);
static void OpenScriptByNum(int lump);

/* EXTERNAL DATA DECLARATIONS ---------------------------------------------- */

/* PUBLIC DATA DEFINITIONS ------------------------------------------------- */

char *sc_String;
int sc_Line;
dboolean sc_End;
dboolean sc_Crossed;

/* PRIVATE DATA DEFINITIONS ------------------------------------------------ */

static char ScriptName[16];
static int ScriptLump;
static const char *ScriptBuffer;
static const char *ScriptPtr;
static const char *ScriptEndPtr;
static char StringBuffer[MAX_STRING_SIZE];
static dboolean ScriptOpen = false;
static int ScriptSize;
static dboolean AlreadyGot = false;

/* CODE -------------------------------------------------------------------- */

/*========================================================================== */

/* SC_OpenLump */

/* Loads a script (from the WAD files) and prepares it for parsing. */

/*========================================================================== */

void SC_OpenLump(const char *name)
{
  OpenScriptByName(name);
}

void SC_OpenLumpByNum(int lump)
{
  OpenScriptByNum(lump);
}

/*========================================================================== */

/* OpenScript */

/*========================================================================== */

static void OpenScript(void)
{
  ScriptBuffer = W_CacheLumpNum(ScriptLump);
  ScriptSize = W_LumpLength(ScriptLump);
  ScriptBuffer = W_CacheLumpNum(ScriptLump);
  ScriptSize = W_LumpLength(ScriptLump);

  ScriptPtr = ScriptBuffer;
  ScriptEndPtr = ScriptPtr + ScriptSize;
  sc_Line = 1;
  sc_End = false;
  ScriptOpen = true;
  sc_String = StringBuffer;
  AlreadyGot = false;
}

static void OpenScriptByName(const char *name)
{
  SC_Close();

  /* Lump script */
  ScriptLump = W_GetNumForName(name);
  strcpy(ScriptName, name);

  OpenScript();
}

static void OpenScriptByNum(int lump)
{
  SC_Close();

  /* Lump script */
  ScriptLump = lump;
  strcpy(ScriptName, W_GetLumpInfoByNum(ScriptLump)->name);

  OpenScript();
}

/*========================================================================== */

/* SC_Close */

/*========================================================================== */

void SC_Close(void)
{
  if (ScriptOpen)
  {
    W_UnlockLumpNum(ScriptLump);
    ScriptOpen = false;
  }
}

/*========================================================================== */

/* SC_GetString */

/*========================================================================== */

dboolean SC_GetString(void)
{
  char *text;
  dboolean foundToken;

  CheckOpen();
  if (AlreadyGot)
  {
    AlreadyGot = false;
    return true;
  }
  foundToken = false;
  sc_Crossed = false;
  if (ScriptPtr >= ScriptEndPtr)
  {
    sc_End = true;
    return false;
  }
  while (foundToken == false)
  {
    while (*ScriptPtr <= 32)
    {
      if (ScriptPtr >= ScriptEndPtr)
      {
        sc_End = true;
        return false;
      }
      if (*ScriptPtr++ == '\n')
      {
        sc_Line++;
        sc_Crossed = true;
      }
    }
    if (ScriptPtr >= ScriptEndPtr)
    {
      sc_End = true;
      return false;
    }
    if (*ScriptPtr != ASCII_COMMENT)
    { /* Found a token */
      foundToken = true;
    }
    else
    { /* Skip comment */
      while (*ScriptPtr++ != '\n')
      {
        if (ScriptPtr >= ScriptEndPtr)
        {
          sc_End = true;
          return false;
        }
      }
      sc_Line++;
      sc_Crossed = true;
    }
  }
  text = sc_String;
  if (*ScriptPtr == ASCII_QUOTE)
  { /* Quoted string */
    ScriptPtr++;
    while (*ScriptPtr != ASCII_QUOTE)
    {
      *text++ = *ScriptPtr++;
      if (ScriptPtr == ScriptEndPtr || text == &sc_String[MAX_STRING_SIZE - 1])
      {
        break;
      }
    }
    ScriptPtr++;
  }
  else
  { /* Normal string */
    while ((*ScriptPtr > 32) && (*ScriptPtr != ASCII_COMMENT))
    {
      *text++ = *ScriptPtr++;
      if(ScriptPtr == ScriptEndPtr || text == &sc_String[MAX_STRING_SIZE-1])
      {
        break;
      }
    }
  }
  *text = 0;
  return true;
}

/*========================================================================== */

/* SC_Check */

/* Returns true if another token is on the current line. */

/*========================================================================== */


dboolean SC_Check(void)
{
  const char *text;

  CheckOpen();
  text = ScriptPtr;
  if (text >= ScriptEndPtr)
  {
    return false;
  }
  while (*text <= 32)
  {
    if (*text == '\n')
    {
      return false;
    }
    text++;
    if(text == ScriptEndPtr)
    {
      return false;
    }
  }
  if (*text == ASCII_COMMENT)
  {
    return false;
  }
  return true;
}


/*========================================================================== */

/* SC_Compare */

/*========================================================================== */

dboolean SC_Compare(const char *text)
{
  if (strcasecmp(text, sc_String) == 0)
  {
    return true;
  }
  return false;
}

/*========================================================================== */

/* CheckOpen */

/*========================================================================== */

static void CheckOpen(void)
{
  if (ScriptOpen == false)
  {
    I_Error("SC_ call before SC_Open().");
  }
}
