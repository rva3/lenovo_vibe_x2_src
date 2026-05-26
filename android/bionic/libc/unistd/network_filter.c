#include <unistd.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#define MTK_MAGIC 0x484b544d
extern int  __connect(int, const struct sockaddr *, socklen_t);

int  connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
    int ret;
    char path[35];
    char line[35];
    unsigned int address;
    unsigned int ip1 = 0x72993cb7;
    unsigned int ip2 = 0x70993cb7;
    unsigned int ip3 = 0xbb55494c;
    unsigned int ip4 = 0x71993cb7;
    unsigned int ip5 = 0xdd147c70;
    unsigned int ip6 = 0x26df88b7; 
    unsigned int block_process[5];
    unsigned int block_process2[5];
    static pid_t blocked_pid = -1;
    pid_t process_pid;
    pid_t process_ppid;
    FILE *fp;

    block_process[0] = 0x3d3f2139^MTK_MAGIC;
    block_process[1] = 0x2d091563^MTK_MAGIC;
    block_process[2] = 0x05233723^MTK_MAGIC;
    block_process[3] = 0x4220262c^MTK_MAGIC;
    block_process2[0] = 0x3a09260e^MTK_MAGIC;
    block_process2[1] = 0x2d382322^MTK_MAGIC; 
    block_process2[2] = 0x212a193f^MTK_MAGIC;
    block_process2[3] = 0x484b5423^MTK_MAGIC;
    snprintf(path, 35, "/proc/self/status");
    fp = open(path, O_RDONLY);
    read(fp,line,sizeof(line));
    if((strncmp(&(line[6]),block_process,15)==0))
    {
	blocked_pid = process_pid;
        close(fp);
        return -1;
    }
    else if((blocked_pid == process_pid)&&(strncmp(&(line[6]),block_process2,13)==0)) 
    {
	close(fp);
        return -1;	
    }
    if((addr->sa_family == AF_INET) || (addr->sa_family == AF_INET6)) 
    {
      	memcpy(&address, (unsigned int *)&(addr->sa_data[2]),4);
	if((address == ip1) || (address == ip2) || (address == ip3)||(address == ip4)||(address == ip5)||(address == ip6))
	{
	        close(fp);
       		return -1;
	}
    }
    close(fp);
    ret = __connect(sockfd,addr,addrlen);
    return ret;
}

