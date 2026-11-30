/* Giving and changing conditions from the conditions popups (cond_ui.h) and :cd. A gain that would cancel against
 * more than one condition the character has first asks, with yes/no questions (console_confirm: the question card
 * and the console's input line), which one it cancels first, oldest first ("No" goes to the next; the last one is
 * picked without asking); then it sends one OP_CONDITION with that order. */
#ifndef TOH_COND_REQUEST_H
#define TOH_COND_REQUEST_H

#include "app.h"

bool cond_may_change(const Entity *e); /* offline and on the host: yes; a player: their own characters */
/* Gives character id the condition (def, value, target). false (logged why) if it couldn't start: the character is
 * gone or not yours, or a question is open already. The op's refusals are logged by ops_submit. */
bool cond_gain_request(uint32_t id, int def, int value, uint32_t target);
/* Sets its value (0 removes it), cancelling nothing. false (logged why) as above. */
bool cond_set_request(uint32_t id, int def, int value, uint32_t target);

#endif
