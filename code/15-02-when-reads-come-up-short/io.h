#ifndef IO_H
#define IO_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>

/* Reads until size bytes are there, or until the end. Returns how many it
   were: fewer than size only at the end. -1 for an error, see errno. */
ssize_t read_all(int fd, void *buffer, size_t size);

/* Writes everything. false for an error, see errno. */
bool write_all(int fd, const void *data, size_t size);

#endif
