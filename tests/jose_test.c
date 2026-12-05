#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "memory.h"
#include "io.h"
#include "filesystem.h"

static void test_memory(void)
{
    unsigned int first_page;
    unsigned int i;
    MemoryStats stats;

    memory_init();

    assert(memory_alloc_pages(5, &first_page) == 0);
    assert(first_page == 0);

    /* Load five pages into a system with only four frames. */
    for (i = 0; i < 5; i++)
    {
        assert(memory_access(first_page + i) >= 0);
    }

    assert(memory_is_resident(0) == 0);
    assert(memory_is_resident(1) == 1);
    assert(memory_is_resident(4) == 1);

    memory_get_stats(&stats);

    assert(stats.allocated_pages == 5);
    assert(stats.resident_pages == 4);
    assert(stats.page_faults == 5);
    assert(stats.replacements == 1);
    assert(stats.free_frames == 0);

    assert(memory_free_pages(first_page, 5) == 0);

    assert(memory_is_allocated(0) == 0);
    assert(memory_is_allocated(4) == 0);

    puts("[OK] Memory allocation and release");
    puts("[OK] Page table and frame table");
    puts("[OK] FIFO page replacement");
}

static void test_io(void)
{
    char input[16];
    char output[16];
    int bytes_read;

    io_init();

    assert(io_feed_input("hello") == 0);

    bytes_read = io_read(input, sizeof(input));

    assert(bytes_read == 5);
    assert(memcmp(input, "hello", 5) == 0);

    assert(io_write("miniOS output") == 0);

    assert(io_get_output(output, sizeof(output)) == 13);
    assert(strcmp(output, "miniOS output") == 0);

    puts("[OK] Input buffer");
    puts("[OK] Output buffer");
}

static void test_filesystem(void)
{
    char buffer[FS_FILE_SIZE];
    FileInfo files[FS_MAX_FILES];
    int bytes_read;
    int file_count;

    filesystem_init();

    assert(filesystem_create("notes.txt") == 0);
    assert(filesystem_exists("notes.txt") == 1);

    assert(filesystem_write("notes.txt", "miniOS Winki") == 0);

    bytes_read = filesystem_read("notes.txt", buffer, sizeof(buffer));

    assert(bytes_read == 12);
    assert(strcmp(buffer, "miniOS Winki") == 0);

    file_count = filesystem_list(files, FS_MAX_FILES);

    assert(file_count == 1);
    assert(strcmp(files[0].name, "notes.txt") == 0);
    assert(files[0].size == 12);

    assert(filesystem_delete("notes.txt") == 0);
    assert(filesystem_exists("notes.txt") == 0);

    assert(filesystem_read("missing.txt", buffer, sizeof(buffer)) == -1);

    puts("[OK] File creation and writing");
    puts("[OK] File reading and listing");
    puts("[OK] File deletion and missing-file handling");
}

int main(void)
{
    puts("=== WINKI MODULE TESTS ===");

    test_memory();
    test_io();
    test_filesystem();

    puts("");
    puts("All Winki module tests passed.");

    return 0;
}