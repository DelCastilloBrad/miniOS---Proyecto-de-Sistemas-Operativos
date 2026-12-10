
#include "keyboard.h"

static int shift_active;
static int caps_lock_active;
static int altgr_active;
static int extended_scancode;
static int ignore_e1_bytes;
static int dead_key;
static int serial_input_available;
static int last_serial_cr;

/*
 * Spanish Latin American keyboard layout.
 * Extended characters use CP437 byte values because
 * the current VGA terminal writes bytes directly.
 */

static const unsigned char normal_map[128] = {
    [0x02] = '1',
    [0x03] = '2',
    [0x04] = '3',
    [0x05] = '4',
    [0x06] = '5',
    [0x07] = '6',
    [0x08] = '7',
    [0x09] = '8',
    [0x0A] = '9',
    [0x0B] = '0',
    [0x0C] = '\'',
    [0x0D] = '?',

    [0x10] = 'q',
    [0x11] = 'w',
    [0x12] = 'e',
    [0x13] = 'r',
    [0x14] = 't',
    [0x15] = 'y',
    [0x16] = 'u',
    [0x17] = 'i',
    [0x18] = 'o',
    [0x19] = 'p',
    [0x1B] = '+',

    [0x1E] = 'a',
    [0x1F] = 's',
    [0x20] = 'd',
    [0x21] = 'f',
    [0x22] = 'g',
    [0x23] = 'h',
    [0x24] = 'j',
    [0x25] = 'k',
    [0x26] = 'l',
    [0x27] = '\244', /* ñ */
    [0x28] = '{',

    [0x29] = '|',
    [0x2B] = '}',

    [0x2C] = 'z',
    [0x2D] = 'x',
    [0x2E] = 'c',
    [0x2F] = 'v',
    [0x30] = 'b',
    [0x31] = 'n',
    [0x32] = 'm',
    [0x33] = ',',
    [0x34] = '.',
    [0x35] = '-',
    [0x39] = ' ',
    [0x56] = '<'};

static const unsigned char shifted_map[128] = {
    [0x02] = '!',
    [0x03] = '"',
    [0x04] = '#',
    [0x05] = '$',
    [0x06] = '%',
    [0x07] = '&',
    [0x08] = '/',
    [0x09] = '(',
    [0x0A] = ')',
    [0x0B] = '=',
    [0x0C] = '?',
    [0x0D] = '!',

    [0x10] = 'Q',
    [0x11] = 'W',
    [0x12] = 'E',
    [0x13] = 'R',
    [0x14] = 'T',
    [0x15] = 'Y',
    [0x16] = 'U',
    [0x17] = 'I',
    [0x18] = 'O',
    [0x19] = 'P',
    [0x1B] = '*',

    [0x1E] = 'A',
    [0x1F] = 'S',
    [0x20] = 'D',
    [0x21] = 'F',
    [0x22] = 'G',
    [0x23] = 'H',
    [0x24] = 'J',
    [0x25] = 'K',
    [0x26] = 'L',
    [0x27] = '\245', /* Ñ */
    [0x28] = '[',

    [0x29] = '\260', /* ° */
    [0x2B] = ']',

    [0x2C] = 'Z',
    [0x2D] = 'X',
    [0x2E] = 'C',
    [0x2F] = 'V',
    [0x30] = 'B',
    [0x31] = 'N',
    [0x32] = 'M',
    [0x33] = ';',
    [0x34] = ':',
    [0x35] = '_',
    [0x39] = ' ',
    [0x56] = '>'};

static unsigned char inb(unsigned short port)
{
    unsigned char value;

    __asm__ volatile(
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port));

    return value;
}

static char apply_dead_key(char character)
{
    if (dead_key == 0)
        return character;

    if (dead_key == 1)
    {
        switch (character)
        {
        case 'a':
            dead_key = 0;
            return (char)0xA0;
        case 'e':
            dead_key = 0;
            return (char)0x82;
        case 'i':
            dead_key = 0;
            return (char)0xA1;
        case 'o':
            dead_key = 0;
            return (char)0xA2;
        case 'u':
            dead_key = 0;
            return (char)0xA3;

        case 'A':
            dead_key = 0;
            return (char)0xB5;
        case 'E':
            dead_key = 0;
            return (char)0x90;
        case 'I':
            dead_key = 0;
            return (char)0xD6;
        case 'O':
            dead_key = 0;
            return (char)0xE0;
        case 'U':
            dead_key = 0;
            return (char)0xE9;

        default:
            dead_key = 0;
            return character;
        }
    }

    if (dead_key == 2)
    {
        switch (character)
        {
        case 'u':
            dead_key = 0;
            return (char)0x81;
        case 'U':
            dead_key = 0;
            return (char)0x9A;

        default:
            dead_key = 0;
            return character;
        }
    }

    dead_key = 0;
    return character;
}

void keyboard_init(void)
{
    shift_active = 0;
    caps_lock_active = 0;
    altgr_active = 0;
    extended_scancode = 0;
    ignore_e1_bytes = 0;
    dead_key = 0;
    serial_input_available = (inb(0x3FD) != 0xFF);
    last_serial_cr = 0;
}

char keyboard_getchar(void)
{
    unsigned char status;
    unsigned char scancode;
    unsigned char key;
    unsigned char character;

    for (;;)
    {
        status = inb(0x64);
        if ((status & 0x01) == 0)
        {
            if (serial_input_available && (inb(0x3FD) & 0x01) != 0)
            {
                unsigned char serial_ch = inb(0x3F8);

                if (serial_ch == '\r')
                {
                    last_serial_cr = 1;
                    return '\n';
                }
                if (serial_ch == '\n' && last_serial_cr)
                {
                    last_serial_cr = 0;
                    continue;
                }
                last_serial_cr = 0;
                if (serial_ch == 0x7F)
                {
                    return '\b';
                }
                return (char)serial_ch;
            }
            continue;
        }

        scancode = inb(0x60);

        /*
         * Extended scan codes:
         * E0 38 = Right Alt (AltGr)
         * E0 B8 = Right Alt released
         */
        if (scancode == 0xE0)
        {
            extended_scancode = 1;
            continue;
        }

        if (extended_scancode)
        {
            extended_scancode = 0;

            if (scancode == 0x38)
            {
                altgr_active = 1;
                continue;
            }

            if (scancode == 0xB8)
            {
                altgr_active = 0;
                continue;
            }

            continue;
        }

        /* Discard remaining bytes of E1 extended sequences (e.g. Pause). */
        if (scancode == 0xE1)
        {
            ignore_e1_bytes = 2;
            continue;
        }

        if (ignore_e1_bytes > 0)
        {
            ignore_e1_bytes--;
            continue;
        }

        /* Key release */
        if (scancode & 0x80)
        {
            key = scancode & 0x7F;

            if (key == 0x2A || key == 0x36)
                shift_active = 0;

            continue;
        }

        /* Backspace */
        if (scancode == 0x0E)
            return '\b';

        /* Shift */
        if (scancode == 0x2A || scancode == 0x36)
        {
            shift_active = 1;
            continue;
        }

        /* Caps Lock */
        if (scancode == 0x3A)
        {
            caps_lock_active = !caps_lock_active;
            continue;
        }

        /* Enter */
        if (scancode == 0x1C)
            return '\n';

        /* Dead key: acute accent / diaeresis */
        if (scancode == 0x1A)
        {
            dead_key = shift_active ? 2 : 1;
            continue;
        }

        if (scancode >= 128)
            continue;

        /* AltGr + Q = @ */
        if (altgr_active && scancode == 0x10)
            return '@';

        character = shift_active
                        ? shifted_map[scancode]
                        : normal_map[scancode];

        if (character == 0)
            continue;

        /* Caps Lock affects letters, not punctuation. */
        if (character >= 'a' && character <= 'z')
        {
            if (caps_lock_active)
                character = (unsigned char)(character - 'a' + 'A');
        }
        else if (character >= 'A' && character <= 'Z')
        {
            if (caps_lock_active)
                character = (unsigned char)(character - 'A' + 'a');
        }

        return apply_dead_key((char)character);
    }
}
