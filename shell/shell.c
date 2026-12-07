#include "shell.h"
#include "keyboard.h"
#include "terminal.h"
#include "process.h"
#include "threads.h"
#include "sync.h"
#include "demo.h"
#include "deadlock.h"
#include "memory.h"
#include "io.h"
#include "filesystem.h"

#include <limits.h>

#define SHELL_INPUT_SIZE 128u
#define SHELL_MAX_TOKENS 5u

static unsigned int str_length(const char *text)
{
    unsigned int len = 0u;

    if (text == 0)
    {
        return 0u;
    }

    while (text[len] != '\0')
    {
        len++;
    }

    return len;
}

static int str_equals(const char *a, const char *b)
{
    unsigned int i = 0u;

    if (a == 0 || b == 0)
    {
        return 0;
    }

    while (a[i] != '\0' && b[i] != '\0')
    {
        if (a[i] != b[i])
        {
            return 0;
        }
        i++;
    }

    return a[i] == b[i];
}

static int str_ncmp(const char *a, const char *b, unsigned int n)
{
    unsigned int i;

    if (a == 0 || b == 0)
    {
        return -1;
    }

    for (i = 0u; i < n; i++)
    {
        if (a[i] != b[i])
        {
            return (unsigned char)a[i] - (unsigned char)b[i];
        }
        if (a[i] == '\0')
        {
            return 0;
        }
    }

    return 0;
}

static int is_space(char character)
{
    return character == ' ' || character == '\t';
}

static int parse_uint(const char *text, unsigned int *out)
{
    unsigned int value = 0u;
    unsigned int i = 0u;

    if (text == 0 || out == 0 || text[0] == '\0')
    {
        return -1;
    }

    while (text[i] != '\0')
    {
        unsigned int digit;

        if (text[i] < '0' || text[i] > '9')
        {
            return -1;
        }

        digit = (unsigned int)(text[i] - '0');
        if (value > (UINT_MAX - digit) / 10u)
        {
            return -1;
        }

        value = value * 10u + digit;
        i++;
    }

    *out = value;
    return 0;
}

static void write_uint(unsigned int value)
{
    char digits[12];
    unsigned int count = 0u;

    if (value == 0u)
    {
        terminal_putchar('0');
        return;
    }

    while (value > 0u)
    {
        digits[count++] = (char)('0' + (value % 10u));
        value /= 10u;
    }

    while (count > 0u)
    {
        terminal_putchar(digits[--count]);
    }
}

static void write_int(int value)
{
    if (value < 0)
    {
        unsigned int mag = (unsigned int)(-(value + 1)) + 1u;

        terminal_putchar('-');
        write_uint(mag);
        return;
    }

    write_uint((unsigned int)value);
}

static void shell_read_line(char *buffer, unsigned int capacity)
{
    unsigned int length = 0u;
    char character;

    if (buffer == 0 || capacity == 0u)
    {
        return;
    }

    for (;;)
    {
        character = keyboard_getchar();

        if (character == '\n')
        {
            terminal_putchar('\n');
            break;
        }

        if (character == '\b')
        {
            if (length > 0u)
            {
                length--;
                terminal_putchar('\b');
            }
            continue;
        }

        if ((unsigned char)character >= 32u &&
            (unsigned char)character != 127u &&
            length + 1u < capacity)
        {
            buffer[length++] = character;
            terminal_putchar(character);
        }
    }

    buffer[length] = '\0';
}

/*
 * Tokenize line into cmd + up to 4 arguments.
 * Preserves spaces in the last argument for "io" and "write".
 */
static int tokenize_line(
    const char *line,
    char *buffer,
    const char *tokens[],
    unsigned int *token_count)
{
    unsigned int start = 0u;
    unsigned int end;
    unsigned int length;
    unsigned int pos = 0u;
    unsigned int count = 0u;
    unsigned int i;

    if (line == 0 || buffer == 0 || tokens == 0 || token_count == 0)
    {
        return -1;
    }

    while (is_space(line[start]))
    {
        start++;
    }

    end = start;
    while (line[end] != '\0')
    {
        end++;
    }

    while (end > start && is_space(line[end - 1u]))
    {
        end--;
    }

    length = end - start;
    if (length == 0u)
    {
        *token_count = 0u;
        return 0;
    }

    if (length >= SHELL_INPUT_SIZE)
    {
        return -2;
    }

    for (i = 0u; i < length; i++)
    {
        buffer[i] = line[start + i];
    }
    buffer[length] = '\0';

    while (pos < length && count < SHELL_MAX_TOKENS)
    {
        while (pos < length && is_space(buffer[pos]))
        {
            pos++;
        }

        if (pos >= length)
        {
            break;
        }

        tokens[count++] = &buffer[pos];

        if ((count == 2u && str_ncmp(tokens[0], "io", 3u) == 0) ||
            (count == 3u && str_ncmp(tokens[0], "write", 6u) == 0))
        {
            break;
        }

        while (pos < length && !is_space(buffer[pos]))
        {
            pos++;
        }

        if (pos < length)
        {
            buffer[pos++] = '\0';
        }
    }

    *token_count = count;
    return 0;
}

static void shell_print_help(void)
{
    terminal_write("Available commands:\n");
    terminal_write(" [Base]    help, clear, about\n");
    terminal_write(" [Process] ps, run <name> [arr] [burst], kill <pid>, sched <fcfs|rr> [q]\n");
    terminal_write(" [Sync]    threads, sync, deadlock\n");
    terminal_write(" [Memory]  mem, paging, alloc <n>, free <start> <n>\n");
    terminal_write(" [I/O]     io <text>\n");
    terminal_write(" [FS]      ls, touch <name>, write <name> <text>, cat <name>, rm <name>\n");
}

static void shell_print_about(void)
{
    terminal_write("miniOS - Educational Operating System\n");
    terminal_write("Architecture: x86 32-bit (GRUB Multiboot 1)\n");
    terminal_write("Language: C GNU99 freestanding and NASM\n");
    terminal_write("Version: 1.0.0\n");
}

static void cmd_ps(void)
{
    unsigned int count = process_get_count();
    unsigned int i;

    if (count == 0u)
    {
        terminal_write("No active processes.\n");
        return;
    }

    terminal_write("PID  NAME             STATE       ARR  BURST  WAIT  TAT\n");
    for (i = 0u; i < count; i++)
    {
        ProcessInfo info;

        if (process_get_info(i, &info) != 0)
        {
            continue;
        }

        write_int(info.pid);
        terminal_write("    ");
        terminal_write(info.name);
        terminal_write("  ");
        terminal_write(process_state_name(info.state));
        terminal_write("  ");
        write_uint(info.arrival_time);
        terminal_write("  ");
        write_uint(info.burst_time);
        terminal_write("  ");
        write_uint(info.waiting_time);
        terminal_write("  ");
        write_uint(info.turnaround_time);
        terminal_putchar('\n');
    }
}

static void cmd_run(const char *tokens[], unsigned int argc)
{
    unsigned int arrival = 0u;
    unsigned int burst = 4u;
    int pid;

    if (argc < 2u || argc > 4u)
    {
        terminal_write("Usage: run <name> [arrival] [burst]\n");
        return;
    }

    if (argc >= 3u && parse_uint(tokens[2], &arrival) != 0)
    {
        terminal_write("Error: invalid arrival time.\n");
        return;
    }

    if (argc == 4u && parse_uint(tokens[3], &burst) != 0)
    {
        terminal_write("Error: invalid burst time.\n");
        return;
    }

    pid = process_create(tokens[1]);
    if (pid < 0)
    {
        terminal_write("Error: cannot create process (code ");
        write_int(pid);
        terminal_write(").\n");
        return;
    }

    if (process_set_burst(pid, arrival, burst) != 0)
    {
        process_terminate(pid);
        terminal_write("Error: invalid burst parameters.\n");
        return;
    }

    terminal_write("Process created: PID=");
    write_int(pid);
    terminal_write(" arrival=");
    write_uint(arrival);
    terminal_write(" burst=");
    write_uint(burst);
    terminal_putchar('\n');
}

static void cmd_kill(const char *tokens[], unsigned int argc)
{
    unsigned int pid = 0u;

    if (argc != 2u || parse_uint(tokens[1], &pid) != 0 || pid == 0u)
    {
        terminal_write("Usage: kill <pid>\n");
        return;
    }

    if (process_terminate((int)pid) != 0)
    {
        terminal_write("Error: process not found.\n");
        return;
    }

    terminal_write("Terminated PID ");
    write_uint(pid);
    terminal_putchar('\n');
}

static void cmd_sched(const char *tokens[], unsigned int argc)
{
    SchedulerSlice slices[64];
    unsigned int slice_count = 0u;
    unsigned int quantum = 2u;
    int scheduled;
    unsigned int i;

    if (argc < 2u || argc > 3u)
    {
        terminal_write("Usage: sched <fcfs|rr> [quantum]\n");
        return;
    }

    if (str_equals(tokens[1], "fcfs"))
    {
        if (argc != 2u)
        {
            terminal_write("Usage: sched fcfs\n");
            return;
        }
        scheduled = process_schedule_fcfs(slices, 64u, &slice_count);
    }
    else if (str_equals(tokens[1], "rr"))
    {
        if (argc == 3u && (parse_uint(tokens[2], &quantum) != 0 || quantum == 0u))
        {
            terminal_write("Error: quantum must be > 0.\n");
            return;
        }
        scheduled = process_schedule_rr(quantum, slices, 64u, &slice_count);
    }
    else
    {
        terminal_write("Error: unknown scheduler. Use 'fcfs' or 'rr'.\n");
        return;
    }

    if (scheduled < 0)
    {
        terminal_write("Error: no schedulable processes (use 'run' first).\n");
        return;
    }

    terminal_write("Execution slices: ");
    for (i = 0u; i < slice_count; i++)
    {
        if (i > 0u)
        {
            terminal_write(", ");
        }
        terminal_write("P");
        write_int(slices[i].pid);
        terminal_write(":");
        write_uint(slices[i].start_time);
        terminal_write("-");
        write_uint(slices[i].end_time);
    }
    terminal_putchar('\n');
    cmd_ps();
}

static void cmd_mem(void)
{
    MemoryStats stats;

    memory_get_stats(&stats);
    terminal_write("Memory stats: allocated=");
    write_uint(stats.allocated_pages);
    terminal_write("/");
    write_uint(MEMORY_MAX_PAGES);
    terminal_write(" resident=");
    write_uint(stats.resident_pages);
    terminal_write(" free_frames=");
    write_uint(stats.free_frames);
    terminal_write(" faults=");
    write_uint(stats.page_faults);
    terminal_write(" replacements=");
    write_uint(stats.replacements);
    terminal_putchar('\n');
}

static void cmd_paging(void)
{
    unsigned int i;
    unsigned int found = 0u;

    for (i = 0u; i < MEMORY_MAX_PAGES; i++)
    {
        PageEntry entry;

        if (memory_get_page_info(i, &entry) == 0 && entry.allocated)
        {
            terminal_write("Page ");
            write_uint(i);
            terminal_write(": present=");
            write_int(entry.present);
            terminal_write(" frame=");
            write_int(entry.frame_index);
            terminal_putchar('\n');
            found++;
        }
    }

    if (found == 0u)
    {
        terminal_write("No allocated pages.\n");
    }
}

static void cmd_alloc(const char *tokens[], unsigned int argc)
{
    unsigned int count = 0u;
    unsigned int first_page = 0u;
    unsigned int i;

    if (argc != 2u || parse_uint(tokens[1], &count) != 0 || count == 0u)
    {
        terminal_write("Usage: alloc <n>\n");
        return;
    }

    if (memory_alloc_pages(count, &first_page) != 0)
    {
        terminal_write("Error: insufficient contiguous virtual pages.\n");
        return;
    }

    terminal_write("Allocated pages ");
    write_uint(first_page);
    terminal_write("..");
    write_uint(first_page + count - 1u);
    terminal_putchar('\n');

    for (i = 0u; i < count; i++)
    {
        int frame = memory_access(first_page + i);

        terminal_write("  access page ");
        write_uint(first_page + i);
        terminal_write(" -> frame ");
        write_int(frame);
        terminal_putchar('\n');
    }

    cmd_mem();
}

static void cmd_free(const char *tokens[], unsigned int argc)
{
    unsigned int start_page = 0u;
    unsigned int count = 0u;

    if (argc != 3u ||
        parse_uint(tokens[1], &start_page) != 0 ||
        parse_uint(tokens[2], &count) != 0 ||
        count == 0u)
    {
        terminal_write("Usage: free <start> <n>\n");
        return;
    }

    if (memory_free_pages(start_page, count) != 0)
    {
        terminal_write("Error: invalid page range or unallocated pages.\n");
        return;
    }

    terminal_write("Freed ");
    write_uint(count);
    terminal_write(" page(s) starting at ");
    write_uint(start_page);
    terminal_putchar('\n');
}

static void cmd_io(const char *tokens[], unsigned int argc)
{
    char in_buf[IO_BUFFER_SIZE];
    char out_buf[IO_BUFFER_SIZE];
    int read_len;
    int out_len;

    if (argc != 2u || str_length(tokens[1]) == 0u)
    {
        terminal_write("Usage: io <text>\n");
        return;
    }

    if (io_feed_input(tokens[1]) != 0)
    {
        io_init();
        if (io_feed_input(tokens[1]) != 0)
        {
            terminal_write("Error: input exceeds IO buffer capacity.\n");
            return;
        }
    }

    read_len = io_read(in_buf, sizeof(in_buf));
    if (read_len < 0)
    {
        terminal_write("Error: IO read failed.\n");
        return;
    }

    if (io_write(in_buf) != 0)
    {
        io_init();
        if (io_write(in_buf) != 0)
        {
            terminal_write("Error: output exceeds IO buffer capacity.\n");
            return;
        }
    }

    out_len = io_get_output(out_buf, sizeof(out_buf));
    if (out_len < 0)
    {
        terminal_write("Error: IO output retrieval failed.\n");
        return;
    }

    terminal_write("IO output (");
    write_int(out_len);
    terminal_write(" bytes): ");
    terminal_write(out_buf);
    terminal_putchar('\n');
}

static void cmd_ls(void)
{
    FileInfo files[FS_MAX_FILES];
    int count = filesystem_list(files, FS_MAX_FILES);
    int i;

    if (count <= 0)
    {
        terminal_write("Filesystem is empty.\n");
        return;
    }

    for (i = 0; i < count; i++)
    {
        terminal_write("  ");
        terminal_write(files[i].name);
        terminal_write(" (");
        write_uint(files[i].size);
        terminal_write(" bytes)\n");
    }
}

static void cmd_fs_write(const char *tokens[], unsigned int argc)
{
    if (argc != 3u)
    {
        terminal_write("Usage: write <name> <content>\n");
        return;
    }

    if (filesystem_write(tokens[1], tokens[2]) != 0)
    {
        terminal_write("Error: cannot write file (missing or too large).\n");
        return;
    }

    terminal_write("Updated file '");
    terminal_write(tokens[1]);
    terminal_write("'.\n");
}

static void cmd_fs_cat(const char *tokens[], unsigned int argc)
{
    char buffer[FS_FILE_SIZE];

    if (argc != 2u)
    {
        terminal_write("Usage: cat <name>\n");
        return;
    }

    if (filesystem_read(tokens[1], buffer, sizeof(buffer)) < 0)
    {
        terminal_write("Error: file not found.\n");
        return;
    }

    terminal_write(buffer);
    terminal_putchar('\n');
}

void shell_initialize(void)
{
    keyboard_init();
}

void shell_execute_line(const char *line)
{
    char buffer[SHELL_INPUT_SIZE];
    const char *tokens[SHELL_MAX_TOKENS];
    unsigned int argc = 0u;
    int status;

    status = tokenize_line(line, buffer, tokens, &argc);
    if (status == -2)
    {
        terminal_write("Error: command too long.\n");
        return;
    }
    if (status != 0 || argc == 0u)
    {
        return;
    }

    if (str_equals(tokens[0], "help"))
    {
        shell_print_help();
    }
    else if (str_equals(tokens[0], "clear"))
    {
        terminal_initialize();
    }
    else if (str_equals(tokens[0], "about"))
    {
        shell_print_about();
    }
    else if (str_equals(tokens[0], "ps"))
    {
        cmd_ps();
    }
    else if (str_equals(tokens[0], "run"))
    {
        cmd_run(tokens, argc);
    }
    else if (str_equals(tokens[0], "kill"))
    {
        cmd_kill(tokens, argc);
    }
    else if (str_equals(tokens[0], "sched"))
    {
        cmd_sched(tokens, argc);
    }
    else if (str_equals(tokens[0], "threads"))
    {
        terminal_write(threads_demo() == 0
                           ? "[OK] Threads demo passed (counter=10).\n"
                           : "[FAIL] Threads demo failed.\n");
    }
    else if (str_equals(tokens[0], "sync"))
    {
        terminal_write(synchronization_demo() == 0
                           ? "[OK] Synchronization demo passed.\n"
                           : "[FAIL] Synchronization demo failed.\n");
    }
    else if (str_equals(tokens[0], "deadlock"))
    {
        terminal_write(deadlock_demo() == 0
                           ? "[OK] Deadlock detection demo passed (safe + circular).\n"
                           : "[FAIL] Deadlock detection demo failed.\n");
    }
    else if (str_equals(tokens[0], "mem"))
    {
        cmd_mem();
    }
    else if (str_equals(tokens[0], "paging"))
    {
        cmd_paging();
    }
    else if (str_equals(tokens[0], "alloc"))
    {
        cmd_alloc(tokens, argc);
    }
    else if (str_equals(tokens[0], "free"))
    {
        cmd_free(tokens, argc);
    }
    else if (str_equals(tokens[0], "io"))
    {
        cmd_io(tokens, argc);
    }
    else if (str_equals(tokens[0], "ls"))
    {
        cmd_ls();
    }
    else if (str_equals(tokens[0], "touch"))
    {
        if (argc != 2u)
        {
            terminal_write("Usage: touch <name>\n");
        }
        else if (filesystem_create(tokens[1]) != 0)
        {
            terminal_write("Error: cannot create file.\n");
        }
        else
        {
            terminal_write("Created file '");
            terminal_write(tokens[1]);
            terminal_write("'.\n");
        }
    }
    else if (str_equals(tokens[0], "write"))
    {
        cmd_fs_write(tokens, argc);
    }
    else if (str_equals(tokens[0], "cat"))
    {
        cmd_fs_cat(tokens, argc);
    }
    else if (str_equals(tokens[0], "rm"))
    {
        if (argc != 2u)
        {
            terminal_write("Usage: rm <name>\n");
        }
        else if (filesystem_delete(tokens[1]) != 0)
        {
            terminal_write("Error: file not found.\n");
        }
        else
        {
            terminal_write("Deleted file '");
            terminal_write(tokens[1]);
            terminal_write("'.\n");
        }
    }
    else
    {
        terminal_write("Unknown command: ");
        terminal_write(tokens[0]);
        terminal_write("\nType 'help' to see available commands.\n");
    }
}

void shell_run(void)
{
    char input[SHELL_INPUT_SIZE];

    terminal_write("Type 'help' to see available commands.\n\n");

    for (;;)
    {
        terminal_write("miniOS> ");

        shell_read_line(input, SHELL_INPUT_SIZE);
        shell_execute_line(input);
    }
}
