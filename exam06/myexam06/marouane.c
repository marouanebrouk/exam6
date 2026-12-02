
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <string.h>

int clients[65536];
char *msgs[65536];

char buf_read[1001];
char buf_write[1001];

int id = 0;
int maxfd = 0;

fd_set activeset;
fd_set readset;
fd_set writeset;

void fatal_error()
{
    write(2,"Fatal Error\n",12);
    exit(1);
}

int extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int	i;

	*msg = 0;
	if (*buf == 0)
		return (0);
	i = 0;
	while ((*buf)[i])
	{
		if ((*buf)[i] == '\n')
		{
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (newbuf == 0)
				return (-1);
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf;
			(*msg)[i + 1] = 0;
			*buf = newbuf;
			return (1);
		}
		i++;
	}
	return (0);
}

char *str_join(char *buf, char *add)
{
	char	*newbuf;
	int		len;

	if (buf == 0)
		len = 0;
	else
		len = strlen(buf);
	newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
	if (newbuf == 0)
		return (0);
	newbuf[0] = 0;
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}


void broadcast(int author, char *str)
{
    for (int fd = 0; fd <= maxfd; fd++)
    {
        if(FD_ISSET(fd, &writeset) && fd != author)
            send(fd,str,strlen(str),0);
    }
}


void add_client(int client_fd)
{
     if (client_fd > maxfd)
        maxfd = client_fd;
    clients[client_fd] = id++;
    msgs[client_fd] = NULL;
    FD_SET(client_fd, &activeset);
    sprintf(buf_write,"server: client %d just arrived\n",clients[client_fd]);
    printf("server: client %d just arrived\n",clients[client_fd]);
    broadcast(client_fd,buf_write);
}


void remove_client(int fd)
{
    sprintf(buf_write, "server: %d client just left\n",clients[fd]);
    broadcast(fd,buf_write);
    free(msgs[fd]);
    FD_CLR(fd, &activeset);
    close(fd);
}
int main(int ac,char *av[])
{
    if (ac != 2)
    {
        write(2,"Wrong number of arguments\n",26);
        exit(1);
    }
    int sockfd;
	struct sockaddr_in servaddr , cli; 

	// socket create and verification
    FD_ZERO(&activeset);
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd == -1) { 
		fatal_error(); 
	} 
	else
    {
        FD_SET(sockfd, &activeset);
		write(1,"Socket successfully created..\n",31); 
    }
    maxfd = sockfd;
	bzero(&servaddr, sizeof(servaddr)); 

	// assign IP, PORT 
	servaddr.sin_family = AF_INET; 
	servaddr.sin_addr.s_addr = htonl(2130706433); //127.0.0.1
	servaddr.sin_port = htons(atoi(av[1])); 

	// Binding newly created socket to given IP and verification 
	if ((bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0) { 
		fatal_error();
	} 
	else
		write(1,"Socket successfully binded..\n",30);
	if (listen(sockfd, 10) != 0) {
		fatal_error();
	}

    while(1)
    {
        readset = writeset = activeset;
        if (select(maxfd + 1, &readset, &writeset, NULL, NULL) < 0)
            fatal_error();


        for (int fd = 0; fd <= maxfd; fd++)
        {
            if (!FD_ISSET(fd, &readset)) // this line checks if the file descriptor fd is set in the readset. If it is not set, it means that there is no data available to read from that file descriptor, so the loop continues to the next iteration without processing it.
                continue;

            
            if (fd == sockfd)
            {
                bzero(&cli,sizeof(cli));
                socklen_t len = sizeof(cli);
                int client_fd = accept(sockfd, (struct sockaddr *)&cli, &len);
                if (client_fd < 0)
                    fatal_error();
                if (client_fd >= 0)
                {
                   add_client(client_fd);
                    break ;
                }
            }
            else
            {
                int read_b = recv(fd, buf_read, 1000, 0);
                if (read_b <= 0)
                {
                    remove_client(fd);
                    break ;
                }
                buf_read[read_b] = 0;
                // msgs[fd] = str_join(msgs[fd], buf_read);
                //send message
                // char *msg;
                // while (extract_message(&msgs[fd], &msg))
                // {
                //     sprintf(buf_write, "client %d: ", clients[fd]);
                //     broadcast(fd, buf_write);
                //     broadcast(fd, msg);
                //     free(msg);
                // }
        }
        }
    }
}