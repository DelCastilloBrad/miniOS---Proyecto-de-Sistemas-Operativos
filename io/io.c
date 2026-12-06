
#include "io.h"

static char input_buffer[IO_BUFFER_SIZE];
static char output_buffer[IO_BUFFER_SIZE];

static unsigned int input_length;
static unsigned int input_position;
static unsigned int output_length;

void io_init(void)
{
    unsigned int i;

    input_length = 0;
    input_position = 0;
    output_length = 0;

    for (i = 0; i < IO_BUFFER_SIZE; i++)
    {
        input_buffer[i] = '\0';
        output_buffer[i] = '\0';
    }
}

int io_feed_input(const char *data)
{
    unsigned int i = 0;

    if (data == 0)
    {
        return -1;
    }

    while (data[i] != '\0')
    {
        if (input_length >= IO_BUFFER_SIZE)
        {
            return -1;
        }

        input_buffer[input_length++] = data[i++];
    }

    return 0;
}

int io_read(char *buffer, unsigned int capacity)
{
    unsigned int count = 0;

    if (buffer == 0 || capacity == 0)
    {
        return -1;
    }

    while (input_position < input_length && count < capacity - 1)
    {
        buffer[count++] = input_buffer[input_position++];
    }

    buffer[count] = '\0';

    return (int)count;
}

int io_write(const char *data)
{
    unsigned int i = 0;

    if (data == 0)
    {
        return -1;
    }

    while (data[i] != '\0')
    {
        if (output_length >= IO_BUFFER_SIZE)
        {
            return -1;
        }

        output_buffer[output_length++] = data[i++];
    }

    return 0;
}

int io_get_output(char *buffer, unsigned int capacity)
{
    unsigned int i;

    if (buffer == 0 || capacity <= output_length)
    {
        return -1;
    }

    for (i = 0; i < output_length; i++)
    {
        buffer[i] = output_buffer[i];
    }

    buffer[output_length] = '\0';
    return (int)output_length;
}
