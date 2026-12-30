#ifndef FS_H
#define FS_H

// A small file system in RAM. Everything is lost at power off.
// There are no subdirectories: all files are in one list.

#define FS_NAME_SIZE 16         // Including the terminating '\0'

enum fs_result {
    FS_OK,
    FS_NOT_FOUND,
    FS_BAD_NAME,                // Empty or too long
    FS_TOO_MANY_FILES,
    FS_DISK_FULL
};

void fs_init();                 // Start with an empty disk

// Both create the file if needed. On an error, nothing is changed.
enum fs_result fs_write(const char *name, const char *data, unsigned int size);   // Replace the contents
enum fs_result fs_append(const char *name, const char *data, unsigned int size);  // Add to the end

// Copy up to size bytes, starting offset bytes into the file.
// Returns the number of bytes copied (0 at the end), or -1 if not found.
int fs_read(const char *name, unsigned int offset, char *buf, unsigned int size);

enum fs_result fs_remove(const char *name);

void fs_list();                 // Print every file and the blocks it uses

#endif
