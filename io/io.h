
#ifndef IO_H
#define IO_H

#define IO_BUFFER_SIZE 128
#define IO_MAX_DATA_LEN (IO_BUFFER_SIZE - 1)

typedef struct
{
    unsigned int input_used;
    unsigned int output_used;
    unsigned int total_in_bytes;
    unsigned int total_out_bytes;
} IoStats;

void io_init(void);

int io_feed_input(const char *data);
int io_read(char *buffer, unsigned int capacity);

int io_write(const char *data);
int io_get_output(char *buffer, unsigned int capacity);

void io_get_stats(IoStats *stats);

#endif
