
#ifndef MEMORY_H
#define MEMORY_H

#define MEMORY_PAGE_SIZE 256
#define MEMORY_MAX_PAGES 16
#define MEMORY_FRAME_COUNT 4

typedef struct
{
    int allocated;
    int present;
    int frame_index;
} PageEntry;

typedef struct
{
    int occupied;
    int page_index;
    unsigned int loaded_at;
} FrameEntry;

typedef struct
{
    unsigned int allocated_pages;
    unsigned int resident_pages;
    unsigned int page_faults;
    unsigned int replacements;
    unsigned int free_frames;
} MemoryStats;

void memory_init(void);

int memory_alloc_pages(unsigned int count, unsigned int *first_page);
int memory_free_pages(unsigned int first_page, unsigned int count);

/* Loads a page if necessary and returns its frame index. */
int memory_access(unsigned int page_index);

int memory_is_allocated(unsigned int page_index);
int memory_is_resident(unsigned int page_index);

void memory_get_stats(MemoryStats *stats);
int memory_get_page_info(unsigned int page_index, PageEntry *out);
int memory_get_frame_info(unsigned int frame_index, FrameEntry *out);

#endif
