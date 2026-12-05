
#ifndef IO_H
#define IO_H

#define IO_BUFFER_SIZE 128

void io_init(void);

int io_feed_input(const char *data);
int io_read(char *buffer, unsigned int capacity);

int io_write(const char *data);
int io_get_output(char *buffer, unsigned int capacity);

#endif
