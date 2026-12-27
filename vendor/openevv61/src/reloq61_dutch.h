#ifndef RELOQ61_DUTCH_H
#define RELOQ61_DUTCH_H
#include <stdint.h>
int reloq61_nl(void);
int reloq61_nl_mouth(void);
int reloq61_nl_knob(const char *,int);
void reloq61_nl_consonant(void *,int32_t,int32_t *,int16_t *);
void reloq61_nl_vowel(void *,int32_t,int32_t *);
void reloq61_nl_release(void *,int32_t,int16_t *);
void reloq61_nl_pitch(void *state,int32_t phrase,int32_t time,int16_t place,int16_t *percent);
void reloq61_nl_voice_end(void *state,int32_t begin,int32_t *end,int16_t *place,int percent);
void reloq61_nl_slide(void *state,int32_t at,int16_t *length);
void reloq61_nl_formants(void *,int32_t,int16_t *,int16_t *);
int reloq61_nl_trill(void *,int32_t,int16_t,int16_t,int32_t,int32_t,int32_t,int32_t);
int reloq61_nl_hiss(unsigned);
int16_t reloq61_nl_noise(unsigned,int16_t,int16_t);
int16_t reloq61_nl_scaled(int16_t,const char *,int,int);
#endif
