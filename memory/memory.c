
#include "memory.h"

static PageEntry page_table[MEMORY_MAX_PAGES];
static FrameEntry frame_table[MEMORY_FRAME_COUNT];
static unsigned int allocation_clock;
static unsigned int page_fault_count;
static unsigned int replacement_count;

void memory_init(void)
{
    unsigned int i;

    allocation_clock = 0;
    page_fault_count = 0;
    replacement_count = 0;

    for (i = 0; i < MEMORY_MAX_PAGES; i++)
    {
        page_table[i].allocated = 0;
        page_table[i].present = 0;
        page_table[i].frame_index = -1;
    }

    for (i = 0; i < MEMORY_FRAME_COUNT; i++)
    {
        frame_table[i].occupied = 0;
        frame_table[i].page_index = -1;
        frame_table[i].loaded_at = 0;
    }
}

int memory_alloc_pages(unsigned int count, unsigned int *first_page)
{
    unsigned int start;
    unsigned int i;
    unsigned int j;

    if (count == 0 || first_page == 0 || count > MEMORY_MAX_PAGES)
    {
        return -1;
    }

    for (start = 0; start + count <= MEMORY_MAX_PAGES; start++)
    {
        for (i = 0; i < count; i++)
        {
            if (page_table[start + i].allocated)
            {
                break;
            }
        }

        if (i == count)
        {
            for (j = 0; j < count; j++)
            {
                page_table[start + j].allocated = 1;
                page_table[start + j].present = 0;
                page_table[start + j].frame_index = -1;
            }

            *first_page = start;
            return 0;
        }
    }

    return -1;
}

int memory_free_pages(unsigned int first_page, unsigned int count)
{
    unsigned int i;

    if (count == 0 || first_page >= MEMORY_MAX_PAGES ||
        count > MEMORY_MAX_PAGES - first_page)
    {
        return -1;
    }

    for (i = 0; i < count; i++)
    {
        if (!page_table[first_page + i].allocated)
        {
            return -1;
        }
    }

    for (i = 0; i < count; i++)
    {
        unsigned int page = first_page + i;

        if (page_table[page].present)
        {
            int frame = page_table[page].frame_index;

            frame_table[frame].occupied = 0;
            frame_table[frame].page_index = -1;
            frame_table[frame].loaded_at = 0;
        }

        page_table[page].allocated = 0;
        page_table[page].present = 0;
        page_table[page].frame_index = -1;
    }

    return 0;
}

int memory_access(unsigned int page_index)
{
    unsigned int i;
    int selected_frame = -1;

    if (page_index >= MEMORY_MAX_PAGES ||
        !page_table[page_index].allocated)
    {
        return -1;
    }

    if (page_table[page_index].present)
    {
        return page_table[page_index].frame_index;
    }

    page_fault_count++;

    /* First, search for a free frame. */
    for (i = 0; i < MEMORY_FRAME_COUNT; i++)
    {
        if (!frame_table[i].occupied)
        {
            selected_frame = (int)i;
            break;
        }
    }

    /* If all frames are occupied, replace the oldest page (FIFO). */
    if (selected_frame == -1)
    {
        unsigned int oldest = 0;

        for (i = 1; i < MEMORY_FRAME_COUNT; i++)
        {
            if (frame_table[i].loaded_at <
                frame_table[oldest].loaded_at)
            {
                oldest = i;
            }
        }

        selected_frame = (int)oldest;

        {
            int old_page = frame_table[oldest].page_index;

            page_table[old_page].present = 0;
            page_table[old_page].frame_index = -1;
        }

        replacement_count++;
    }

    allocation_clock++;

    frame_table[selected_frame].occupied = 1;
    frame_table[selected_frame].page_index = (int)page_index;
    frame_table[selected_frame].loaded_at = allocation_clock;

    page_table[page_index].present = 1;
    page_table[page_index].frame_index = selected_frame;

    return selected_frame;
}

int memory_is_allocated(unsigned int page_index)
{
    if (page_index >= MEMORY_MAX_PAGES)
    {
        return 0;
    }

    return page_table[page_index].allocated;
}

int memory_is_resident(unsigned int page_index)
{
    if (page_index >= MEMORY_MAX_PAGES)
    {
        return 0;
    }

    return page_table[page_index].present;
}

void memory_get_stats(MemoryStats *stats)
{
    unsigned int i;

    if (stats == 0)
    {
        return;
    }

    stats->allocated_pages = 0;
    stats->resident_pages = 0;
    stats->free_frames = 0;
    stats->page_faults = page_fault_count;
    stats->replacements = replacement_count;

    for (i = 0; i < MEMORY_MAX_PAGES; i++)
    {
        if (page_table[i].allocated)
        {
            stats->allocated_pages++;
        }

        if (page_table[i].present)
        {
            stats->resident_pages++;
        }
    }

    for (i = 0; i < MEMORY_FRAME_COUNT; i++)
    {
        if (!frame_table[i].occupied)
        {
            stats->free_frames++;
        }
    }
}

int memory_get_page_info(unsigned int page_index, PageEntry *out)
{
    if (page_index >= MEMORY_MAX_PAGES || out == 0)
    {
        return -1;
    }

    *out = page_table[page_index];
    return 0;
}

int memory_get_frame_info(unsigned int frame_index, FrameEntry *out)
{
    if (frame_index >= MEMORY_FRAME_COUNT || out == 0)
    {
        return -1;
    }

    *out = frame_table[frame_index];
    return 0;
}
