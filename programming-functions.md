# C I/O, Sockets & Memory Reference

A complete reference guide for building a custom TCP/HTTP server in C, organized both by **abstraction layer** and **functional category**.

---

## 1. Abstraction Layers (Top to Bottom)

| Abstraction Layer                                            | Handle / Type       | Primary Headers                                              | Functions                                                                                                                                                                                                                                                                | How It Works & Golden Rules                                                                                                                                                      |
| :----------------------------------------------------------- | :------------------ | :----------------------------------------------------------- | :----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Layer 3: High-Level C Streams**<br>_(User-Space Buffered)_ | `FILE*`             | `<stdio.h>`                                                  | **Open/Close:** `fopen()`, `fdopen()`, `fclose()`<br>**Read:** `fread()`, `fgets()`, `getline()`, `fscanf()`<br>**Write:** `fwrite()`, `fprintf()`, `printf()`, `puts()`, `fputs()`                                                                                      | Batches syscalls in a hidden ~4KB user-space RAM buffer for speed. Auto-handles lines (`\n`) and formatting.<br>**Rule:** Never mix with Layer 2 on the same socket.             |
| **Layer 2: POSIX Descriptors**<br>_(Unbuffered OS Syscalls)_ | `int fd`            | `<unistd.h>`<br>`<fcntl.h>`<br>`<stdio.h>` _(for `dprintf`)_ | **Open/Close:** `open()`, `close()`<br>**Read/Write:** `read()`, `write()`, `dprintf()`                                                                                                                                                                                  | Hands bytes straight to the OS kernel immediately with zero hidden buffering. Works identically on files, pipes, and sockets. _(Used by your HTTP engine.)_                      |
| **Layer 1: Network Sockets**<br>_(TCP / UDP Transport)_      | `int fd` _(socket)_ | `<sys/socket.h>`<br>`<arpa/inet.h>`<br>`<netinet/in.h>`      | **Lifecycle:** `socket()`, `bind()`, `listen()`, `accept()`, `setsockopt()`, `shutdown()`<br>**I/O:** `recv()`, `send()`, `recvfrom()`, `sendto()`                                                                                                                       | Extends Layer 2 with TCP/UDP networking controls (`MSG_PEEK`, `SO_REUSEADDR`, IP addresses). When `flags == 0`, `recv()`/`send()` drop straight into Layer 2 `read()`/`write()`. |
| **Layer 0: RAM & Strings**<br>_(Pure CPU / No OS I/O)_       | `void*` / `char*`   | `<string.h>`<br>`<stdio.h>` _(for `snprintf`/`sscanf`)_      | **Binary-Safe:** `sizeof()`, `memcpy()`, `memset()`, `memcmp()`, `memmove()`<br>**Strings (`\0`):** `strlen()`, `strcmp()`, `strcasecmp()`, `strncmp()`, `strcspn()`, `strspn()`, `strstr()`, `strchr()`, `strrchr()`, `strcpy()`, `strncpy()`, `snprintf()`, `sscanf()` | Pure in-memory pointer math before or after bytes cross the OS boundary.<br>**Rule:** Binary functions use exact byte counts (`n`); string functions stop at the first `\0`.     |

---

## 2. Exact Equivalencies (100% Identical Behavior)

- **`read(fd, buf, n)`** == **`recv(fd, buf, n, 0)`** _(on POSIX sockets when `flags == 0`)_
- **`write(fd, buf, n)`** == **`send(fd, buf, n, 0)`** _(on POSIX sockets when `flags == 0`)_
- **`printf(fmt, ...)`** == **`fprintf(stdout, fmt, ...)`** _(`printf` is a direct wrapper around `fprintf`)_
- **`puts(s)`** == **`printf("%s\n", s)`** _(`puts` automatically appends a newline)_
- **`fopen(path, "r")`** == **`fdopen(open(path, O_RDONLY), "r")`** _(`fopen` opens the `fd` and wraps it in one step)_
- **`perror(msg)`** == **`fprintf(stderr, "%s: %s\n", msg, strerror(errno))`** _(requires `<errno.h>` and `<string.h>`)_

---

## 3. Detailed Function Breakdown

### A. Reading Functions

| Function                          | Header           | Input                       | Reads What?                       | Stops When?                             | Adds `\0`? |   Buffered?   |
| :-------------------------------- | :--------------- | :-------------------------- | :-------------------------------- | :-------------------------------------- | :--------: | :-----------: |
| **`read(fd, buf, n)`**            | `<unistd.h>`     | `int fd`                    | Raw bytes (files, sockets, pipes) | Any bytes arrive (up to `n`)            |     No     |  No (Kernel)  |
| **`recv(fd, buf, n, f)`**         | `<sys/socket.h>` | `int fd` (socket)           | Raw bytes + socket flags          | Any bytes arrive (unless `MSG_WAITALL`) |     No     |  No (Kernel)  |
| **`recvfrom(...)`**               | `<sys/socket.h>` | `int fd` (UDP)              | Raw bytes + sender IP/port        | 1 datagram packet arrives               |     No     |  No (Kernel)  |
| **`fread(b, sz, c, fp)`**         | `<stdio.h>`      | `FILE*`                     | Raw bytes / structs               | `sz * c` bytes read or `EOF`            |     No     | Yes (`FILE*`) |
| **`fgets(buf, n, fp)`**           | `<stdio.h>`      | `FILE*`                     | Text lines                        | `\n`, `EOF`, or `n - 1`                 |  **Yes**   | Yes (`FILE*`) |
| **`getline(&b, &n, fp)`**         | `<stdio.h>`      | `FILE*`                     | Dynamic full lines (`malloc`)     | `\n` or `EOF`                           |  **Yes**   | Yes (`FILE*`) |
| **`scanf` / `fscanf` / `sscanf`** | `<stdio.h>`      | `stdin` / `FILE*` / `char*` | Parsed types (`%d`, `%s`)         | Whitespace or format mismatch           |  **Yes**   |      Yes      |

### B. Writing & Formatting Functions

| Function                         | Header           | Output            |   Formats (`%s`, `%d`)?    | Writes Where?                                 |         Immediate?          |
| :------------------------------- | :--------------- | :---------------- | :------------------------: | :-------------------------------------------- | :-------------------------: |
| **`write(fd, buf, n)`**          | `<unistd.h>`     | `int fd`          |       No (raw bytes)       | Files, sockets, pipes                         |        Yes (Kernel)         |
| **`send(fd, buf, n, f)`**        | `<sys/socket.h>` | `int fd` (socket) |   No (raw bytes + flags)   | Sockets only                                  |        Yes (Kernel)         |
| **`sendto(...)`**                | `<sys/socket.h>` | `int fd` (UDP)    | No (raw bytes + target IP) | UDP sockets                                   |        Yes (Kernel)         |
| **`fwrite(b, sz, c, fp)`**       | `<stdio.h>`      | `FILE*`           |       No (raw bytes)       | Files / streams                               |        No (Buffered)        |
| **`dprintf(fd, fmt, ...)`**      | `<stdio.h>`      | `int fd`          |          **Yes**           | Files, sockets, pipes                         |        Yes (Kernel)         |
| **`printf(fmt, ...)`**           | `<stdio.h>`      | `stdout`          |          **Yes**           | Terminal screen                               |     No (Line-buffered)      |
| **`fprintf(fp, fmt, ...)`**      | `<stdio.h>`      | `FILE*`           |          **Yes**           | `stderr`, `stdout`, `fopen` files             | No (`stderr` is unbuffered) |
| **`sprintf(buf, fmt, ...)`**     | `<stdio.h>`      | `char*`           |          **Yes**           | RAM buffer (**unsafe**, no size limit)        |          N/A (RAM)          |
| **`snprintf(buf, n, fmt, ...)`** | `<stdio.h>`      | `char*`           |          **Yes**           | RAM buffer (**safe**, caps at `n - 1` + `\0`) |          N/A (RAM)          |
| **`puts(str)`**                  | `<stdio.h>`      | `stdout`          |             No             | Terminal screen + auto `\n`                   |     No (Line-buffered)      |
| **`fputs(str, fp)`**             | `<stdio.h>`      | `FILE*`           |             No             | `FILE*` stream (no auto `\n`)                 |        No (Buffered)        |

### C. Opening & Closing Descriptors / Streams

| Open Function           | Close Function                   | Header(s)                      | Input                  | Returns         | Layer                                 |
| :---------------------- | :------------------------------- | :----------------------------- | :--------------------- | :-------------- | :------------------------------------ |
| **`socket(...)`**       | `close(fd)`                      | `<sys/socket.h>`, `<unistd.h>` | Domain, type, protocol | `int fd`        | Layer 1 (Network Socket)              |
| **`accept(fd, ...)`**   | `close(fd)`                      | `<sys/socket.h>`, `<unistd.h>` | Listening `socket_fd`  | `int client_fd` | Layer 1 (Client Socket)               |
| **`open(path, flags)`** | `close(fd)`                      | `<fcntl.h>`, `<unistd.h>`      | File path string       | `int fd`        | Layer 2 (POSIX Descriptor)            |
| **`fopen(path, mode)`** | `fclose(fp)`                     | `<stdio.h>`                    | File path string       | `FILE*`         | Layer 3 (Buffered Stream)             |
| **`fdopen(fd, mode)`**  | `fclose(fp)` _(closes `fd` too)_ | `<stdio.h>`                    | Existing `int fd`      | `FILE*`         | Wraps Layer 2 `fd` in Layer 3 `FILE*` |

### D. String & Memory Operations

| Function                                | Header                | Works On           | Stops At                         | Purpose                                 | Binary Safe (`0x00` inside)? |
| :-------------------------------------- | :-------------------- | :----------------- | :------------------------------- | :-------------------------------------- | :--------------------------: |
| **`sizeof(x)`**                         | _(built-in operator)_ | Any type / array   | Compile-time byte size           | Total byte capacity of array or struct  |           **Yes**            |
| **`strlen(s)`**                         | `<string.h>`          | `char*` string     | First `'\0'` byte                | String length                           |              No              |
| **`strcmp` / `strcasecmp` / `strncmp`** | `<string.h>`          | `char*` strings    | First `'\0'` (or `n`)            | Case-sensitive / insensitive comparison |              No              |
| **`strcspn(s, reject)`**                | `<string.h>`          | `char*` string     | First char in `reject` or `'\0'` | Find index of `\r` or `\n` to strip     |              No              |
| **`strspn(s, accept)`**                 | `<string.h>`          | `char*` string     | First char NOT in `accept`       | Skip leading spaces (`" "`)             |              No              |
| **`strstr(hay, needle)`**               | `<string.h>`          | `char*` string     | First match or `'\0'`            | Find `"\r\n\r\n"` or `"?"`              |              No              |
| **`strchr` / `strrchr`**                | `<string.h>`          | `char*` string     | First / last char match          | Find `':'` in header or `'.'` extension |              No              |
| **`strcpy` / `strncpy`**                | `<string.h>`          | `char*` string     | `'\0'` (or `n`)                  | Copy text strings                       |              No              |
| **`memcpy` / `memmove`**                | `<string.h>`          | `void*` raw memory | Exact `n` bytes                  | Copy raw bytes (images, audio, structs) |           **Yes**            |
| **`memset(dst, val, n)`**               | `<string.h>`          | `void*` raw memory | Exact `n` bytes                  | Zero out or fill buffers                |           **Yes**            |
| **`memcmp(s1, s2, n)`**                 | `<string.h>`          | `void*` raw memory | Exact `n` bytes                  | Compare raw byte buffers                |           **Yes**            |

---
