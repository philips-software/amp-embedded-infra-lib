#ifndef TINY_AES_CONTEXT_H
#define TINY_AES_CONTEXT_H

#include <stdint.h>

typedef struct
{
  uint8_t round_key[176];
} AES128_Context;

#endif
