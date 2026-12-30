#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "message.h"

enum { LINE = 200 };

static void print_frame(const uint8_t *frame, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        printf("%s%02x", i > 0 ? " " : "", (unsigned int)frame[i]);
    }
    printf("\n");
}

static void print_message(const struct message *m)
{
    printf("sensor %d, number %d: ", m->sensor, m->number);
    switch (m->kind) {
    case MESSAGE_TEMPERATURE: {
        int tenths = m->as.temperature.tenths;
        int size = tenths < 0 ? -tenths : tenths;

        printf("%s%d.%d degrees, battery %d\n", tenths < 0 ? "-" : "",
               size / 10, size % 10, m->as.temperature.battery);
        break;
    }
    case MESSAGE_DOOR:
        printf("door %s, opened %d times\n", m->as.door.open ? "open" : "closed",
               m->as.door.count);
        break;
    case MESSAGE_TEXT:
        printf("\"%s\"\n", m->as.text);
        break;
    }
}

static const char *reason(enum decode_result result)
{
    switch (result) {
    case DECODE_OK:      return "ok";
    case DECODE_SHORT:   return "too short";
    case DECODE_START:   return "no start byte";
    case DECODE_LENGTH:  return "wrong length";
    case DECODE_DAMAGED: return "damaged";
    case DECODE_CONTENT: return "content not understood";
    }
    return "?";
}

/* Reads pairs of hex digits, with or without spaces between them.
   false if there is anything else, or too much. */
static bool read_hex(const char *text, uint8_t *bytes, size_t room, size_t *size)
{
    *size = 0;
    while (true) {
        unsigned int value = 0;

        text += strspn(text, " ");
        if (*text == '\0') {
            return true;
        }
        if (*size == room || !isxdigit((unsigned char)text[0])
            || !isxdigit((unsigned char)text[1]) || sscanf(text, "%2x", &value) != 1) {
            return false;
        }
        bytes[*size] = (uint8_t)value;
        (*size)++;
        text += 2;
    }
}

static void decode_line(const char *hex)
{
    uint8_t frame[FRAME_MAX + 1];
    size_t size = 0;
    struct message m;

    if (!read_hex(hex, frame, sizeof frame, &size)) {
        printf("not understood\n");
        return;
    }

    enum decode_result result = message_decode(&m, frame, size);

    if (result != DECODE_OK) {
        printf("refused: %s\n", reason(result));
        return;
    }
    print_message(&m);
}

/* Turns a line into a message. false if it has another form. */
static bool read_message(const char *line, struct message *m)
{
    char word[8] = "";
    int text_at = 0;

    if (sscanf(line, "temperature %d %d %d %d", &m->sensor, &m->number,
               &m->as.temperature.tenths, &m->as.temperature.battery) == 4) {
        m->kind = MESSAGE_TEMPERATURE;
        return true;
    }
    if (sscanf(line, "door %d %d %7s %d", &m->sensor, &m->number, word,
               &m->as.door.count) == 4) {
        m->kind = MESSAGE_DOOR;
        m->as.door.open = strcmp(word, "open") == 0;
        return m->as.door.open || strcmp(word, "closed") == 0;
    }
    if (sscanf(line, "text %d %d %n", &m->sensor, &m->number, &text_at) == 2
        && text_at > 0 && strlen(line + text_at) <= TEXT_MAX) {
        m->kind = MESSAGE_TEXT;
        strcpy(m->as.text, line + text_at);
        return true;
    }
    return false;
}

int main(void)
{
    char line[LINE] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct message m = {.kind = MESSAGE_TEMPERATURE};
        uint8_t frame[FRAME_MAX];

        line[strcspn(line, "\n")] = '\0';
        if (strncmp(line, "decode ", 7) == 0) {
            decode_line(line + 7);
            continue;
        }

        size_t size = read_message(line, &m) ? message_encode(&m, frame, sizeof frame) : 0;

        if (size == 0) {
            printf("not possible\n");
        } else {
            print_frame(frame, size);
        }
    }
    return 0;
}
