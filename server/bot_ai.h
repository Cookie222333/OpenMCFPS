// Server-side AI bots generating standard InputCmds.
#ifndef BOT_AI_H
#define BOT_AI_H

#include "srv_state.h"

void bot_ai_reset(void);
void bot_ai_think(SrvState *s, int id, InputCmd *out_cmd);

#endif
