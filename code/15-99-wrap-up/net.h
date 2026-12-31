#ifndef NET_H
#define NET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Waits for visitors on this port. Port 0: the kernel chooses a free one.
   Only this computer can connect, unless open_to_all. -1 for an error. */
int tcp_listen(uint16_t port, bool open_to_all);

/* The port on which fd is waiting. 0 for an error. */
uint16_t tcp_port(int fd);

/* Connects to an address such as "127.0.0.1". -1 for an error. */
int tcp_connect(const char *address, uint16_t port);

/* Sends everything. false if the other side is gone, or for another error. */
bool send_all(int fd, const char *data, size_t size);

/* Reads one line. The '\n' is not stored, and there is a 0 at the end.
   false: the end, an error, or a line that is too long for size. */
bool read_line(int fd, char *line, size_t size);

#endif
