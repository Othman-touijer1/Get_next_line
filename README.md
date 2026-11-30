*This project has been created as part of the 42 curriculum by ottouije.*

# get_next_line

## Description

**get_next_line** is a C function that reads a text file **one line at a time** from a file descriptor.

```c
char *get_next_line(int fd);
```

Each call returns the next line, including its terminating `\n` (except for the last line if the file does not end with one). When there is nothing left to read, or when an error occurs, it returns `NULL`. It works with regular files and with standard input.

The goal of the project is to learn:

- how a **file descriptor** and the `read` system call work (the kernel keeps the reading offset, and `read` copies a chunk of bytes into your buffer);
- how to use a **`static` variable** to keep state between calls, since global variables are forbidden;
- **dynamic memory management** (`malloc` / `free`): no leak, no double free, every allocation checked;
- how to write code that behaves the same whatever the value of `BUFFER_SIZE` (1, 42, 9999, 10000000...).

### Files

| Part | Files |
|---|---|
| Mandatory | `get_next_line.c`, `get_next_line_utils.c`, `get_next_line.h` |
| Bonus | `get_next_line_bonus.c`, `get_next_line_utils_bonus.c`, `get_next_line_bonus.h` |

The **bonus** reads from **several file descriptors at the same time** (for example fd 3, then 4, then 5, then 3 again) without losing the reading state of any of them, using **only one `static` variable**.

## Instructions

### Compilation

The project must compile with and without the `-D BUFFER_SIZE` flag. A default value (42) is defined in the header.

```sh
# Mandatory part, BUFFER_SIZE chosen at compile time
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line.c get_next_line_utils.c main.c

# Mandatory part, default BUFFER_SIZE
cc -Wall -Wextra -Werror get_next_line.c get_next_line_utils.c main.c

# Bonus part
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 get_next_line_bonus.c get_next_line_utils_bonus.c main_bonus.c
```

Compile the mandatory and the bonus files **separately**: they define the same function names.

### Usage

`main.c` is only a test program and is not part of the submission.

```c
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include "get_next_line.h"

int	main(void)
{
	int		fd;
	char	*line;

	fd = open("text.txt", O_RDONLY);
	line = get_next_line(fd);
	while (line)
	{
		printf("%s", line);
		free(line);
		line = get_next_line(fd);
	}
	close(fd);
	return (0);
}
```

The caller owns each returned line and must `free` it.

For the bonus, alternate calls between several descriptors:

```c
line = get_next_line(fd1);   /* first line of file 1  */
line = get_next_line(fd2);   /* first line of file 2  */
line = get_next_line(fd1);   /* second line of file 1 */
```

### Testing

```sh
# Output identical to the file, for several buffer sizes
cc -g -Wall -Wextra -Werror -D BUFFER_SIZE=4 get_next_line.c get_next_line_utils.c main.c
./a.out > out.txt && diff text.txt out.txt && echo OK

# Memory: allocs must equal frees, and 0 errors
valgrind --leak-check=full ./a.out 2>&1 | grep -E "heap usage|ERROR SUMMARY"

# Norm
norminette *.c *.h
```

Cases checked: empty file, file with a single line and no final `\n`, file ending with `\n`, only empty lines, a line much longer than `BUFFER_SIZE`, invalid `fd` (`-1`), standard input, and `BUFFER_SIZE` values of 1, 4, 42, 9999 and 10000000.

## Algorithm

### The problem

`read(fd, buf, BUFFER_SIZE)` is **blind**: it copies up to `BUFFER_SIZE` bytes and does not look for `\n`. It can therefore return less than a line, exactly a line, or several lines plus the beginning of the next one. Moreover, the kernel keeps the reading offset of the file: bytes already read cannot be read again (and `lseek` is forbidden). Whatever `read` took after the `\n` must be **kept by the program** for the next call.

### The solution: a persistent `stash`

A `static char *stash` holds the text that has been read but not yet returned. Each call runs three steps:

1. **`read_and_stash`**: while `stash` contains no `\n` and `read` has not returned `0`, read `BUFFER_SIZE` bytes into a buffer, terminate it with `\0`, and append it to `stash` (`ft_strjoin`, then free the old stash).
2. **`extract_line`**: copy from the start of `stash` up to and including the first `\n` (or up to the end if there is none) into a new string. This is the line that is returned.
3. **`clean_stash`**: build a new `stash` containing only what follows the `\n`. If there is nothing after it, or no `\n` at all, return `NULL`.

Example with `BUFFER_SIZE = 4` and the file `Salut\nCa va\nBye`:

| Call | Reads | `stash` after reading | Returned line | `stash` kept |
|---|---|---|---|---|
| 1 | `Salu`, `t\nCa` | `Salut\nCa` | `Salut\n` | `Ca` |
| 2 | ` va\n` | `Ca va\n` | `Ca va\n` | `NULL` |
| 3 | `Bye`, then `0` (end of file) | `Bye` | `Bye` | `NULL` |
| 4 | `0` | `NULL` | `NULL` | `NULL` |

### Why this algorithm

- **It reads as little as possible**: the loop stops as soon as a `\n` is in the `stash`. The whole file is never read at once, as the subject requires.
- **It is independent of `BUFFER_SIZE`**: with 1 there is never a surplus, with 10000000 the `stash` may hold many lines, and the logic stays the same. The buffer is allocated with `malloc` (not on the stack), so a huge `BUFFER_SIZE` cannot overflow the stack.
- **It handles the end of file**: a last line without `\n` stays in the `stash` when `read` returns `0`, and is returned as it is. The next call returns `NULL`.
- **It handles errors**: if `read` returns `-1` or an allocation fails, everything is freed and `NULL` is returned.
- **Its cost is acceptable**: every `read` appends to the `stash`, so a very long line with a very small `BUFFER_SIZE` copies the stash many times. This is the price of a simple and safe design that never reads more than needed.


### Bonus: several file descriptors

Each file descriptor has its own kernel offset, so each one has its own surplus. A single `static char *stash[FD_MAX]` array (still **one** static variable) stores one stash per fd, indexed by the fd number. `get_next_line` simply works on `stash[fd]`; the other functions are unchanged. File descriptors outside the array (`fd < 0` or `fd >= FD_MAX`) are rejected with `NULL`,

## Resources

### References

- Linux man pages: [`read(2)`](https://man7.org/linux/man-pages/man2/read.2.html), [`open(2)`](https://man7.org/linux/man-pages/man2/open.2.html), [`close(2)`](https://man7.org/linux/man-pages/man2/close.2.html), [`malloc(3)`](https://man7.org/linux/man-pages/man3/malloc.3.html), [`getrlimit(2)`](https://man7.org/linux/man-pages/man2/getrlimit.2.html)
- [File descriptor (Wikipedia)](https://en.wikipedia.org/wiki/File_descriptor)
- [USNA IC221, Class 9: The Unix Filesystem](https://www.usna.edu/Users/cs/wcbrown/courses/IC221/classes/L09/Class.html): file descriptors, the process, open-file and vnode tables


### Use of AI

I used AI solely to understand concepts and find learning resources for this project.

- **Explaining concepts**: `read`, file descriptors, the kernel tables and the offset, `static` variables, `BUFFER_SIZE`, `malloc`/`free` ownership, soft and hard limits, the stack versus the heap.
- **Guiding the design**: breaking the project into small functions (`read_and_stash`, `extract_line`, `clean_stash`) and describing each function's behavior step by step.
