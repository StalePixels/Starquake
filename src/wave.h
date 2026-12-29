/* The speaker of the original: for how long it is on, then off, then on, in its
 * T-states. The noises stop the game, the tunes play in the menus. */
#ifndef WAVE_H
#define WAVE_H
#include <stdint.h>

void wave_noise(uint8_t n);             /* 0 to 22 */
void wave_tune(uint8_t n);              /* 1 to 5 */
/* The time to the next change, 0 at the end. wave_on says which it is. */
uint16_t wave_next(void);
extern uint8_t wave_on;

#endif
