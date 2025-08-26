#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netdb.h>
#include <arpa/inet.h> 
#include <fcntl.h>
#include <limits.h>
#include <time.h>
#include <pwd.h>
#define Line_Size 1024

char* read_script(char* buff, int fd)
{
    if(read(fd, buff,Line_Size) == -1)
    {
        perror("bad reading of file\n");
        exit(1);        
    }
    close(fd);
    return buff;
}