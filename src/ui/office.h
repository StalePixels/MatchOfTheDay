/* The office: a man of the staff behind his desk, who asks and answers. */
#ifndef OFFICE_H
#define OFFICE_H

#include <stdint.h>

void office_new(const uint8_t *who);    /* the scene, with his face. It does not show yet */
void office_clear(void);                /* no text under it */
uint8_t office_ask(void);               /* a line of the text: 0 is the first */
void office_talk(uint16_t t);           /* he says a text and waits for fire */
void *office_physio(void);
void *office_trainer(void);
void *office_scout(void);
void office_news(void);

#endif
