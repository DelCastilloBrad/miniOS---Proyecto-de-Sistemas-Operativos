
#include "filesystem.h"

static VirtualFile file_table[FS_MAX_FILES];

static unsigned int string_length(const char *text)
{
    unsigned int length = 0;

    while (text[length] != '\0')
    {
        length++;
    }

    return length;
}

static int string_equal(const char *a, const char *b)
{
    unsigned int i = 0;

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

static void string_copy(char *destination, const char *source,
                        unsigned int capacity)
{
    unsigned int i = 0;

    while (i + 1 < capacity && source[i] != '\0')
    {
        destination[i] = source[i];
        i++;
    }

    destination[i] = '\0';
}

static int find_file(const char *name)
{
    unsigned int i;

    for (i = 0; i < FS_MAX_FILES; i++)
    {
        if (file_table[i].used &&
            string_equal(file_table[i].name, name))
        {
            return (int)i;
        }
    }

    return -1;
}

void filesystem_init(void)
{
    unsigned int i;
    unsigned int j;

    for (i = 0; i < FS_MAX_FILES; i++)
    {
        file_table[i].used = 0;
        file_table[i].size = 0;

        for (j = 0; j < FS_NAME_SIZE; j++)
        {
            file_table[i].name[j] = '\0';
        }

        for (j = 0; j < FS_FILE_SIZE; j++)
        {
            file_table[i].data[j] = '\0';
        }
    }
}

int filesystem_exists(const char *name)
{
    if (name == 0 || name[0] == '\0')
    {
        return 0;
    }

    return find_file(name) >= 0;
}

int filesystem_create(const char *name)
{
    unsigned int i;
    unsigned int length;

    if (name == 0 || name[0] == '\0')
    {
        return -1;
    }

    length = string_length(name);

    if (length >= FS_NAME_SIZE || find_file(name) >= 0)
    {
        return -1;
    }

    for (i = 0; i < FS_MAX_FILES; i++)
    {
        if (!file_table[i].used)
        {
            file_table[i].used = 1;
            file_table[i].size = 0;
            string_copy(file_table[i].name, name, FS_NAME_SIZE);
            file_table[i].data[0] = '\0';
            return 0;
        }
    }

    return -1;
}

int filesystem_write(const char *name, const char *data)
{
    int index;
    unsigned int length;

    if (name == 0 || data == 0)
    {
        return -1;
    }

    index = find_file(name);

    if (index < 0)
    {
        return -1;
    }

    length = string_length(data);

    if (length >= FS_FILE_SIZE)
    {
        return -1;
    }

    string_copy(file_table[index].data, data, FS_FILE_SIZE);
    file_table[index].size = length;

    return 0;
}

int filesystem_read(const char *name, char *buffer,
                    unsigned int capacity)
{
    int index;
    unsigned int i;
    unsigned int size;

    if (name == 0 || buffer == 0)
    {
        return -1;
    }

    index = find_file(name);

    if (index < 0)
    {
        return -1;
    }

    size = file_table[index].size;

    if (capacity <= size)
    {
        return -1;
    }

    for (i = 0; i < size; i++)
    {
        buffer[i] = file_table[index].data[i];
    }

    buffer[size] = '\0';
    return (int)size;
}

int filesystem_delete(const char *name)
{
    int index;
    unsigned int i;

    if (name == 0)
    {
        return -1;
    }

    index = find_file(name);

    if (index < 0)
    {
        return -1;
    }

    file_table[index].used = 0;
    file_table[index].size = 0;

    for (i = 0; i < FS_NAME_SIZE; i++)
    {
        file_table[index].name[i] = '\0';
    }

    for (i = 0; i < FS_FILE_SIZE; i++)
    {
        file_table[index].data[i] = '\0';
    }

    return 0;
}

int filesystem_list(FileInfo *files, unsigned int capacity)
{
    unsigned int i;
    unsigned int count = 0;

    if (files == 0 && capacity > 0)
    {
        return -1;
    }

    for (i = 0; i < FS_MAX_FILES; i++)
    {
        if (file_table[i].used)
        {
            if (count >= capacity)
            {
                return -1;
            }

            string_copy(files[count].name, file_table[i].name,
                        FS_NAME_SIZE);
            files[count].size = file_table[i].size;
            count++;
        }
    }

    return (int)count;
}
