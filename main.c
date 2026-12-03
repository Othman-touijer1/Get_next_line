#include "get_next_line_bonus.h"
#include <stdio.h>

int main()
{
    int fd1;
    int fd2;
    char *str;
    char *dest;
    fd1 = open("test.txt", O_RDONLY);
    fd2 = open("best.txt", O_RDONLY);

    str = get_next_line(fd1);
    dest = get_next_line(fd2);
    while(str || dest)
    {
         printf("%s\n", str);
         printf("%s\n", dest);
         str = get_next_line(fd1);
         dest = get_next_line(fd2);
    }
    return(0);
}