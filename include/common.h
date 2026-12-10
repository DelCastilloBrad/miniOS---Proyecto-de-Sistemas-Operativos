#ifndef COMMON_H
#define COMMON_H

#ifndef INT_MAX
#define INT_MAX ((int)(~0u >> 1))
#endif

#ifndef UINT_MAX
#define UINT_MAX (~0u)
#endif

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

#endif
