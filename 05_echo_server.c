// socket/05_echo_server.c
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

#define PORT 5555
#define BUF 1024

int main() {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) { perror("socket"); return 1; }

    int opt=1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr,0,sizeof(addr));
    addr.sin_family=AF_INET;
    addr.sin_addr.s_addr=htonl(INADDR_ANY);
    addr.sin_port=htons(PORT);

    if (bind(s,(struct sockaddr*)&addr,sizeof(addr))<0){ perror("bind"); return 1; }
    if (listen(s,10)<0){ perror("listen"); return 1; }

    printf("Echo server on %d...\n", PORT);

    while (1) {
        int c = accept(s,NULL,NULL);
        if (c<0){ perror("accept"); continue; }

        char buf[BUF];
        while (1) {
            ssize_t n = read(c, buf, sizeof(buf));
            if (n <= 0) break;          // 종료
            write(c, buf, (size_t)n);   // 그대로 돌려줌
        }
        close(c);
    }
}

