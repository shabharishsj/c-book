#include "status.h"

const char *status_text(enum status status)
{
    switch (status) {
    case STATUS_OK:         return "ok";
    case STATUS_NO_MEMORY:  return "not enough memory";
    case STATUS_NO_FILE:    return "cannot open the file";
    case STATUS_BAD_FORMAT: return "wrong format";
    case STATUS_BAD_VALUE:  return "value not allowed";
    case STATUS_HARDWARE:   return "the hardware does not answer";
    }
    return "unknown error";
}
