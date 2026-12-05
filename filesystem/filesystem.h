
#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#define FS_MAX_FILES 8
#define FS_NAME_SIZE 24
#define FS_FILE_SIZE 128

typedef struct
{
    int used;
    char name[FS_NAME_SIZE];
    char data[FS_FILE_SIZE];
    unsigned int size;
} VirtualFile;

typedef struct
{
    char name[FS_NAME_SIZE];
    unsigned int size;
} FileInfo;

void filesystem_init(void);

int filesystem_create(const char *name);
int filesystem_write(const char *name, const char *data);
int filesystem_read(const char *name, char *buffer,
                    unsigned int capacity);
int filesystem_delete(const char *name);

int filesystem_list(FileInfo *files, unsigned int capacity);
int filesystem_exists(const char *name);

#endif
