<h1 align="center">C-Discord</h1>

<h4 align="center">C 로 짠 멀티스레드 채팅 서버와 클라이언트. 대화방 · 방장 권한 · 귓속말에 UDP 음성 채팅까지</h4>

<p align="center">
<img alt="C" src="https://img.shields.io/badge/C-pthread-00599C">
<img alt="TCP" src="https://img.shields.io/badge/chat-TCP-2ea44f">
<img alt="UDP" src="https://img.shields.io/badge/voice-UDP-f2760a">
<img alt="Platform" src="https://img.shields.io/badge/platform-Linux%20%2F%20WSL-555555">
</p>

수업에서 받은 `multi_server.cc`(접속자 전체에게 그대로 되돌려 보내는 106줄짜리 서버)를 바탕으로, 서버 1,029줄과 클라이언트 235줄을 새로 짰다.

## 빠른 실행

```bash
make                              # chat_server, chat_client 생성

./chat_server 9000                # TCP 9000, 음성은 UDP 9001
./chat_client 127.0.0.1 9000      # 터미널을 더 열어 여러 명 접속
```

```text
/signup yusuk 1234
/login yusuk 1234
/create 네트워크과제방
안녕하세요!
/w hwijin 과제 언제까지야?
/voice on
```

## 기능

| 분류 | 명령어 | 내용 |
|---|---|---|
| 회원 | `/signup` `/login` `/logout` `/nick` `/whoami` | `users.txt` 에 저장, 비밀번호는 해시로, 중복 로그인 방지 |
| 대화방 | `/create` `/rooms` `/join` `/leave` `/users` `/all` | 비밀방, 키워드 검색, 빈 방 자동 삭제 |
| 방장 | `/kick` `/title` `/delegate` | 강퇴, 방 이름 변경, 방장 위임. 방장이 나가면 자동 위임 |
| 메시지 | 일반 입력, `/w`, `/notice` | 타임스탬프, 귓속말, 관리자 공지, 금칙어 필터, 방별 로그 저장 |
| 상태 | `/away` `/back` | 자리비움 표시 |
| 음성 | `/voice on` `/voice off` | 같은 방에서 켠 사람끼리 UDP 로 중계 |

전체 29개 기능과 예외 처리는 [기능명세서](기능명세서.md)에 있다.

## 구조

```mermaid
flowchart TB
  subgraph 클라이언트
    K[키보드 입력] --> T1[TCP 전송]
    R[recv_thread<br>메시지 출력]
    VS[voice_send_thread<br>마이크 → UDP]
    VR[voice_recv_thread<br>UDP → 스피커]
  end
  subgraph 서버
    M[main<br>accept 루프]
    H[handle_clnt<br>접속자마다 1개]
    V[voice_relay<br>UDP 중계 1개]
    D[(clients · rooms<br>mutex 로 보호)]
    M --> H --> D
    V --> D
  end
  T1 -->|TCP 텍스트| H
  H -->|TCP 텍스트| R
  VS -->|UDP| V -->|UDP| VR
```

- **서버**: 접속자마다 스레드 하나(`handle_clnt`)가 명령어를 해석하고 방에 방송한다. 음성은 스레드 하나(`voice_relay`)가 따로 맡는다.
- **클라이언트**: 입력과 수신을 스레드로 나눴다. 음성을 켜면 송신 · 수신 스레드가 더 뜬다.
- **한도**: 동시 접속 64명, 대화방 32개.

## 음성 패킷

```text
 0        4        8                         n
 ├────────┼────────┼─────────────────────────┤
 │ 슬롯번호 │ 인증키  │  PCM 음성 (16kHz · 16bit · mono) │
 └────────┴────────┴─────────────────────────┘
```

- 서버는 슬롯번호와 인증키가 맞는 패킷만 같은 방 사람에게 중계한다. 인증키는 `/voice on` 할 때마다 새로 발급한다.
- 음성 없이 8바이트만 보내는 패킷으로 주소를 등록한다. 마이크가 없어도 듣기만 할 수 있다.

## 원본에서 고친 것

| 구분 | 원본 `multi_server.cc` | 고친 것 |
|---|---|---|
| 공유 배열 | 잠금 없음 | mutex 로 접속자 · 대화방 · 파일 접근 보호 |
| 스레드 인자 | 값으로 넘기고 주소로 읽는 버그 | 슬롯 번호를 값으로 전달 |
| 퇴장 정리 | 배열 당기기가 오타로 동작하지 않음 | 끊긴 자리를 표시해 두고 새 접속에 재사용 |
| 메시지 경계 | `read()` 결과를 그대로 중계 | 수신 버퍼에 모아 줄 단위로 분리 |
| 끊긴 소켓 | SIGPIPE 로 서버가 죽을 수 있음 | SIGPIPE 무시 |
| 스레드 자원 | join · detach 없음 | `pthread_detach` 로 자동 회수 |
| 포트 재사용 | 없음 | `SO_REUSEADDR` |

## 파일

| 파일 | 내용 |
|---|---|
| `chat_server.c` | 서버 |
| `chat_client.c` | 클라이언트 |
| `multi_server.cc` | 수업에서 받은 원본 |
| `기능명세서.md` | 기능 · 프로토콜 · 예외 처리 명세 |
