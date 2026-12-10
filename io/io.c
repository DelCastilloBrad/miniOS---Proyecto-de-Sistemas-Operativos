
#include "io.h"

typedef struct
{
    char data[IO_BUFFER_SIZE];
    unsigned int head;
    unsigned int tail;
    unsigned int count;
    unsigned int total_written;
} RingBuffer;

static RingBuffer input_ring;
static RingBuffer output_ring;

static unsigned int str_len(const char *data)
{
    unsigned int len = 0u;

    while (data[len] != '\0')
    {
        len++;
    }

    return len;
}

static void ring_init(RingBuffer *ring)
{
    unsigned int i;

    ring->head = 0u;
    ring->tail = 0u;
    ring->count = 0u;
    ring->total_written = 0u;

    for (i = 0u; i < IO_BUFFER_SIZE; i++)
    {
        ring->data[i] = '\0';
    }
}

static int ring_push(RingBuffer *ring, const char *data)
{
    unsigned int len;
    unsigned int i;

    if (data == 0)
    {
        return -1;
    }

    len = str_len(data);
    if (len > IO_MAX_DATA_LEN - ring->count)
    {
        return -1;
    }

    for (i = 0u; i < len; i++)
    {
        ring->data[ring->head] = data[i];
        ring->head = (ring->head + 1u) % IO_BUFFER_SIZE;
        ring->count++;
    }

    ring->total_written += len;
    return 0;
}

static int ring_pop(RingBuffer *ring, char *buffer, unsigned int capacity)
{
    unsigned int copied = 0u;

    if (buffer == 0 || capacity == 0u)
    {
        return -1;
    }

    while (ring->count > 0u && copied < capacity - 1u)
    {
        buffer[copied++] = ring->data[ring->tail];
        ring->tail = (ring->tail + 1u) % IO_BUFFER_SIZE;
        ring->count--;
    }

    buffer[copied] = '\0';
    return (int)copied;
}

void io_init(void)
{
    ring_init(&input_ring);
    ring_init(&output_ring);
}

int io_feed_input(const char *data)
{
    return ring_push(&input_ring, data);
}

int io_read(char *buffer, unsigned int capacity)
{
    return ring_pop(&input_ring, buffer, capacity);
}

int io_write(const char *data)
{
    return ring_push(&output_ring, data);
}

int io_get_output(char *buffer, unsigned int capacity)
{
    if (buffer == 0 || capacity <= output_ring.count)
    {
        return -1;
    }

    return ring_pop(&output_ring, buffer, capacity);
}

void io_get_stats(IoStats *stats)
{
    if (stats == 0)
    {
        return;
    }

    stats->input_used = input_ring.count;
    stats->output_used = output_ring.count;
    stats->total_in_bytes = input_ring.total_written;
    stats->total_out_bytes = output_ring.total_written;
}
