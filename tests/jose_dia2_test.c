#include <stdio.h>
#include <string.h>

#include "../memory/memory.h"
#include "../io/io.h"
#include "../filesystem/filesystem.h"

static int passed = 0;
static int failed = 0;

static void check(int condition, const char *description)
{
    if (condition)
    {
        printf("[OK] %s\n", description);
        passed++;
    }
    else
    {
        printf("[FAIL] %s\n", description);
        failed++;
    }
}

static void test_memory(void)
{
    unsigned int first_page;
    unsigned int i;
    int frame;
    PageEntry page;
    MemoryStats stats;

    printf("\n=== MEMORY TESTS ===\n");

    memory_init();

    check(memory_alloc_pages(5, &first_page) == 0,
          "Allocate five consecutive pages");

    for (i = 0; i < 5; i++)
    {
        frame = memory_access(first_page + i);

        check(frame >= 0,
              "Access allocated page");
    }

    memory_get_stats(&stats);

    check(stats.allocated_pages == 5,
          "Allocated page count");

    check(stats.resident_pages == 4,
          "Only four pages remain resident");

    check(stats.replacements == 1,
          "First FIFO replacement");

    check(memory_get_page_info(first_page, &page) == 0 &&
              page.allocated &&
              !page.present,
          "Oldest page was replaced");

    frame = memory_access(first_page);

    check(frame >= 0,
          "Access replaced page again");

    memory_get_page_info(first_page + 1, &page);

    check(!page.present,
          "Second oldest page was replaced");

    memory_get_stats(&stats);

    check(stats.replacements == 2,
          "Second FIFO replacement");

    check(memory_get_page_info(100, &page) == -1,
          "Reject invalid page index");

    check(memory_get_page_info(first_page, NULL) == -1,
          "Reject null page information output");

    check(memory_alloc_pages(0, &first_page) == -1,
          "Reject zero-page allocation");

    check(memory_free_pages(first_page, 5) == 0,
          "Release allocated pages");

    memory_get_stats(&stats);

    check(stats.allocated_pages == 0,
          "All pages released");

    check(stats.free_frames == 4,
          "All frames available after release");
}

static void test_io(void)
{
    char input[IO_BUFFER_SIZE];
    char output[IO_BUFFER_SIZE];
    char oversized[IO_BUFFER_SIZE + 1];
    int result;
    unsigned int i;

    printf("\n=== INPUT/OUTPUT TESTS ===\n");

    io_init();

    check(io_feed_input("hola miniOS") == 0,
          "Feed input buffer");

    result = io_read(input, sizeof(input));

    check(result == 11 &&
              strcmp(input, "hola miniOS") == 0,
          "Read input data");

    check(io_write("miniOS output") == 0,
          "Write output data");

    result = io_get_output(output, sizeof(output));

    check(result >= 0 &&
              strcmp(output, "miniOS output") == 0,
          "Retrieve output data");

    check(io_feed_input(NULL) == -1,
          "Reject null input");

    check(io_read(NULL, sizeof(input)) == -1,
          "Reject null read buffer");

    check(io_read(input, 0) == -1,
          "Reject zero read capacity");

    check(io_write(NULL) == -1,
          "Reject null output");

    check(io_get_output(NULL, sizeof(output)) == -1,
          "Reject null output buffer");

    for (i = 0; i < IO_BUFFER_SIZE; i++)
        oversized[i] = 'X';

    oversized[IO_BUFFER_SIZE] = '\0';

    check(io_feed_input(oversized) == -1,
          "Reject oversized input");

    check(io_write(oversized) == -1,
          "Reject oversized output");

    /* Circular wrap-around and atomic overflow rejection tests. */
    {
        char wrap_chunk[81];
        char wrap_read[81];
        IoStats stats;

        for (i = 0; i < 80; i++)
            wrap_chunk[i] = 'A';
        wrap_chunk[80] = '\0';

        io_init();
        check(io_feed_input(wrap_chunk) == 0 &&
                  io_read(wrap_read, sizeof(wrap_read)) == 80 &&
                  io_feed_input(wrap_chunk) == 0 &&
                  io_read(wrap_read, sizeof(wrap_read)) == 80 &&
                  strcmp(wrap_read, wrap_chunk) == 0,
              "Circular input buffer wraps around cleanly");

        check(io_write(wrap_chunk) == 0 &&
                  io_get_output(wrap_read, sizeof(wrap_read)) == 80 &&
                  io_write(wrap_chunk) == 0 &&
                  io_get_output(wrap_read, sizeof(wrap_read)) == 80 &&
                  strcmp(wrap_read, wrap_chunk) == 0,
              "Circular output buffer wraps around and drains cleanly");

        /* Partial overflow must not mutate buffer. */
        check(io_feed_input("abc") == 0 &&
                  io_feed_input(oversized) == -1 &&
                  io_read(wrap_read, sizeof(wrap_read)) == 3 &&
                  strcmp(wrap_read, "abc") == 0,
              "Atomic rejection leaves existing ring data intact");

        io_get_stats(&stats);
        check(stats.input_used == 0u &&
                  stats.output_used == 0u &&
                  stats.total_in_bytes == 163u &&
                  stats.total_out_bytes == 160u,
              "Circular IO stats track cumulative bytes");
    }
}

static void test_filesystem(void)
{
    char buffer[FS_FILE_SIZE + 1];
    FileInfo files[FS_MAX_FILES];
    char name[FS_NAME_SIZE];
    unsigned int i;
    int result;

    printf("\n=== FILESYSTEM TESTS ===\n");

    filesystem_init();

    check(filesystem_create("notes.txt") == 0,
          "Create file");

    check(filesystem_exists("notes.txt") == 1,
          "Find existing file");

    check(filesystem_write("notes.txt", "Hello miniOS") == 0,
          "Write file content");

    result = filesystem_read("notes.txt",
                             buffer,
                             sizeof(buffer));

    check(result == 12 &&
              strcmp(buffer, "Hello miniOS") == 0,
          "Read file content");

    check(filesystem_create("notes.txt") == -1,
          "Reject duplicate file");

    check(filesystem_read("missing.txt",
                          buffer,
                          sizeof(buffer)) == -1,
          "Reject reading missing file");

    check(filesystem_write("missing.txt", "data") == -1,
          "Reject writing missing file");

    check(filesystem_delete("missing.txt") == -1,
          "Reject deleting missing file");

    check(filesystem_read("notes.txt", buffer, 1) == -1,
          "Reject insufficient read capacity");

    check(filesystem_create(NULL) == -1,
          "Reject null filename");

    check(filesystem_create("") == -1,
          "Reject empty filename");

    result = filesystem_list(files, FS_MAX_FILES);

    check(result == 1,
          "List existing files");

    check(filesystem_delete("notes.txt") == 0,
          "Delete existing file");

    check(filesystem_exists("notes.txt") == 0,
          "Deleted file no longer exists");

    /*
     * Fill the filesystem to its maximum capacity.
     */
    for (i = 0; i < FS_MAX_FILES; i++)
    {
        name[0] = 'f';
        name[1] = (char)('0' + i);
        name[2] = '\0';

        result = filesystem_create(name);

        if (result != 0)
            break;
    }

    check(i == FS_MAX_FILES,
          "Create files up to maximum capacity");

    check(filesystem_create("overflow") == -1,
          "Reject file beyond capacity");

    check(filesystem_list(files, FS_MAX_FILES) == FS_MAX_FILES,
          "List all files");

    check(filesystem_list(files, 0) == -1,
          "Reject zero list capacity");

    check(filesystem_delete("f0") == 0,
          "Delete file to free a slot");

    check(filesystem_create("replacement") == 0,
          "Reuse freed file slot");
}

int main(void)
{
    printf("=== WINKI DAY 2 TESTS ===\n");

    test_memory();
    test_io();
    test_filesystem();

    printf("\n============================\n");
    printf("Tests passed: %d\n", passed);
    printf("Tests failed: %d\n", failed);

    if (failed == 0)
    {
        printf("\nAll Winki Day 2 tests passed.\n");
        return 0;
    }

    printf("\nSome Winki Day 2 tests failed.\n");
    return 1;
}
