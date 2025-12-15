// socket/06_chat_server_select.c
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

#define PORT 6666
#define QLEN 10
#define BUF  1024

int main() {
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) { perror("socket"); return 1; }

    int opt=1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr;
    memset(&server_addr,0,sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind"); return 1;
    }
    if (listen(sockfd, QLEN) < 0) { perror("listen"); return 1; }

    fd_set activefds, readfds;
    FD_ZERO(&activefds);
    FD_SET(sockfd, &activefds);
    int maxfd = sockfd;

    printf("Chat server(select) on %d...\n", PORT);

    while (1) {
        readfds = activefds;
        if (select(maxfd + 1, &readfds, NULL, NULL, NULL) < 0) {
            perror("select"); exit(1);
        }

        for (int i = 0; i <= maxfd; i++) {
            if (!FD_ISSET(i, &readfds)) continue;

            if (i == sockfd) {
                int c = accept(sockfd, NULL, NULL);
                if (c < 0) { perror("accept"); continue; }
                FD_SET(c, &activefds);
                if (c > maxfd) maxfd = c;

                const char* hi = "[server] welcome!\n";
                write(c, hi, strlen(hi));
                printf("client connected fd=%d\n", c);
            } else {
                char buf[BUF];
                ssize_t n = read(i, buf, sizeof(buf));
                if (n <= 0) {
                    printf("client left fd=%d\n", i);
                    close(i);
                    FD_CLR(i, &activefds);
                } else {
                    // 받은 메시지를 모든 클라이언트에게 뿌리기(브로드캐스트)
                    for (int j = 0; j <= maxfd; j++) {
                        if (j != sockfd && FD_ISSET(j, &activefds)) {
                            write(j, buf, (size_t)n);
                        }
                    }
                }
            }
        }
    }
}

