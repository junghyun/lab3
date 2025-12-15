// socket/cgi-bin/hello.cgi
#include <stdio.h>
#include <stdlib.h>

int main() {
    // 웹서버가 환경변수로 넘겨준 QUERY_STRING을 그대로 보여주는 간단 CGI
    const char* qs = getenv("QUERY_STRING");
    if (!qs) qs = "";
    printf("Hello from CGI!\nQUERY_STRING=%s\n", qs);
    return 0;
}

