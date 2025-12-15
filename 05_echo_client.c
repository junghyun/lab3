// socket/05_echo_client.c
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

#define PORT 5555
#define BUF 1024

int main(int argc, char* argv[]) {
    const char* ip = "127.0.0.1";
    if (argc >= 2) ip = argv[1];

    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s<0){ perror("socket"); return 1; }

    struct sockaddr_in addr;
    memset(&addr,0,sizeof(addr));
    addr.sin_family=AF_INET;
    addr.sin_port=htons(PORT);
    inet_pton(AF_INET, ip, &addr.sin_addr);

    if (connect(s,(struct sockaddr*)&addr,sizeof(addr))<0){ perror("connect"); return 1; }

    char buf[BUF];
    while (1) {
        printf("send> ");
        fflush(stdout);
        if (!fgets(buf, sizeof(buf), stdin)) break;
        write(s, buf, strlen(buf));
        ssize_t n = read(s, buf, sizeof(buf)-1);
        if (n<=0) break;
        buf[n]=0;
        printf("recv> %s", buf);
    }
    close(s);
    return 0;
}

