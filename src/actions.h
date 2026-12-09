#ifndef ACTIONS_H
#define ACTIONS_H

#include <rofi/helper.h>
#include <rofi/mode.h>

#include "plugin.h"
#include "private_data.h"

Action parse_action(const char *name);

ModeMode perform_action(EmojiModePrivateData *pd, const Action action,
                        unsigned int line);

#endif // ACTIONS_H
