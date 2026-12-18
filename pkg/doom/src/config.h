#ifndef CONFIG_H
#define CONFIG_H

#define PACKAGE_NAME                    "prboom-plus"
#define PACKAGE_TARNAME                 "prboom-plus"
#define PACKAGE_VERSION                 "2.5.1.5"
#define PACKAGE_STRING                  "prboom-plus 2.5.1.5"
#define DOOMWADDIR                      "root:data/doom/wad/"
#define DOGS                            1
#define SIMPLECHECKS                    1
#define ZONEIDCHECK                     1
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define WORDS_BIGENDIAN                 1
#endif
#define stricmp                         strcasecmp
#define strnicmp                        strncasecmp

#include "port.h"

#endif
