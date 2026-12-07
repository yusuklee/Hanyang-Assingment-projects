# Hanyang Assignment Projects

한양대학교 수업에서 만든 과제와 프로젝트를 분야별로 모았다.

| 폴더 | 분야 | 내용 | 언어 |
|---|---|---|---|
| [network-chat](network-chat) | 네트워크 | 멀티스레드 TCP 채팅 서버와 클라이언트. 회원가입 · 대화방 · 방장 권한 · 귓속말 · UDP 음성 채팅 | C |
| [database-bplus-tree](database-bplus-tree) | 데이터베이스 | 디스크에 저장하는 B+ 트리. 삽입 · 검색 · 삭제 | C |
| [programming-languages](programming-languages) | 프로그래밍 언어 | 산술 표현식 인터프리터(Scheme · Haskell), 재귀 하강 구문 분석기(Python) | Scheme, Haskell, Python |
| [data-structures](data-structures) | 자료구조 | 연결 리스트, 스택 · 큐, 트리 · 힙 · 그래프, 스킵 리스트, 정렬 · 탐색 | C |
| [java](java) | 자바 | 렌터카 관리 시스템, Spring Boot 주문 관리 예제 | Java |
| [web-book-rental](web-book-rental) | 웹 | 도서 대여 사이트. 회원 · 도서 · 대여 · 통계 | Python (Django), MySQL |
| [web-pet-hotel](web-pet-hotel) | 웹 | 펫호텔 중개 사이트 PAW SURE. 숙소 목록 · 로그인 · 예약 | JavaScript (Node.js) |
| [news-data-eda](news-data-eda) | 데이터 수집 | FakeNewsNet 뉴스 본문 · 트윗 수집 스크립트 | Python |

## 폴더별

### network-chat — 멀티스레드 채팅 서버

수업에서 받은 `multi_server.cc` 를 바탕으로 서버와 클라이언트를 새로 짰다. 공유 자료구조를 mutex 로 보호하고, TCP 스트림을 줄 단위로 나눠 처리한다. 명령어와 프로토콜은 [기능명세서](network-chat/기능명세서.md)에 있다.

```bash
cd network-chat && make
./chat_server 9000
./chat_client 127.0.0.1 9000
```

### database-bplus-tree — 디스크 기반 B+ 트리

`open_table` · `db_insert` · `db_find` · `db_delete` 를 구현했다. `main.c` 는 명령어로 넣고 찾고 지워 보는 프로그램이다.

```bash
cd database-bplus-tree && gcc main.c -o main && ./main
```

### programming-languages

- [HW3_Interpreter](programming-languages/HW3_Interpreter): 내장 `eval` 과 파서 라이브러리 없이 산술 표현식 인터프리터를 Scheme 과 Haskell 로 각각 구현. [보고서](programming-languages/HW3_Interpreter/REPORT.md)
- [recursive-descent](programming-languages/recursive-descent): 재귀 하강 구문 분석기

### data-structures

| 폴더 | 파일 |
|---|---|
| LinkedList | 단일 · 이중 연결 리스트, 삽입 · 삭제 |
| Stack_and_queue | 배열 · 연결 스택, 선형 · 원형 큐, 중위 → 후위 변환 |
| Tree | 이진 탐색 트리, 스레드 이진 트리, 최소 힙, 인접 리스트, BFS |
| Using_list | 스킵 리스트, 다항식, 희소 행렬 |
| sort · search | 버블 · 선택 · 삽입 · 병합 · 퀵 정렬, 선형 · 이진 탐색 |

### java

- [CarSystem](java/CarSystem): 렌터카 관리. 단기 · 장기 대여를 추상 클래스로 나누고, 옵저버 인터페이스, 제네릭 파일 핸들러(CSV), 스레드를 썼다
- [spring-demo](java/spring-demo): Spring Boot + JPA 로 회원 · 상품 · 주문을 다루는 예제
- [project01](java/project01): 수업 시간 실습

### web-book-rental — 도서 대여 사이트

Django 앱 4개(`accounts` · `books` · `loans` · `stats`)와 MySQL. Docker Compose 로 띄운다.

```bash
cd web-book-rental && docker compose up --build     # http://localhost:8000
```

### web-pet-hotel — PAW SURE

Node.js 기본 모듈만으로 만든 서버(`server.js`)와 정적 화면. 회원가입 · 로그인(PBKDF2 해시)과 예약을 JSON 파일에 저장한다.

```bash
cd web-pet-hotel && npm start                       # http://localhost:3000
```

### news-data-eda

[FakeNewsNet](https://github.com/KaiDMML/FakeNewsNet) 수집 코드에 X API v2 용 트윗 · 리트윗 수집 스크립트를 더한 것. 데이터셋 CSV 는 원본 저장소에서 받는다. 자세한 것은 [README](news-data-eda/README.md).
