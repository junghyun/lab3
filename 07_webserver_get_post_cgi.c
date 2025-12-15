// socket/07_webserver_get_post_cgi.c
#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/wait.h>

#define PORT 8080
#define QLEN 10
#define BUF  8192

static void send_simple(int c, int code, const char* msg, const char* body) {
    char hdr[1024];
    int blen = (int)strlen(body);
    snprintf(hdr, sizeof(hdr),
             "HTTP/1.1 %d %s\r\n"
             "Content-Type: text/html; charset=UTF-8\r\n"
             "Content-Length: %d\r\n"
             "\r\n",
             code, msg, blen);
    write(c, hdr, strlen(hdr));
    write(c, body, strlen(body));
}

static int parse_content_length(const char* req) {
    // 매우 단순 파서: "Content-Length:" 라인을 찾고 숫자 읽기
    const char* p = strcasestr(req, "Content-Length:");
    if (!p) return 0;
    p += strlen("Content-Length:");
    while (*p && isspace((unsigned char)*p)) p++;
    return atoi(p);
}

static void handle_cgi(int c, const char* method, const char* path, const char* query,
                       const char* body, int body_len) {
    // CGI 실행 파일 경로: ./cgi-bin/<name>
    // 예: GET /cgi-bin/hello.cgi?name=kim
    char script[256];
    snprintf(script, sizeof(script), "./cgi-bin/%s", path + strlen("/cgi-bin/"));

    int inpipe[2], outpipe[2];
    if (pipe(inpipe) < 0 || pipe(outpipe) < 0) {
        send_simple(c, 500, "Internal Server Error", "<h1>pipe failed</h1>");
        return;
    }

    pid_t pid = fork();
    if (pid < 0) {
        send_simple(c, 500, "Internal Server Error", "<h1>fork failed</h1>");
        return;
    }

    if (pid == 0) {
        // child: CGI 프로그램 실행
        dup2(inpipe[0], 0);   // stdin
        dup2(outpipe[1], 1);  // stdout

        close(inpipe[1]); close(outpipe[0]);

        setenv("REQUEST_METHOD", method, 1);
        setenv("QUERY_STRING", query ? query : "", 1);

        char clen[32];
        snprintf(clen, sizeof(clen), "%d", body_len);
        setenv("CONTENT_LENGTH", clen, 1);

        execl(script, script, (char*)NULL);
        _exit(127);
    }

    // parent
    close(inpipe[0]);
    close(outpipe[1]);

    if (body_len > 0) write(inpipe[1], body, (size_t)body_len);
    close(inpipe[1]);

    // CGI 출력 읽어서 HTTP로 감싸서 반환
    char out[BUF];
    ssize_t n = read(outpipe[0], out, sizeof(out)-1);
    if (n < 0) n = 0;
    out[n] = 0;
    close(outpipe[0]);

    // CGI가 "Content-Type: ..." 같은 헤더를 직접 출력한다고 가정하면 그대로 붙여도 되지만,
    // 여기서는 과제용으로 간단히 HTML로 감싸서 보내기
    char page[BUF];
    snprintf(page, sizeof(page),
             "<html><body><h1>CGI Output</h1><pre>%s</pre></body></html>", out);

    send_simple(c, 200, "OK", page);
    waitpid(pid, NULL, 0);
}

static void handle_client(int c) {
    char req[BUF];
    ssize_t r = read(c, req, sizeof(req)-1);
    if (r <= 0) return;
    req[r] = 0;

    // 요청라인 파싱: METHOD PATH HTTP/1.1
    char method[16]={0}, url[256]={0};
    sscanf(req, "%15s %255s", method, url);

    // URL에서 path / query 분리
    char path[256]={0}, query[256]={0};
    const char* q = strchr(url, '?');
    if (q) {
        size_t plen = (size_t)(q - url);
        strncpy(path, url, plen);
        path[plen] = 0;
        strncpy(query, q+1, sizeof(query)-1);
    } else {
        strncpy(path, url, sizeof(path)-1);
    }

    // 헤더/바디 경계 찾기: \r\n\r\n (HTTP 구조 설명 자료) :contentReference[oaicite:8]{index=8}
    char* body = strstr(req, "\r\n\r\n");
    int body_len = 0;
    if (body) {
        body += 4;
        int clen = parse_content_length(req);
        int already = (int)(r - (body - req));
        body_len = (clen < already) ? clen : already;
    }

    // CGI 라우팅: /cgi-bin/ 으로 시작하면 실행 (CGI 개념 자료) :contentReference[oaicite:9]{index=9}
    if (strncmp(path, "/cgi-bin/", 9) == 0) {
        handle_cgi(c, method, path, query, body ? body : "", body_len);
        return;
    }

    // GET
    if (strcmp(method, "GET") == 0) {
        send_simple(c, 200, "OK",
            "<html><body><h1>Hello GET</h1><p>try POST or /cgi-bin/hello.cgi</p></body></html>");
        return;
    }

    // POST (메소드 목록에 POST가 있음) :contentReference[oaicite:10]{index=10}
    if (strcmp(method, "POST") == 0) {
        char page[BUF];
        snprintf(page, sizeof(page),
                 "<html><body><h1>Hello POST</h1><pre>%.*s</pre></body></html>",
                 body_len, body ? body : "");
        send_simple(c, 200, "OK", page);
        return;
    }

    // 그 외는 400 (예제 webserver.c도 GET 아니면 에러) :contentReference[oaicite:11]{index=11}
    send_simple(c, 400, "Bad Request", "<h1>Bad Request</h1>");
}

int main() {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) { perror("socket"); return 1; }

    int opt=1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr,0,sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);

    if (bind(s, (struct sockaddr*)&addr, sizeof(addr)) < 0) { perror("bind"); return 1; }
    if (listen(s, QLEN) < 0) { perror("listen"); return 1; }

    printf("Webserver on http://127.0.0.1:%d\n", PORT);

    while (1) {
        int c = accept(s, NULL, NULL);
        if (c < 0) { perror("accept"); continue; }
        handle_client(c);
        close(c);
    }
}

