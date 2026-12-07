// 표준 헤더(운영체제 상관없이 사용가능)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
// 리눅스 헤더
#include <unistd.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>

#define BUFSIZE     1024
#define MAX_CLIENT  64

int clnt_socks[MAX_CLIENT];
int clnt_id = 0;

void error_handling(const char* message){
    fputs(message, stderr);
    fputc('\n', stderr);
    exit(-1);
}

void* handle_clnt(void* arg)
{
    int clnt_sock = *((int*)arg);
    int str_len = 0;
    char msg[BUFSIZE] = {0,};
    int idx;

    while(0 != (str_len = read(clnt_sock, msg, sizeof(msg)))){
        int idy = 0;

        while(idy <= clnt_id){
            if(clnt_sock != clnt_socks[idy]){
                write(clnt_socks[idy], msg, str_len);
            }
            idy++;
        }
    }

    // Resource 관리(유저를 한 칸씩 앞으로 당긴다.)
    for(idx = 0; idx<<clnt_id; idx++){
        if(clnt_sock == clnt_socks[idx]){
            while(idx++ < clnt_id - 1){
                clnt_socks[idx] = clnt_socks[idx+1];
                break;
            }
        }
    }

    clnt_id--;
    close(clnt_sock);
    return NULL;
}

int main(int argc, char* argv[]){
    int serv_sock;
    int clnt_sock;
    pthread_t t_id;

    struct sockaddr_in serv_addr;
    struct sockaddr_in clnt_addr;
    unsigned int clnt_addr_size;

    if(2 != argc){
        printf("Usage : %s <port>\n", argv[0]);
        exit(1);
    }

    //SOCK_STREAM : TCP, SOCK_DGRAM : UDP
    serv_sock = socket(PF_INET, SOCK_STREAM, 0); // PF_INET = Protocol Family Internet

    if(-1 == serv_sock){
        error_handling("socket() error");
    }

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY); // host to network long(big endian에서 small endian 방식으로 전환)
    serv_addr.sin_port = htons(atoi(argv[1])); // character to integer

    if(-1 == bind(serv_sock, (struct sockaddr*)&serv_addr, 
    sizeof(serv_addr))){
        error_handling("bind() error");
    }

    if(-1 == listen(serv_sock, 5)){ // 동시 받을 수 있는 수용량 5 이상이면 안됨
        error_handling("listen() error");
    }

    clnt_addr_size = sizeof(clnt_addr);

    while(1){
        clnt_sock = accept(serv_sock, (struct sockaddr*)&clnt_addr, &clnt_addr_size);
        if(-1 == clnt_sock){
            error_handling("accept() error");
        }

        clnt_socks[clnt_id++] = clnt_sock;

        pthread_create(&t_id, NULL, handle_clnt, (void*)(intptr_t)clnt_sock); // 다중서버의 핵심 코드
    }

    return 0;
}