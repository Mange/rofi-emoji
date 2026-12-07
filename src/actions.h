#ifndef ACTIONS_H
#define ACTIONS_H

#include <rofi/helper.h>

#include "plugin.h"

ModeMode perform_action(EmojiModePrivateData *pd, const Action action,
                        unsigned int line);

#endif // ACTIONS_H
