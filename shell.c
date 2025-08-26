/*
**********************************Dokumentacia**********************************
Vytvorenie vlastného shellu:
Splnene úlohy: 1, 14, 17, 22, 24, 28, 30
Na zapnutie klient servera treba ./shell -s -p cislo a potom ./shell -c -p cislo
V offline režime beží ./shell.
Túto úlohu sa my podarilo v podstate po neskorom odovzdaní vyriešiť:
Všetky znaky sú podporované. \ znak iba ruší niektore špecialne znaky: # "".
Klient a server vedia spolu komunikovať, možno sú tam nejaké neošetrené prípady,
napríklad help nefunguje s > a pod.
Zároveň server počas fungovania klientu neberie žiadny výstup. Keby som mohol 
rozšíriť program, tak by som takéto veci riešil cez Super usera, ktorý by bol tiež
pripojený na server cez sockety a thready. Ip na socketoch berie iba localhosta defaulne.
Po skončení klienta server pracujé ako má. Vie vykonávať <> | príkazy bez vačších problémov.
1. funguje len v defaultnom režime, teda keď sa spusti iba ./shell a iba jendorázovo.
1. je prilinkovaná k programu v samostanej knižnici vrámci 17.
Klient aj server vie použiť prompt príkaz, len musí byť zadaný v spravnom formate:
_ printne medzery  t -čas  m - stroj  u -usera @ - zavináč. To sa  dosahuje pomocou
premenných prostredia, ktoré existuju vramci 1 procesu a vždý sa formáť nastavý na začiatku programu.
Program vie zapnuť aj logy, ale len vrámci servera. Môže sa zapnúť aj počas behu client-servera,
ale len serverom na začiatku.
Program vie byť skompilovany cez makefile, ktorý nalinkuje aj knižnicu. Cez make clean vymaže
 aj output file aby mohol byť program cez makefile neustále upravovaný.
*/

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

#include "lib.h"


#define Line_Size 1024
#define Command_Size 100

typedef struct Socket_keeper
{
    int socket1;
    int socket2;

} Sockk;

void cmd_help(char mode, Sockk sk, int fd)
{
    char *help = 
    "***********************************\n"
    "*  Autor: Imrich Discantiny       *\n"
    "*  Ineraktívny shell na vykonanie *\n"
    "*  linuxových a interných príkazov*\n"
    "*  Interne prikazy:               *\n"
    "* -help: pomoc                    *\n"
    "* -quit: ukoncenie spojenia       *\n"
    "* -halt: ukoncenie programu       *\n"
    "*  prepinače:                     *\n"
    "* -s server:                      *\n"
    "* -c client:                      *\n"
    "* -p port cislo:                  *\n"
    "* -f subor:  jednorazovo v serveri*\n"
    "* -l subor: log                   *\n"
    "***********************************\n\0";
    if (mode== 0) printf("%s", help);// if offline than printf

    else if (mode == 2)// it can also be redirected to file
    {
        int saved_stdout = dup(1);
        dup2(fd, 1);
        printf("%s", help);
        dup2(saved_stdout, 1);
        close(fd);
    }
    else write(sk.socket1, help, strlen(help));// otherwise redirect ouput to socket

    return;
}

Sockk set_client_side(int sock_num)
{
    int n, listener = 0, socknum, blen = 512;
    char buff[512];
    struct sockaddr_in client_addr; 
    Sockk sk;
   
   
    listener = socket(AF_INET, SOCK_STREAM, 0);
    if(listener < 0) printf(">Client: Chyba pri vytvárani socketu");
    bzero((char*)&client_addr, sizeof(client_addr));

    client_addr.sin_family = AF_INET;
    client_addr.sin_addr.s_addr = inet_addr("127.0.0.1");// default
    client_addr.sin_port = htons(sock_num); 

    if(connect(listener, (struct sockaddr*)&client_addr, sizeof(client_addr))<0 ) 
        printf(">Client: Chyba pri vytvárani connect");
    
    sk.socket1 = listener;
    return sk;

}

Sockk set_server_side(int sock_num)
{
    printf("from server: %d \n", sock_num);

    int sockwt = 0, connwt = 0, blen = 1025, n;
    char buff[1025];
    struct sockaddr_in serv_addr, cli_addr;
    socklen_t clilen; 
    Sockk sk;// create structure for returning more than 1 socket

    sockwt = socket(AF_INET, SOCK_STREAM, 0);
    if(sockwt < 0) printf(">Client: Chyba pri vytvárani socketu");
    bzero((char*)&serv_addr, sizeof(serv_addr));
    bzero((char*)&cli_addr, sizeof(cli_addr));
    
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    serv_addr.sin_port = htons(sock_num);
    
    if(bind(sockwt, (struct sockaddr*)&serv_addr, sizeof(serv_addr))< 0 ); 
    listen(sockwt, 1);

    clilen = sizeof(cli_addr);
    connwt = accept(sockwt, (struct sockaddr*)&cli_addr, &clilen);

    if( connwt < 0 ) printf(">Server: Chyba pri accept()\n"); 
    

    sk.socket1 = connwt;
    sk.socket2 = sockwt;

    return sk;
}


void get_promt() // get time  username and host 
{
    char hostname[HOST_NAME_MAX];
    char *format = getenv("PRFMT");
    printf("format: %s\n", format);

    for(int i=0; i< strlen(format); i++)// based on format it will print time user and machine
    {
        if(format[i] == 't')//time
        {
            time_t T = time(NULL);
            struct tm t = *localtime(&T);
            printf("%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
        }
        else if(format[i] == 'm')//machine
        {
            gethostname(hostname, HOST_NAME_MAX);
            printf("%s", hostname);
        }  

        else if(format[i] == 'u')//user
        {
            uid_t uid = geteuid();
            struct passwd *pw = getpwuid(uid);
            printf("%s", pw->pw_name);
        }
        else if(format[i] == '@') printf("@");

        else if(format[i] == '_') printf(" ");
    } 
    printf("#>");
    //printf("%02d:%02d:%02d %s@%s#>",t.tm_hour, t.tm_min, t.tm_sec, hostname, uname);

}

// function storing internal commands can return 1 which will ignore args or -1 which ends side of server
int main_commands(char** command, char mode, Sockk sk) 
{
    if(strstr(command[0], "help"))// help
    {
        int file_desc = -1;
        if(command[1] != NULL && strstr(command[1], ">"))// will send flag for redirection
        {
            mode = 2;//flag
            file_desc = open(command[2], O_CREAT | O_WRONLY, 0666);
        } 
        cmd_help(mode, sk, file_desc);
        return 1;
    } 
    else if(strstr(command[0], "quit"))// will return -1 that ends client and breaks loop for server side for managing client
    {
        if(mode == 1)
        {   
            int n = write(sk.socket1, "end", 4);
            close(sk.socket1);
            return -1;
        }
        else
        {
            printf("Iba klient moze ukoncit spojenie\n");
            return 1;
        } 
    }
    else if(strstr(command[0], "halt"))// will exit program immidietly
    {
        if(mode == 1)
        {
            dup2(sk.socket1, STDOUT_FILENO);
            printf("Nemas opravnenie\n");
            return 1;
        } 
        else 
        {
            printf("Server konci\n");
            exit(0);
        }
        
    }

    else if(strstr(command[0], "prompt")) // will change format based on arguments
    {
        if(mode == 1)// if client issued the command program will return format to client and change it locally
        {
            if(command[1] == NULL)  write(sk.socket1, "Chyba argument\n", 15);
            else write(sk.socket1, command[1], strlen(command[1]) );
        } 
        else
        {
            if(command[1] == NULL)  printf("Chyba argument\n");
            else setenv("PRFMT", command[1], 1);
            
        } 
        return 1;
    }
    return 0; 

}

// function for executing more than one commands or commands containg special chars
// doesnt work for Client server
int exec_special(char mode, char ***args, int count, Sockk sk, int log_fd)
{
    int status, fd[2], fd_in = 0, flag1 = 0, flag2 = 0; 
    char **command, file_name[Command_Size];
    pid_t pid;
    
    // loop for executing pipes in row
    // output of process is always stored and used for later until end
    for(int i = 0; i< count; i++) 
    {
        int j = 0, index, file_desc, state = 0;
        command = args[i];

        state = main_commands(command, mode, sk);
        if(state == 1 ) continue;
        else if(state == -1) return -1;
    
        while(command[j] != NULL) // if contains <> create file descriptors
        {
            if(strchr(command[j], '>'))
            {
                index = j;
                flag1 = 1;
                if(command[j+1] == NULL)
                {
                    return -1;
                }
                strcpy(file_name, command[j+1]);
                
                command[j] = NULL;
                file_desc = open(file_name, O_CREAT | O_WRONLY, 0666);
                break;
            }

            else if(strchr(command[j], '<'))
            {
                index = j;
                flag2 = 1;

                if(command[j + 1]  == NULL)
                {
                    return -1;
                }

                strcpy(file_name, command[j+1]);
                command[j] = NULL;
                file_desc = open(file_name, O_CREAT | O_RDONLY, 0666);
                break;
            }
            j++;
        }
        
        pipe(fd);
        pid = fork();

        if(pid == -1)
        {
            if(log_fd > 0) write(log_fd, "Nastala chyba- ", 15);
            perror("lsh");
        }  
        
        else if (pid == 0)// child
        {
            close(fd[0]); //close reading end of pipe
            
            dup2(fd_in, 0);// redirect in to fd storing output of previous process
            if(flag2 == 1)
            { 
                dup2(file_desc, 0);
                close(file_desc);
            }
            if(flag1 != 1 && i != count -1)  dup2(fd[1], 1);

            if(flag1 == 1)
            {
                dup2(file_desc, 1);
                close(file_desc);
            }
            if(mode == 1 && i == count -1 && flag1 == 0)
            {
                dup2(sk.socket1, STDOUT_FILENO);
                dup2(sk.socket1, STDERR_FILENO);
            } 
           
            if (execvp(command[0], command) == -1)
            {
                if(log_fd > 0) write(log_fd, "Nastala chyba- ", 15);
                perror("lsh");
            } 
            exit(EXIT_FAILURE);
        }
        else// parent
        {
            waitpid(pid, &status, WUNTRACED);
            close(fd[1]); //close writing end of pipe
            fd_in = fd[0];// store output
    
        }
        if(flag1 == 1 || flag2 == 1)
        {
            close(file_desc);
            flag1 = flag2 = 0;
        } 
        dup2(STDIN_FILENO, 0);
        dup2(STDOUT_FILENO, 1);
    }
    return status;
}

int exec_command(char **args, char mode, Sockk sk) // simple function for executing simple commands
{
    pid_t pid, wpid;
    int status;

    pid = fork();

    if (pid == 0) 
    {
        if(mode = 1)
        {
            dup2(sk.socket1, STDOUT_FILENO);// redirection to client
            dup2(sk.socket1, STDERR_FILENO);
        }
        
        if (execvp(args[0], args) == -1)
        {
            //status2 = -1;
            perror("lsh1");
            
        } 
        exit(EXIT_FAILURE);
    }

    else if (pid < 0)
    {
        
        perror("lsh2");
    } 
    
    else waitpid(pid, &status, WUNTRACED);

    return status;
    
}

// splits command to name(index = 0) and arguments
char** parse_command(char *buffer, int bufflen, int *args_count)
{
    int i = 0, j = 0, k = 0;
    char **command, mode = 0;
   
    char is_end = 1; // sleduje či je koniec, ak hej končí hlavný cyklus v podmienke
    command = (char**)malloc(1*sizeof(char*));

    while(is_end) // main loop for creating 2d array
    {
        command[i] = (char*)malloc(Command_Size);
        while(1) // raead character to one array until white space or special character
        {
            if(buffer[j] == '\\')
            {
                j++;
                continue;
            } 

            if(j != 0 && buffer[j] == '\"' && buffer[j-1] != '\\') // parse double quetes as 1 argument
            {
                if(mode == 0) 
                {
                    mode = 1;

                    if (j == 0 || buffer[j-1] != ' ')
                    {
                        command[i][k] = '\0';
                        j++;
                        break;
                    }
                
                    j++;
                    continue;
                }

                else  
                {
                    command[i][k] = '\0';
                    mode = 0;
                    j++;
                    break;
                }
            }

            else if(mode == 0 && buffer[j] == ' ')// determines the end of 1 argument
            {
                if(j == 0 || buffer[j-1] == ' ' || buffer[j-1] == '\"')
                {
                    j++;
                    continue;
                }

                command[i][k] = '\0';
                j++;
                break;
            }

            else if(buffer[j] == '\0' || buffer[j] == '\n') // determines if its end of command
            {
                if(mode == 1) return NULL;

                if(buffer[j - 1]) command[i][k] = '\0';
                is_end = 0;
                   
                break;
            }
            command[i][k]=buffer[j];
            j++;
            k++;
        }

        if(i >0 && is_end == 0 && strlen(command[i])==0)// end is reached but ends with numerous whitespaces
        {
            *args_count = i;
            command[i] = NULL;
            return command;
        }
        i++;
        k = 0;
        command = (char**)realloc(command, (i + 1)*sizeof(char*));

    }
    *args_count = i;
    command[i] = NULL;// add null to command to be used for exec
    return command;
}

// Function for splitting command based on delimeter: ; or |
char** split_command(char *buffer, int *cmd_count, char delimeter)
{
    char **command = (char**)malloc(sizeof(char*));
    int i = 0, j = 0, k = 0, l = 0;

    command[0] = (char*)malloc(Command_Size);

    while(1)
    {
        if(buffer[j] == delimeter )// end saving characters and continue for next reading
        {
            (*cmd_count)++;
            command[i][k] = '\0';

            k = 0;
            i++;
            command = (char**)realloc(command, (i + 1)*sizeof(char*));
            command[i] = (char*)malloc(Command_Size);
        }

        else if(buffer[j] == '\n' || buffer[j] == '\0' || buffer[j] == '#')// end of all command
        {
            if(j != 0 && buffer[j] == '#' && buffer[j-1] == '\\')
            {
                l = j - 1;
                while(1)
                {
                    buffer[l] = buffer[l + 1];

                    if( buffer[l] == '\0') break;
                    l++;
                }
                command[i][k] = buffer[j-1];
                k++;
                continue;
            }

            command[i][k] = '\0';
            break;
        }

        else // read characters
        {
            command[i][k] = buffer[j];
            k++;
        }
        
        j++;
    }
    return command; 
}

// function for memory freeing
void free_commands_mem(char** commands, int count)
{
    for(int i = 0 ; i< count ; i++)
        free(commands[i]); 

    return;
}

// parser for special characters
// commands will be split by | but can be used for commmands that contain only <>
// it will create 3d arrays of parsed commands to arguments and send them to exe_special
int parse_pipe(char *commands, char mode, int log_fd, Sockk sk)
{
    char **split_special, ***all_commands;
    int cmd_count = 1, *p_cmd, status;
    p_cmd = &cmd_count;

    split_special = split_command(commands, p_cmd, '|');
    all_commands = (char***)malloc(cmd_count*sizeof(char**));
    //printf("Count: %d\n",cmd_count);
    
    for(int i = 0; i < cmd_count; i++)
    {
        int args_count = 0, *p_args;
        p_args = &args_count;
        
        all_commands[i] =  parse_command(split_special[i], Line_Size, p_args);
        //printf(">%s<\n",all_commands[i][0]);
    }

    status =  exec_special( mode, all_commands, cmd_count, sk, log_fd);
    free_commands_mem(split_special, cmd_count);
    return status;

}

// Function responsible for handling parsing of and executing commands
int command_loop_parser(char buff[Line_Size], char mode, Sockk sk, int log_fd, char file_mode)
{
    int n, cmd_count = 1 ,*p_count, args_count, *p_args, state = 0;
    p_count = &cmd_count;

    char **split_cmds, **commands, file_name[10] = "inputs.txt";
   
    while(1) // loop will end when halt command is issued
    {
        state = 0; // helps loop end if Client server is Ending
        if(mode != 1)  get_promt();

        if(mode == 0 && file_mode == -1)// condition for normal input mode(No client server or script)
        {
            bzero(buff, Line_Size);
            fgets(buff, Line_Size, stdin);
        }

        if(file_mode > -1) // function for script reading
        {
            buff = read_script(buff, file_mode);
        }

        // loop will ignore command if it is empty
        if(buff[0] == '\n' || buff[0] == '\0' || buff[1] == '\n' || buff[1] == '\0')
        {
            printf("Prilis maly vstup\n");
            if(mode == 2 ||mode == 1) break;
            else  continue;
        }

        else if(buff[0] == '#') continue; // or if its commented from beginning
        // split commands containg;
        split_cmds = split_command(buff, p_count, ';');// works if there is no ;

        for(int i = 0; i < cmd_count; i++)
        {
            state = 0;
            int status;
            // if it contains special characters go for special function

            if(strchr(split_cmds[i], '|') || strchr(buff, '<')|| strchr(buff, '>')) 
            {
                state = parse_pipe(split_cmds[i], mode, log_fd, sk);

                if(state == -1) break; // executed it and skip to next cycle in loop or end

                if(log_fd > -1)
                {
                    printf("Status: %d\n", status);
                    write(log_fd, split_cmds[i], strlen(split_cmds[i]) );
                    write(log_fd, "\n", 1);
                } 
            }    

            else// else use function where there is simple function for fork() and exec()
            {   
                args_count = 0;// create variable for cointing arguments after spliting args
                p_args = &args_count;// with the help of pointer that is passed to function
                commands = parse_command(split_cmds[i], Line_Size, p_args);
            
                state = main_commands(commands, mode, sk);// if first arg contains internal command
                
                if(state == -1) break; // executed it and skip to next cycle in loop or end

                else if(state == 0) status = exec_command(commands, mode, sk);

                if(log_fd > -1)
                {
                    printf("Status: %d\n", status);
                    if(status != 0) write(log_fd, "Nastala chyba: ", 15);
                    write(log_fd, split_cmds[i], strlen(split_cmds[i]) );
                    
                    write(log_fd, "\n", 1);
                } 
                
                //printf("args: %d\n", args_count);
                free_commands_mem(commands, args_count + 1);// free memory
            } 
        }
        
        free_commands_mem(split_cmds, cmd_count); // free memory

        // if quit, script, or command from client were used end loop
        if(mode == 1 || mode == 2 || state == -1 || file_mode > -1){
            printf("koniec\n");
            break;
        } 
    }

    return state;
}

void server_loop(char appmode, int sock, int file_mode, int log_fd)
{   
    int n, status = 0; // Main variables used for program
    char buff[Line_Size];
    Sockk sk;

    printf("appmode: %d\n", appmode);
    if(appmode != 0){ //Based on -c -s flag set socket for application
        status = 1; // if offline then next loop will be skipped
        if(appmode == 1) sk = set_server_side(sock); // set server
        else sk = set_client_side(sock); // set client for listening
    }

    while(status) // loop that handles communication between client and server
    {
         bzero(buff, Line_Size);

        if(appmode == 1)
        {
            char input[20];
            int end = 0;
            n = read(sk.socket1, buff, Line_Size);// read input from client

            // function for handling parsing commands and executing them
            if(buff[0] != '\0') end = command_loop_parser(buff, 1, sk, log_fd, file_mode);

            if(end == -1) 
            {
                close(sk.socket2);
                write(sk.socket1, "end", 3);
                break;
            }
            //if(!strcmp(buff,"halt")) break;
            //if(n < 0) printf("Server: Chyba pri zapise\n");
        }
        
        else if(appmode == 2)
        {
            int prompt_flag = 0;// flag for prompt command
            get_promt();
            fgets(buff, Line_Size, stdin); // gets input from terminal
            if(strstr(buff, "prompt")) prompt_flag = 1;
            //else continue;
            n = write(sk.socket1, buff, Line_Size);// waits for output
            if(n < 0) printf(">Client: Chyba pri zapise\n");
            
            bzero(buff, Line_Size);

            n = read(sk.socket1, buff, Line_Size);// číta výstup
            if(n < 0) printf(">Client: Chyba pri citani\n");
            
            if(strstr(buff,"end"))
            {
                close(sk.socket1);
                exit(1);
            }
            else if(prompt_flag == 1) setenv("PRFMT",buff, 1);
            else printf("> %s", buff);    
           
        }
    }
    if(appmode == 1) // close all server sockets when finished
    {
        close(sk.socket1);
        close(sk.socket2);
    }

    else if(appmode == 2) // close client sockets when finished
    {
        close(sk.socket1);
    }
    
    bzero(buff, Line_Size);
    command_loop_parser(buff, 0, sk, log_fd, file_mode); // go to offline mode

}


int main(int argc, char **argv)
{
    char appmode = 0, file_mode = -1; // variables representing flags for args
    int socket_num = -1, log_fd = -1;
    Sockk sk;

    putenv("PRFMT=t_m@u");// set default prompt

    for(int i= 0; i< argc; i++) // parse all args and set flags
    {
        if( argv[i][0] == '-' && argv[i][1] == 'p') socket_num = atoi(argv[i + 1]);

        else if ( argv[i][0] == '-' && argv[i][1] == 's') appmode = 1;

        else if ( argv[i][0] == '-' && argv[i][1] == 'c') appmode = 2;

        else if ( argv[i][0] == '-' && argv[i][1] == 'h') cmd_help(0, sk, -1);

        else if ( argv[i][0] == '-' && argv[i][1] == 'f')
        {
            int j = 0, size_arg = strlen(argv[i + 1]);
            char*file_name = (char*)malloc(size_arg);

            while(argv[i + 1][j] != '\0')
            {
                file_name[j] = argv[i + 1][j];
                j++;
            }
            file_mode = open(file_name, O_RDONLY, 0666);
            free(file_name);
        } 

        else if ( argv[i][0] == '-' && argv[i][1] == 'l')
        {
            int j = 0, size_arg = strlen(argv[i + 1]);
            char*file_name = (char*)malloc(size_arg);

            while(argv[i + 1][j] != '\0')
            {
                file_name[j] = argv[i + 1][j];
                j++;
            }
            log_fd = open(file_name, O_WRONLY | O_APPEND | O_CREAT, 0666);
            free(file_name);
        } 
    }
    
    server_loop(appmode, socket_num, file_mode, log_fd);// start loop where Client-server is establised

    return 0;
}