// ============================================================
// chat_server.c - 멀티 채팅 서버 (C-Discord)
// multi_server.c 를 기반으로 확장한 디스코드 스타일 채팅 서버
//
// 빌드 : gcc -Wall -O2 -pthread -o chat_server chat_server.c
// 실행 : ./chat_server <port>
//        (음성 채팅용 UDP 는 <port+1> 을 자동으로 사용)
// ============================================================

// 표준 헤더(운영체제 상관없이 사용가능)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
#include <stdarg.h>
#include <ctype.h>
#include <time.h>
#include <signal.h>
// 리눅스 헤더
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>

#define BUFSIZE     2048
#define MAX_CLIENT  64          // 최대 동시 접속자 수
#define MAX_ROOM    32          // 최대 대화방 수
#define MAX_USER    256         // users.txt 최대 계정 수
#define NAME_LEN    32          // 아이디/닉네임 최대 길이
#define RNAME_LEN   64          // 방 이름 최대 길이
#define USER_FILE   "users.txt" // 회원 정보 저장 파일
#define LOG_DIR     "logs"      // 대화방 로그 저장 디렉터리

// ---------------- 자료구조 ----------------

// 접속 중인 클라이언트 1명의 상태
typedef struct {
    int  in_use;                // 슬롯 사용 여부
    int  sock;                  // TCP 소켓
    int  logged_in;             // 로그인 여부
    char id[NAME_LEN];          // 로그인 아이디
    char nick[NAME_LEN];        // 닉네임
    int  room;                  // 입장 중인 방 인덱스 (-1 = 로비)
    int  is_admin;              // 관리자 여부 (id 가 "admin")
    int  away;                  // 자리비움 여부
    int  voice_on;              // 음성 채팅 참여 여부
    uint32_t voice_key;         // 음성 인증 키 (UDP 패킷 검증용)
    struct sockaddr_in vaddr;   // 클라이언트의 UDP 주소
    int  vaddr_set;             // UDP 주소 등록 여부
    time_t login_time;          // 로그인 시각
} client_t;

// 대화방 1개의 상태
typedef struct {
    int  in_use;                // 방 존재 여부
    char name[RNAME_LEN];       // 방 이름
    char pw[NAME_LEN];          // 방 비밀번호 (빈 문자열 = 공개방)
    char owner_id[NAME_LEN];    // 방장 아이디
    time_t created;             // 생성 시각
} room_t;

static client_t clients[MAX_CLIENT];
static room_t   rooms[MAX_ROOM];
// 공유 자료구조(clients/rooms/파일) 보호용 뮤텍스
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
static int udp_sock = -1;       // 음성 릴레이용 UDP 소켓
static int udp_port = 0;

// 금칙어 목록 (포함되면 * 로 치환)
static const char* badwords[] = { "바보", "멍청이", "fuck", "shit" };
#define N_BADWORDS ((int)(sizeof(badwords)/sizeof(badwords[0])))

// ---------------- 공용 유틸 ----------------

static void error_handling(const char* message){
    fputs(message, stderr);
    fputc('\n', stderr);
    exit(-1);
}

// 비밀번호는 평문이 아닌 djb2 해시값으로 저장한다
static unsigned long hash_pw(const char* s){
    unsigned long h = 5381;
    while(*s) h = ((h << 5) + h) + (unsigned char)*s++;
    return h;
}

// 소켓으로 한 줄(개행 포함) 전송 - printf 처럼 사용
static void sendf(int sock, const char* fmt, ...){
    char buf[BUFSIZE];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf) - 2, fmt, ap);
    va_end(ap);
    strcat(buf, "\n");
    if(write(sock, buf, strlen(buf)) < 0){
        // 이미 끊긴 소켓 - disconnect 처리는 read 쪽에서 하므로 여기선 무시
    }
}

// 현재 시각을 "HH:MM:SS" 로 만든다
static void timestr(char* out, int n){
    time_t t = time(NULL);
    strftime(out, n, "%H:%M:%S", localtime(&t));
}

// 문자열에서 첫 토큰을 잘라 반환 (공백 기준), *pp 는 다음 위치로 이동
static char* tok(char** pp){
    char* s = *pp;
    while(*s == ' ' || *s == '\t') s++;
    if(!*s){ *pp = s; return NULL; }
    char* start = s;
    while(*s && *s != ' ' && *s != '\t') s++;
    if(*s){ *s = 0; s++; }
    *pp = s;
    return start;
}

// 남은 문자열 전체 반환 (앞 공백 제거), 없으면 NULL
static char* rest(char** pp){
    char* s = *pp;
    while(*s == ' ' || *s == '\t') s++;
    return *s ? s : NULL;
}

// 아이디/닉네임/방이름 유효성 검사 (제어문자, 경로문자 금지)
static int valid_name(const char* s, int maxlen){
    int len = (int)strlen(s);
    int i;
    if(len < 1 || len >= maxlen) return 0;
    for(i = 0; i < len; i++){
        unsigned char ch = (unsigned char)s[i];
        if(ch == '/' || ch == '\\' || ch < 0x20) return 0;
    }
    return 1;
}

// 대소문자 무시 부분 문자열 검사 (방 검색용)
static int contains_ci(const char* hay, const char* needle){
    size_t nl = strlen(needle);
    if(nl == 0) return 1;
    for(; *hay; hay++){
        if(strncasecmp(hay, needle, nl) == 0) return 1;
    }
    return 0;
}

// 금칙어를 * 로 치환
static void filter_badwords(char* msg){
    int i;
    for(i = 0; i < N_BADWORDS; i++){
        char* p = msg;
        size_t L = strlen(badwords[i]);
        while((p = strstr(p, badwords[i])) != NULL){
            memset(p, '*', L);
            p += L;
        }
    }
}

// ---------------- 회원 파일(users.txt) 관리 ----------------
// 파일 형식: "아이디 비밀번호해시 닉네임" 한 줄에 한 명

static int user_exists(const char* id){
    FILE* f = fopen(USER_FILE, "r");
    char fid[NAME_LEN], fnick[NAME_LEN];
    unsigned long fh;
    int found = 0;
    if(!f) return 0;
    while(fscanf(f, "%31s %lu %31s", fid, &fh, fnick) == 3){
        if(strcmp(fid, id) == 0){ found = 1; break; }
    }
    fclose(f);
    return found;
}

static int add_user(const char* id, const char* pw){
    FILE* f = fopen(USER_FILE, "a");
    if(!f) return 0;
    // 최초 닉네임은 아이디와 동일
    fprintf(f, "%s %lu %s\n", id, hash_pw(pw), id);
    fclose(f);
    return 1;
}

static int check_login(const char* id, const char* pw, char* out_nick){
    FILE* f = fopen(USER_FILE, "r");
    char fid[NAME_LEN], fnick[NAME_LEN];
    unsigned long fh;
    int ok = 0;
    if(!f) return 0;
    while(fscanf(f, "%31s %lu %31s", fid, &fh, fnick) == 3){
        if(strcmp(fid, id) == 0 && fh == hash_pw(pw)){
            snprintf(out_nick, NAME_LEN, "%s", fnick);
            ok = 1;
            break;
        }
    }
    fclose(f);
    return ok;
}

// 파일에 저장된 닉네임 중복 검사
static int nick_exists_file(const char* nick){
    FILE* f = fopen(USER_FILE, "r");
    char fid[NAME_LEN], fnick[NAME_LEN];
    unsigned long fh;
    int found = 0;
    if(!f) return 0;
    while(fscanf(f, "%31s %lu %31s", fid, &fh, fnick) == 3){
        if(strcmp(fnick, nick) == 0){ found = 1; break; }
    }
    fclose(f);
    return found;
}

// 닉네임 변경을 파일에 영구 저장 (전체 재작성)
static void save_nick(const char* id, const char* newnick){
    static char ids[MAX_USER][NAME_LEN], ns[MAX_USER][NAME_LEN];
    static unsigned long hs[MAX_USER];
    int n = 0, i;
    FILE* f = fopen(USER_FILE, "r");
    if(!f) return;
    while(n < MAX_USER && fscanf(f, "%31s %lu %31s", ids[n], &hs[n], ns[n]) == 3){
        if(strcmp(ids[n], id) == 0){
            strncpy(ns[n], newnick, NAME_LEN - 1);
            ns[n][NAME_LEN - 1] = 0;
        }
        n++;
    }
    fclose(f);
    f = fopen(USER_FILE, "w");
    if(!f) return;
    for(i = 0; i < n; i++) fprintf(f, "%s %lu %s\n", ids[i], hs[i], ns[i]);
    fclose(f);
}

// ---------------- 대화방/클라이언트 헬퍼 ----------------
// (아래 함수들은 모두 mtx 를 잡은 상태에서 호출된다)

static int room_member_count(int r){
    int i, cnt = 0;
    for(i = 0; i < MAX_CLIENT; i++)
        if(clients[i].in_use && clients[i].logged_in && clients[i].room == r) cnt++;
    return cnt;
}

static int find_room_by_name(const char* name){
    int i;
    for(i = 0; i < MAX_ROOM; i++)
        if(rooms[i].in_use && strcmp(rooms[i].name, name) == 0) return i;
    return -1;
}

static int find_client_by_nick(const char* nick){
    int i;
    for(i = 0; i < MAX_CLIENT; i++)
        if(clients[i].in_use && clients[i].logged_in && strcmp(clients[i].nick, nick) == 0)
            return i;
    return -1;
}

static int id_online(const char* id){
    int i;
    for(i = 0; i < MAX_CLIENT; i++)
        if(clients[i].in_use && clients[i].logged_in && strcmp(clients[i].id, id) == 0)
            return 1;
    return 0;
}

// 방 r 의 모든 인원에게 전송 (except_idx 는 제외, -1 이면 전원)
static void broadcast_room(int r, int except_idx, const char* line){
    int i;
    for(i = 0; i < MAX_CLIENT; i++){
        if(clients[i].in_use && clients[i].logged_in && clients[i].room == r && i != except_idx)
            sendf(clients[i].sock, "%s", line);
    }
}

// 로그인 된 전원에게 전송
static void broadcast_all(int except_idx, const char* line){
    int i;
    for(i = 0; i < MAX_CLIENT; i++){
        if(clients[i].in_use && clients[i].logged_in && i != except_idx)
            sendf(clients[i].sock, "%s", line);
    }
}

// 대화 내용을 logs/<방이름>.log 에 저장
static void log_room(const char* room_name, const char* line){
    char path[256], d[16];
    time_t t = time(NULL);
    FILE* f;
    mkdir(LOG_DIR, 0755);
    snprintf(path, sizeof(path), LOG_DIR "/%s.log", room_name);
    f = fopen(path, "a");
    if(f){
        strftime(d, sizeof(d), "%Y-%m-%d", localtime(&t));
        fprintf(f, "%s %s\n", d, line);
        fclose(f);
    }
}

// 방에서 나가기 공통 처리 (퇴장/로그아웃/강퇴/연결종료 모두 사용)
// reason 예: "", " (강퇴됨)", " (연결 종료)"
static void leave_room_locked(int me, const char* reason){
    int r = clients[me].room;
    char buf[BUFSIZE];
    int i, cnt;
    if(r < 0) return;

    // 음성 채팅 중이었다면 종료 지시
    if(clients[me].voice_on){
        sendf(clients[me].sock, "#VOICE_STOP");
        clients[me].voice_on = 0;
        clients[me].vaddr_set = 0;
    }

    clients[me].room = -1;
    cnt = room_member_count(r);
    snprintf(buf, sizeof(buf), ">> %s 님이 퇴장했습니다.%s (현재 %d명)",
             clients[me].nick, reason, cnt);
    broadcast_room(r, -1, buf);
    log_room(rooms[r].name, buf);

    if(cnt == 0){
        // 빈 방 자동 삭제
        printf("[서버] 빈 대화방 '%s' 삭제\n", rooms[r].name);
        rooms[r].in_use = 0;
    }
    else if(strcmp(rooms[r].owner_id, clients[me].id) == 0){
        // 방장이 나가면 남은 첫 번째 인원에게 방장 자동 위임
        for(i = 0; i < MAX_CLIENT; i++){
            if(clients[i].in_use && clients[i].logged_in && clients[i].room == r){
                strncpy(rooms[r].owner_id, clients[i].id, NAME_LEN - 1);
                snprintf(buf, sizeof(buf), ">> 방장이 %s 님으로 변경되었습니다.", clients[i].nick);
                broadcast_room(r, -1, buf);
                break;
            }
        }
    }
}

// ---------------- 명령어 처리 ----------------
// 반환값: 0 = 계속, -1 = 연결 종료(/quit)

static int handle_line(int me, char* line){
    client_t* c = &clients[me];
    char work[BUFSIZE], buf[BUFSIZE + 128], ts[16];
    char* p;
    char* cmd;
    int i, ret = 0;

    pthread_mutex_lock(&mtx);

    // ----- 일반 채팅 메시지 (명령어가 아닌 경우) -----
    if(line[0] != '/'){
        if(!c->logged_in){
            sendf(c->sock, "[안내] 먼저 로그인하세요. (/login <id> <pw>, 가입은 /signup)");
        }
        else if(c->room < 0){
            sendf(c->sock, "[안내] 대화방에 입장한 뒤 채팅할 수 있습니다. (/rooms 로 목록, /join 으로 입장)");
        }
        else{
            strncpy(work, line, sizeof(work) - 1);
            work[sizeof(work) - 1] = 0;
            filter_badwords(work);               // 금칙어 필터링
            timestr(ts, sizeof(ts));
            snprintf(buf, sizeof(buf), "[%s] %s: %s", ts, c->nick, work);
            broadcast_room(c->room, -1, buf);    // 본인 포함 방 전체에 전송
            log_room(rooms[c->room].name, buf);  // 서버에 대화 로그 저장
        }
        pthread_mutex_unlock(&mtx);
        return 0;
    }

    // ----- 명령어 파싱 -----
    strncpy(work, line, sizeof(work) - 1);
    work[sizeof(work) - 1] = 0;
    p = work;
    cmd = tok(&p);
    if(!cmd){ pthread_mutex_unlock(&mtx); return 0; }

    // ===== 로그인 없이 사용 가능한 명령 =====

    if(strcmp(cmd, "/help") == 0){
        sendf(c->sock, "──────────────── 명령어 목록 ────────────────");
        sendf(c->sock, " /signup <id> <pw>         회원가입");
        sendf(c->sock, " /login <id> <pw>          로그인");
        sendf(c->sock, " /logout                   로그아웃");
        sendf(c->sock, " /nick <새닉네임>           닉네임 변경(영구 저장)");
        sendf(c->sock, " /whoami                   내 정보 확인");
        sendf(c->sock, " /rooms [키워드]            대화방 목록/검색 필터링");
        sendf(c->sock, " /create <방이름> [비번]     대화방 생성(비번 지정 시 비밀방)");
        sendf(c->sock, " /join <방이름|번호> [비번]   대화방 입장");
        sendf(c->sock, " /leave                    대화방 퇴장(로비로)");
        sendf(c->sock, " /users                    현재 방 참가자 목록");
        sendf(c->sock, " /all                      전체 접속자 목록");
        sendf(c->sock, " /w <닉네임> <메시지>        귓속말");
        sendf(c->sock, " /kick <닉네임>             강퇴 (방장 전용)");
        sendf(c->sock, " /title <새이름>            방 이름 변경 (방장 전용)");
        sendf(c->sock, " /delegate <닉네임>         방장 위임 (방장 전용)");
        sendf(c->sock, " /away | /back             자리비움 설정/해제");
        sendf(c->sock, " /notice <메시지>           전체 공지 (관리자 전용)");
        sendf(c->sock, " /voice on|off             음성 채팅 시작/종료");
        sendf(c->sock, " /quit                     접속 종료");
        sendf(c->sock, "─────────────────────────────────────────────");
    }
    else if(strcmp(cmd, "/signup") == 0){
        char* id = tok(&p);
        char* pw = tok(&p);
        if(!id || !pw){
            sendf(c->sock, "[오류] 사용법: /signup <아이디> <비밀번호>");
        }
        else if(!valid_name(id, NAME_LEN) || !valid_name(pw, NAME_LEN)){
            sendf(c->sock, "[오류] 아이디/비밀번호는 공백 없이 1~31자여야 합니다.");
        }
        else if(user_exists(id)){
            sendf(c->sock, "[오류] 이미 존재하는 아이디입니다: %s", id);
        }
        else if(add_user(id, pw)){
            sendf(c->sock, "[성공] 회원가입 완료! /login %s <비밀번호> 로 로그인하세요.", id);
            printf("[서버] 회원가입: %s\n", id);
        }
        else{
            sendf(c->sock, "[오류] 회원 정보 저장에 실패했습니다.");
        }
    }
    else if(strcmp(cmd, "/login") == 0){
        char* id = tok(&p);
        char* pw = tok(&p);
        char nickbuf[NAME_LEN];
        if(c->logged_in){
            sendf(c->sock, "[오류] 이미 로그인 상태입니다. (/logout 후 다시 시도)");
        }
        else if(!id || !pw){
            sendf(c->sock, "[오류] 사용법: /login <아이디> <비밀번호>");
        }
        else if(!check_login(id, pw, nickbuf)){
            sendf(c->sock, "[오류] 아이디 또는 비밀번호가 올바르지 않습니다.");
        }
        else if(id_online(id)){
            sendf(c->sock, "[오류] 이미 접속 중인 계정입니다. (중복 로그인 금지)");
        }
        else{
            c->logged_in = 1;
            snprintf(c->id, NAME_LEN, "%s", id);
            snprintf(c->nick, NAME_LEN, "%s", nickbuf);
            c->room = -1;
            c->away = 0;
            c->is_admin = (strcmp(id, "admin") == 0);
            c->login_time = time(NULL);
            sendf(c->sock, "[성공] 로그인 성공! 환영합니다, %s 님.%s", c->nick,
                  c->is_admin ? " (관리자)" : "");
            sendf(c->sock, "[안내] /rooms 로 대화방 목록을 확인하세요.");
            snprintf(buf, sizeof(buf), "*** %s 님이 접속했습니다 ***", c->nick);
            broadcast_all(me, buf);
            printf("[서버] 로그인: %s (slot %d)\n", c->id, me);
        }
    }
    else if(strcmp(cmd, "/quit") == 0){
        sendf(c->sock, "[안내] 접속을 종료합니다. 안녕히 가세요!");
        ret = -1;
    }
    // ===== 이하 명령은 로그인 필요 =====
    else if(!c->logged_in){
        sendf(c->sock, "[오류] 로그인이 필요한 명령입니다. (/login <id> <pw>)");
    }
    else if(strcmp(cmd, "/logout") == 0){
        leave_room_locked(me, "");
        snprintf(buf, sizeof(buf), "*** %s 님이 로그아웃했습니다 ***", c->nick);
        broadcast_all(me, buf);
        printf("[서버] 로그아웃: %s\n", c->id);
        c->logged_in = 0;
        sendf(c->sock, "[성공] 로그아웃 되었습니다. (연결은 유지됩니다)");
    }
    else if(strcmp(cmd, "/nick") == 0){
        char* nn = tok(&p);
        if(!nn){
            sendf(c->sock, "[오류] 사용법: /nick <새닉네임>");
        }
        else if(!valid_name(nn, NAME_LEN)){
            sendf(c->sock, "[오류] 닉네임은 공백 없이 1~31자여야 합니다.");
        }
        else if(find_client_by_nick(nn) >= 0 || nick_exists_file(nn)){
            sendf(c->sock, "[오류] 이미 사용 중인 닉네임입니다: %s", nn);
        }
        else{
            snprintf(buf, sizeof(buf), ">> %s 님이 닉네임을 '%s' 로 변경했습니다.", c->nick, nn);
            strncpy(c->nick, nn, NAME_LEN - 1);
            c->nick[NAME_LEN - 1] = 0;
            save_nick(c->id, nn);   // 파일에도 영구 저장
            if(c->room >= 0) broadcast_room(c->room, -1, buf);
            sendf(c->sock, "[성공] 닉네임이 '%s' 로 변경되었습니다.", nn);
        }
    }
    else if(strcmp(cmd, "/whoami") == 0){
        int mins = (int)((time(NULL) - c->login_time) / 60);
        sendf(c->sock, "───── 내 정보 ─────");
        sendf(c->sock, " 아이디   : %s%s", c->id, c->is_admin ? " (관리자)" : "");
        sendf(c->sock, " 닉네임   : %s", c->nick);
        sendf(c->sock, " 위치     : %s", c->room >= 0 ? rooms[c->room].name : "로비");
        sendf(c->sock, " 상태     : %s", c->away ? "자리비움" : "온라인");
        sendf(c->sock, " 음성채팅 : %s", c->voice_on ? "참여 중" : "미참여");
        sendf(c->sock, " 접속시간 : %d분", mins);
    }
    else if(strcmp(cmd, "/rooms") == 0){
        char* kw = rest(&p);
        int shown = 0;
        if(kw) sendf(c->sock, "───── 대화방 검색: '%s' ─────", kw);
        else   sendf(c->sock, "───── 대화방 목록 ─────");
        for(i = 0; i < MAX_ROOM; i++){
            if(!rooms[i].in_use) continue;
            if(kw && !contains_ci(rooms[i].name, kw)) continue;  // 키워드 필터링
            sendf(c->sock, " [%d] %s (%d명)%s  방장:%s",
                  i, rooms[i].name, room_member_count(i),
                  rooms[i].pw[0] ? " [비밀방]" : "", rooms[i].owner_id);
            shown++;
        }
        if(shown == 0){
            if(kw) sendf(c->sock, " 검색 결과가 없습니다.");
            else   sendf(c->sock, " 개설된 대화방이 없습니다. /create <방이름> 으로 만들어보세요!");
        }
        sendf(c->sock, "───────────────────────");
    }
    else if(strcmp(cmd, "/create") == 0){
        char* name = tok(&p);
        char* rpw  = tok(&p);
        int slot = -1;
        if(c->room >= 0){
            sendf(c->sock, "[오류] 이미 방에 있습니다. 먼저 /leave 로 나가주세요.");
        }
        else if(!name){
            sendf(c->sock, "[오류] 사용법: /create <방이름> [비밀번호]");
        }
        else if(!valid_name(name, RNAME_LEN) || (rpw && !valid_name(rpw, NAME_LEN))){
            sendf(c->sock, "[오류] 방 이름/비밀번호는 공백 없이 입력해주세요.");
        }
        else if(find_room_by_name(name) >= 0){
            sendf(c->sock, "[오류] 같은 이름의 방이 이미 있습니다: %s", name);
        }
        else{
            for(i = 0; i < MAX_ROOM; i++) if(!rooms[i].in_use){ slot = i; break; }
            if(slot < 0){
                sendf(c->sock, "[오류] 더 이상 방을 만들 수 없습니다. (최대 %d개)", MAX_ROOM);
            }
            else{
                rooms[slot].in_use = 1;
                strncpy(rooms[slot].name, name, RNAME_LEN - 1);
                rooms[slot].name[RNAME_LEN - 1] = 0;
                strncpy(rooms[slot].pw, rpw ? rpw : "", NAME_LEN - 1);
                strncpy(rooms[slot].owner_id, c->id, NAME_LEN - 1);
                rooms[slot].created = time(NULL);
                c->room = slot;
                sendf(c->sock, "[성공] 대화방 '%s' 을(를) 만들고 입장했습니다.%s",
                      name, rpw ? " [비밀방]" : "");
                printf("[서버] 방 생성: '%s' (방장 %s)\n", name, c->id);
            }
        }
    }
    else if(strcmp(cmd, "/join") == 0){
        char* arg = tok(&p);
        char* rpw = tok(&p);
        int r = -1, digits = 1;
        if(c->room >= 0){
            sendf(c->sock, "[오류] 이미 방에 있습니다. 먼저 /leave 로 나가주세요.");
        }
        else if(!arg){
            sendf(c->sock, "[오류] 사용법: /join <방이름|번호> [비밀번호]");
        }
        else{
            // 숫자면 방 번호로, 아니면 이름으로 찾는다
            for(i = 0; arg[i]; i++) if(!isdigit((unsigned char)arg[i])) digits = 0;
            if(digits){
                r = atoi(arg);
                if(r < 0 || r >= MAX_ROOM || !rooms[r].in_use) r = -1;
            }
            else r = find_room_by_name(arg);

            if(r < 0){
                sendf(c->sock, "[오류] 그런 방이 없습니다: %s (/rooms 로 확인)", arg);
            }
            else if(rooms[r].pw[0] && (!rpw || strcmp(rooms[r].pw, rpw) != 0)){
                sendf(c->sock, "[오류] 비밀방입니다. 비밀번호가 올바르지 않습니다.");
            }
            else{
                char members[BUFSIZE] = "";
                c->room = r;
                snprintf(buf, sizeof(buf), ">> %s 님이 입장했습니다. (현재 %d명)",
                         c->nick, room_member_count(r));
                broadcast_room(r, me, buf);
                log_room(rooms[r].name, buf);
                // 현재 참여자 목록을 만들어 안내
                for(i = 0; i < MAX_CLIENT; i++){
                    if(clients[i].in_use && clients[i].logged_in && clients[i].room == r){
                        if(members[0]) strncat(members, ", ", sizeof(members) - strlen(members) - 1);
                        strncat(members, clients[i].nick, sizeof(members) - strlen(members) - 1);
                    }
                }
                sendf(c->sock, "[성공] '%s' 방에 입장했습니다. 참여자: %s", rooms[r].name, members);
            }
        }
    }
    else if(strcmp(cmd, "/leave") == 0){
        if(c->room < 0){
            sendf(c->sock, "[오류] 지금은 로비에 있습니다.");
        }
        else{
            leave_room_locked(me, "");
            sendf(c->sock, "[성공] 로비로 이동했습니다.");
        }
    }
    else if(strcmp(cmd, "/users") == 0){
        if(c->room < 0){
            sendf(c->sock, "[오류] 방에 입장한 뒤 사용할 수 있습니다. (전체 목록은 /all)");
        }
        else{
            sendf(c->sock, "───── '%s' 참가자 (%d명) ─────",
                  rooms[c->room].name, room_member_count(c->room));
            for(i = 0; i < MAX_CLIENT; i++){
                if(clients[i].in_use && clients[i].logged_in && clients[i].room == c->room){
                    sendf(c->sock, " - %s%s%s%s", clients[i].nick,
                          strcmp(rooms[c->room].owner_id, clients[i].id) == 0 ? " [방장]" : "",
                          clients[i].voice_on ? " [음성]" : "",
                          clients[i].away ? " [자리비움]" : "");
                }
            }
            sendf(c->sock, "──────────────────────────────");
        }
    }
    else if(strcmp(cmd, "/all") == 0){
        int cnt = 0;
        for(i = 0; i < MAX_CLIENT; i++)
            if(clients[i].in_use && clients[i].logged_in) cnt++;
        sendf(c->sock, "───── 전체 접속자 (%d명) ─────", cnt);
        for(i = 0; i < MAX_CLIENT; i++){
            if(clients[i].in_use && clients[i].logged_in){
                sendf(c->sock, " - %s (%s)%s", clients[i].nick,
                      clients[i].room >= 0 ? rooms[clients[i].room].name : "로비",
                      clients[i].away ? " [자리비움]" : "");
            }
        }
        sendf(c->sock, "──────────────────────────────");
    }
    else if(strcmp(cmd, "/w") == 0){
        char* target = tok(&p);
        char* msg = rest(&p);
        int t;
        if(!target || !msg){
            sendf(c->sock, "[오류] 사용법: /w <닉네임> <메시지>");
        }
        else if((t = find_client_by_nick(target)) < 0){
            sendf(c->sock, "[오류] 접속 중이 아닌 사용자입니다: %s", target);
        }
        else if(t == me){
            sendf(c->sock, "[오류] 자기 자신에게는 귓속말을 보낼 수 없습니다.");
        }
        else{
            filter_badwords(msg);
            timestr(ts, sizeof(ts));
            sendf(clients[t].sock, "[%s] [귓속말] %s: %s", ts, c->nick, msg);
            sendf(c->sock, "[%s] [귓속말→%s] %s", ts, target, msg);
            if(clients[t].away)
                sendf(c->sock, "[안내] %s 님은 현재 자리비움 상태입니다.", target);
        }
    }
    else if(strcmp(cmd, "/kick") == 0){
        char* target = tok(&p);
        int t;
        if(c->room < 0){
            sendf(c->sock, "[오류] 방에 입장한 뒤 사용할 수 있습니다.");
        }
        else if(strcmp(rooms[c->room].owner_id, c->id) != 0){
            sendf(c->sock, "[오류] 방장만 강퇴할 수 있습니다.");
        }
        else if(!target){
            sendf(c->sock, "[오류] 사용법: /kick <닉네임>");
        }
        else if((t = find_client_by_nick(target)) < 0 || clients[t].room != c->room){
            sendf(c->sock, "[오류] 이 방에 없는 사용자입니다: %s", target);
        }
        else if(t == me){
            sendf(c->sock, "[오류] 자기 자신은 강퇴할 수 없습니다.");
        }
        else{
            sendf(clients[t].sock, ">> 방장에 의해 '%s' 방에서 강퇴되었습니다.", rooms[c->room].name);
            leave_room_locked(t, " (강퇴됨)");
            sendf(c->sock, "[성공] %s 님을 강퇴했습니다.", target);
        }
    }
    else if(strcmp(cmd, "/title") == 0){
        char* nn = tok(&p);
        if(c->room < 0){
            sendf(c->sock, "[오류] 방에 입장한 뒤 사용할 수 있습니다.");
        }
        else if(strcmp(rooms[c->room].owner_id, c->id) != 0){
            sendf(c->sock, "[오류] 방장만 방 이름을 바꿀 수 있습니다.");
        }
        else if(!nn || !valid_name(nn, RNAME_LEN)){
            sendf(c->sock, "[오류] 사용법: /title <새이름> (공백 없이)");
        }
        else if(find_room_by_name(nn) >= 0){
            sendf(c->sock, "[오류] 같은 이름의 방이 이미 있습니다: %s", nn);
        }
        else{
            snprintf(buf, sizeof(buf), ">> 방 이름이 '%s' → '%s' 로 변경되었습니다.",
                     rooms[c->room].name, nn);
            strncpy(rooms[c->room].name, nn, RNAME_LEN - 1);
            rooms[c->room].name[RNAME_LEN - 1] = 0;
            broadcast_room(c->room, -1, buf);
        }
    }
    else if(strcmp(cmd, "/delegate") == 0){
        char* target = tok(&p);
        int t;
        if(c->room < 0){
            sendf(c->sock, "[오류] 방에 입장한 뒤 사용할 수 있습니다.");
        }
        else if(strcmp(rooms[c->room].owner_id, c->id) != 0){
            sendf(c->sock, "[오류] 방장만 위임할 수 있습니다.");
        }
        else if(!target){
            sendf(c->sock, "[오류] 사용법: /delegate <닉네임>");
        }
        else if((t = find_client_by_nick(target)) < 0 || clients[t].room != c->room){
            sendf(c->sock, "[오류] 이 방에 없는 사용자입니다: %s", target);
        }
        else{
            strncpy(rooms[c->room].owner_id, clients[t].id, NAME_LEN - 1);
            snprintf(buf, sizeof(buf), ">> 방장이 %s 님으로 변경되었습니다.", clients[t].nick);
            broadcast_room(c->room, -1, buf);
        }
    }
    else if(strcmp(cmd, "/away") == 0){
        c->away = 1;
        sendf(c->sock, "[성공] 자리비움 상태로 변경되었습니다. (/back 으로 해제)");
        if(c->room >= 0){
            snprintf(buf, sizeof(buf), ">> %s 님이 자리를 비웠습니다.", c->nick);
            broadcast_room(c->room, me, buf);
        }
    }
    else if(strcmp(cmd, "/back") == 0){
        c->away = 0;
        sendf(c->sock, "[성공] 온라인 상태로 돌아왔습니다.");
        if(c->room >= 0){
            snprintf(buf, sizeof(buf), ">> %s 님이 돌아왔습니다.", c->nick);
            broadcast_room(c->room, me, buf);
        }
    }
    else if(strcmp(cmd, "/notice") == 0){
        char* msg = rest(&p);
        if(!c->is_admin){
            sendf(c->sock, "[오류] 관리자(admin 계정)만 공지를 보낼 수 있습니다.");
        }
        else if(!msg){
            sendf(c->sock, "[오류] 사용법: /notice <메시지>");
        }
        else{
            snprintf(buf, sizeof(buf), "*** [전체공지] %s ***", msg);
            broadcast_all(-1, buf);
            printf("[서버] 전체공지: %s\n", msg);
        }
    }
    else if(strcmp(cmd, "/voice") == 0){
        char* sub = tok(&p);
        if(!sub || (strcmp(sub, "on") != 0 && strcmp(sub, "off") != 0)){
            sendf(c->sock, "[오류] 사용법: /voice on 또는 /voice off");
        }
        else if(strcmp(sub, "on") == 0){
            if(c->room < 0){
                sendf(c->sock, "[오류] 방에 입장한 뒤 음성 채팅을 시작할 수 있습니다.");
            }
            else if(c->voice_on){
                sendf(c->sock, "[오류] 이미 음성 채팅 중입니다.");
            }
            else{
                c->voice_on = 1;
                c->vaddr_set = 0;
                c->voice_key = (uint32_t)rand();
                // 클라이언트에게 음성 시작 지시 (슬롯번호/인증키/UDP포트 전달)
                sendf(c->sock, "#VOICE_START %d %u %d", me, c->voice_key, udp_port);
                sendf(c->sock, "[성공] 음성 채팅 시작! 같은 방에서 /voice on 한 사람끼리 연결됩니다.");
                snprintf(buf, sizeof(buf), ">> %s 님이 음성 채팅에 참여했습니다.", c->nick);
                broadcast_room(c->room, me, buf);
            }
        }
        else{ // off
            if(!c->voice_on){
                sendf(c->sock, "[오류] 음성 채팅 중이 아닙니다.");
            }
            else{
                c->voice_on = 0;
                c->vaddr_set = 0;
                sendf(c->sock, "#VOICE_STOP");
                sendf(c->sock, "[성공] 음성 채팅을 종료했습니다.");
                if(c->room >= 0){
                    snprintf(buf, sizeof(buf), ">> %s 님이 음성 채팅에서 나갔습니다.", c->nick);
                    broadcast_room(c->room, me, buf);
                }
            }
        }
    }
    else{
        sendf(c->sock, "[오류] 알 수 없는 명령어입니다: %s (/help 참고)", cmd);
    }

    pthread_mutex_unlock(&mtx);
    return ret;
}

// ---------------- 연결 종료 처리 ----------------

static void disconnect_client(int me){
    char buf[BUFSIZE];
    pthread_mutex_lock(&mtx);
    if(clients[me].in_use){
        leave_room_locked(me, " (연결 종료)");
        if(clients[me].logged_in){
            snprintf(buf, sizeof(buf), "*** %s 님이 접속을 종료했습니다 ***", clients[me].nick);
            broadcast_all(me, buf);
            printf("[서버] 접속 종료: %s (slot %d)\n", clients[me].id, me);
        }
        else{
            printf("[서버] 접속 종료: (비로그인, slot %d)\n", me);
        }
        close(clients[me].sock);
        clients[me].in_use = 0;
        clients[me].logged_in = 0;
    }
    pthread_mutex_unlock(&mtx);
}

// ---------------- 클라이언트 처리 스레드 ----------------

void* handle_clnt(void* arg)
{
    int me = (int)(intptr_t)arg;       // 클라이언트 슬롯 번호
    int sock = clients[me].sock;
    char recvbuf[BUFSIZE * 2];
    int rlen = 0;

    sendf(sock, "=============================================");
    sendf(sock, "  C-Discord 멀티 채팅 서버에 오신 것을 환영합니다!");
    sendf(sock, "=============================================");
    sendf(sock, " 가입     : /signup <아이디> <비밀번호>");
    sendf(sock, " 로그인   : /login <아이디> <비밀번호>");
    sendf(sock, " 전체 명령: /help");

    while(1){
        int n = read(sock, recvbuf + rlen, sizeof(recvbuf) - rlen - 1);
        if(n <= 0) break;               // 연결 종료 또는 오류
        rlen += n;
        recvbuf[rlen] = 0;

        // TCP 는 스트림이므로 개행 단위로 잘라서 한 줄씩 처리한다
        char* nl;
        while((nl = strchr(recvbuf, '\n')) != NULL){
            int restlen;
            *nl = 0;
            if(nl > recvbuf && *(nl - 1) == '\r') *(nl - 1) = 0;  // CRLF 대응
            if(handle_line(me, recvbuf) < 0){
                disconnect_client(me);
                return NULL;
            }
            restlen = rlen - (int)(nl - recvbuf + 1);
            memmove(recvbuf, nl + 1, restlen + 1);
            rlen = restlen;
        }
        // 개행 없이 버퍼가 가득 차면(비정상 입력) 버린다
        if(rlen >= BUFSIZE) rlen = 0;
    }

    disconnect_client(me);
    return NULL;
}

// ---------------- 음성 릴레이 스레드 (UDP) ----------------
// 패킷 구조: [4바이트 슬롯번호][4바이트 인증키][음성 PCM 데이터...]
// payload 가 없는 8바이트 패킷은 주소 등록용(등록/keepalive) 패킷이다.

void* voice_relay(void* arg)
{
    char pkt[BUFSIZE];
    struct sockaddr_in from;
    socklen_t flen;
    (void)arg;

    while(1){
        int n, i, r;
        uint32_t idx, key;
        flen = sizeof(from);
        n = (int)recvfrom(udp_sock, pkt, sizeof(pkt), 0, (struct sockaddr*)&from, &flen);
        if(n < 8) continue;

        memcpy(&idx, pkt, 4);
        memcpy(&key, pkt + 4, 4);
        idx = ntohl(idx);
        key = ntohl(key);

        pthread_mutex_lock(&mtx);
        // 슬롯번호/인증키 검증 → 위조 패킷 차단
        if(idx >= MAX_CLIENT || !clients[idx].in_use ||
           !clients[idx].voice_on || clients[idx].voice_key != key){
            pthread_mutex_unlock(&mtx);
            continue;
        }
        // 발신자의 UDP 주소를 기억해 둔다 (수신용)
        clients[idx].vaddr = from;
        clients[idx].vaddr_set = 1;

        r = clients[idx].room;
        if(n > 8 && r >= 0){
            // 같은 방에서 음성 채팅 중인 다른 사람들에게 음성 데이터 중계
            for(i = 0; i < MAX_CLIENT; i++){
                if((int)idx == i) continue;
                if(clients[i].in_use && clients[i].logged_in && clients[i].room == r &&
                   clients[i].voice_on && clients[i].vaddr_set){
                    sendto(udp_sock, pkt + 8, n - 8, 0,
                           (struct sockaddr*)&clients[i].vaddr, sizeof(clients[i].vaddr));
                }
            }
        }
        pthread_mutex_unlock(&mtx);
    }
    return NULL;
}

// ---------------- main ----------------

int main(int argc, char* argv[]){
    int serv_sock;
    int clnt_sock;
    pthread_t t_id;
    int opt = 1;

    struct sockaddr_in serv_addr;
    struct sockaddr_in clnt_addr;
    struct sockaddr_in udp_addr;
    unsigned int clnt_addr_size;

    if(2 != argc){
        printf("Usage : %s <port>\n", argv[0]);
        exit(1);
    }

    srand((unsigned)time(NULL));
    signal(SIGPIPE, SIG_IGN);   // 끊긴 소켓에 write 해도 서버가 죽지 않게
    setvbuf(stdout, NULL, _IOLBF, 0);   // 서버 로그를 줄 단위로 즉시 출력

    // ----- TCP 서버 소켓 (채팅/명령용) -----
    serv_sock = socket(PF_INET, SOCK_STREAM, 0);
    if(-1 == serv_sock){
        error_handling("socket() error");
    }
    setsockopt(serv_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    serv_addr.sin_port = htons(atoi(argv[1]));

    if(-1 == bind(serv_sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr))){
        error_handling("bind() error");
    }
    if(-1 == listen(serv_sock, 5)){
        error_handling("listen() error");
    }

    // ----- UDP 소켓 (음성 채팅용, TCP 포트 + 1) -----
    udp_port = atoi(argv[1]) + 1;
    udp_sock = socket(PF_INET, SOCK_DGRAM, 0);
    if(-1 == udp_sock){
        error_handling("udp socket() error");
    }
    memset(&udp_addr, 0, sizeof(udp_addr));
    udp_addr.sin_family = AF_INET;
    udp_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    udp_addr.sin_port = htons(udp_port);
    if(-1 == bind(udp_sock, (struct sockaddr*)&udp_addr, sizeof(udp_addr))){
        error_handling("udp bind() error");
    }
    pthread_create(&t_id, NULL, voice_relay, NULL);
    pthread_detach(t_id);

    printf("=============================================\n");
    printf(" C-Discord 서버 시작\n");
    printf("  - 채팅(TCP) 포트 : %s\n", argv[1]);
    printf("  - 음성(UDP) 포트 : %d\n", udp_port);
    printf("=============================================\n");

    clnt_addr_size = sizeof(clnt_addr);

    while(1){
        int slot = -1, i;
        clnt_sock = accept(serv_sock, (struct sockaddr*)&clnt_addr, &clnt_addr_size);
        if(-1 == clnt_sock){
            continue;   // accept 실패 시 서버는 계속 동작
        }

        // 빈 슬롯 탐색 (연결이 끊긴 자리를 재사용 → 원본 코드의 배열 당기기 방식 개선)
        pthread_mutex_lock(&mtx);
        for(i = 0; i < MAX_CLIENT; i++){
            if(!clients[i].in_use){ slot = i; break; }
        }
        if(slot < 0){
            pthread_mutex_unlock(&mtx);
            sendf(clnt_sock, "[오류] 서버가 가득 찼습니다. 잠시 후 다시 접속해주세요.");
            close(clnt_sock);
            continue;
        }
        memset(&clients[slot], 0, sizeof(client_t));
        clients[slot].in_use = 1;
        clients[slot].sock = clnt_sock;
        clients[slot].room = -1;
        pthread_mutex_unlock(&mtx);

        printf("[서버] 새 연결: %s:%d (slot %d)\n",
               inet_ntoa(clnt_addr.sin_addr), ntohs(clnt_addr.sin_port), slot);

        // 슬롯 번호를 값으로 전달 (원본의 포인터 전달 race condition 개선)
        pthread_create(&t_id, NULL, handle_clnt, (void*)(intptr_t)slot);
        pthread_detach(t_id);
    }

    return 0;
}
