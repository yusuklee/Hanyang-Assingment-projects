// ============================================================
// chat_client.c - 멀티 채팅 클라이언트 (C-Discord)
//
// 빌드 : gcc -Wall -O2 -pthread -o chat_client chat_client.c
// 실행 : ./chat_client <server_ip> <port>
//
// 스레드 구조
//  - main 스레드      : 키보드 입력 → 서버로 전송
//  - recv 스레드      : 서버 메시지 수신 → 화면 출력, 음성 제어 메시지 처리
//  - voice send 스레드: arecord(마이크 녹음) → UDP 전송
//  - voice recv 스레드: UDP 수신 → aplay(스피커 재생)
//
// 음성 채팅은 ALSA 의 arecord / aplay 명령을 사용한다.
// (마이크가 없어도 수신 전용으로 동작한다)
// ============================================================

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <signal.h>

#include <unistd.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>

#define BUFSIZE     2048
#define VOICE_CHUNK 640     // 한 번에 보낼 음성 데이터 크기 (16kHz 16bit mono 기준 20ms)

static int sock;                          // TCP 소켓
static int udp_sock = -1;                 // 음성용 UDP 소켓
static struct sockaddr_in udp_serv;       // 서버의 UDP 주소
static volatile int voice_active = 0;     // 음성 채팅 동작 여부
static uint32_t v_idx, v_key;             // 서버가 준 슬롯번호/인증키
static char serv_ip[64];

static void error_handling(const char* message){
    fputs(message, stderr);
    fputc('\n', stderr);
    exit(-1);
}

// ---------------- 음성 송신 스레드 ----------------
// 마이크(arecord)에서 읽은 PCM 데이터를 [슬롯번호][인증키][데이터] 형태로 UDP 전송

static void* voice_send_thread(void* arg)
{
    char pkt[8 + VOICE_CHUNK];
    uint32_t n_idx = htonl(v_idx), n_key = htonl(v_key);
    FILE* rec;
    (void)arg;

    memcpy(pkt, &n_idx, 4);
    memcpy(pkt + 4, &n_key, 4);

    // payload 없는 8바이트 패킷 = 등록 패킷 (서버가 내 UDP 주소를 기억하게 함)
    sendto(udp_sock, pkt, 8, 0, (struct sockaddr*)&udp_serv, sizeof(udp_serv));

    rec = popen("arecord -q -f S16_LE -r 16000 -c 1 -t raw 2>/dev/null", "r");
    if(!rec){
        printf("[음성] 마이크(arecord) 실행 실패 → 수신 전용으로 동작합니다.\n");
        // 주소 등록 유지를 위해 주기적으로 keepalive 패킷 전송
        while(voice_active){
            sendto(udp_sock, pkt, 8, 0, (struct sockaddr*)&udp_serv, sizeof(udp_serv));
            sleep(2);
        }
        return NULL;
    }

    while(voice_active){
        size_t n = fread(pkt + 8, 1, VOICE_CHUNK, rec);
        if(n == 0) break;
        if(sendto(udp_sock, pkt, 8 + n, 0,
                  (struct sockaddr*)&udp_serv, sizeof(udp_serv)) < 0) break;
    }
    pclose(rec);
    return NULL;
}

// ---------------- 음성 수신 스레드 ----------------
// 서버가 중계해 준 다른 사람의 음성 데이터를 받아 스피커(aplay)로 재생

static void* voice_recv_thread(void* arg)
{
    FILE* play;
    char buf[BUFSIZE];
    (void)arg;

    play = popen("aplay -q -f S16_LE -r 16000 -c 1 -t raw 2>/dev/null", "w");
    if(!play){
        printf("[음성] 스피커(aplay) 실행 실패 → 송신 전용으로 동작합니다.\n");
    }

    while(voice_active){
        int n = (int)recvfrom(udp_sock, buf, sizeof(buf), 0, NULL, NULL);
        if(n <= 0) break;   // /voice off 로 소켓이 닫히면 여기서 빠져나온다
        if(play){
            fwrite(buf, 1, n, play);
            fflush(play);
        }
    }
    if(play) pclose(play);
    return NULL;
}

// ---------------- 음성 시작/종료 ----------------

static void start_voice(uint32_t idx, uint32_t key, int port)
{
    pthread_t t1, t2;
    if(voice_active) return;

    v_idx = idx;
    v_key = key;

    udp_sock = socket(PF_INET, SOCK_DGRAM, 0);
    if(udp_sock < 0){
        printf("[음성] UDP 소켓 생성 실패\n");
        return;
    }
    memset(&udp_serv, 0, sizeof(udp_serv));
    udp_serv.sin_family = AF_INET;
    udp_serv.sin_addr.s_addr = inet_addr(serv_ip);
    udp_serv.sin_port = htons(port);

    voice_active = 1;
    pthread_create(&t1, NULL, voice_send_thread, NULL);
    pthread_detach(t1);
    pthread_create(&t2, NULL, voice_recv_thread, NULL);
    pthread_detach(t2);
}

static void stop_voice(void)
{
    if(!voice_active) return;
    voice_active = 0;
    if(udp_sock >= 0){
        close(udp_sock);    // recvfrom 블록 해제 → 수신 스레드 종료
        udp_sock = -1;
    }
}

// ---------------- 서버 메시지 수신 스레드 ----------------

static void* recv_thread(void* arg)
{
    char buf[BUFSIZE * 2];
    int rlen = 0;
    (void)arg;

    while(1){
        int n = (int)read(sock, buf + rlen, sizeof(buf) - rlen - 1);
        if(n <= 0){
            printf("\n[안내] 서버와의 연결이 종료되었습니다.\n");
            stop_voice();
            exit(0);
        }
        rlen += n;
        buf[rlen] = 0;

        // 개행 단위로 한 줄씩 처리
        char* nl;
        while((nl = strchr(buf, '\n')) != NULL){
            int restlen;
            *nl = 0;

            if(strncmp(buf, "#VOICE_START ", 13) == 0){
                // 서버의 음성 시작 지시: 슬롯번호, 인증키, UDP 포트
                unsigned idx, key;
                int port;
                if(sscanf(buf + 13, "%u %u %d", &idx, &key, &port) == 3)
                    start_voice(idx, key, port);
            }
            else if(strcmp(buf, "#VOICE_STOP") == 0){
                stop_voice();
            }
            else{
                printf("%s\n", buf);
                fflush(stdout);
            }

            restlen = rlen - (int)(nl - buf + 1);
            memmove(buf, nl + 1, restlen + 1);
            rlen = restlen;
        }
        if(rlen >= BUFSIZE) rlen = 0;   // 비정상적으로 긴 줄은 버린다
    }
    return NULL;
}

// ---------------- main ----------------

int main(int argc, char* argv[])
{
    struct sockaddr_in serv_addr;
    pthread_t rt;
    char line[BUFSIZE];

    if(3 != argc){
        printf("Usage : %s <server_ip> <port>\n", argv[0]);
        exit(1);
    }

    signal(SIGPIPE, SIG_IGN);
    strncpy(serv_ip, argv[1], sizeof(serv_ip) - 1);

    sock = socket(PF_INET, SOCK_STREAM, 0);
    if(-1 == sock){
        error_handling("socket() error");
    }

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = inet_addr(argv[1]);
    serv_addr.sin_port = htons(atoi(argv[2]));

    if(-1 == connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr))){
        error_handling("connect() error");
    }

    pthread_create(&rt, NULL, recv_thread, NULL);
    pthread_detach(rt);

    // 키보드 입력을 그대로 서버에 전송 (명령어 해석은 서버가 담당)
    while(fgets(line, sizeof(line), stdin) != NULL){
        if(write(sock, line, strlen(line)) < 0) break;
        if(strncmp(line, "/quit", 5) == 0) break;
    }

    stop_voice();
    close(sock);
    return 0;
}
