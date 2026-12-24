#ifndef RELOQ61_DUTCH_TEXT_H
#define RELOQ61_DUTCH_TEXT_H
#include <stddef.h>
/* CP1252 Dutch text to closed SPR groups. (*map)[i] is the output position of
 * input byte i. Returns 0, or -1 when memory runs out. Caller frees both. */
int reloq61_nl_text(const char *text,int tags,char **out,size_t **map);
#endif
