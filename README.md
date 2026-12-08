<h1 align="center">Hanyang Assignment Projects</h1>

<h4 align="center">한양대학교 수업에서 만든 과제와 프로젝트. 네트워크 · 데이터베이스 · 프로그래밍 언어 · 자료구조 · 웹</h4>

<p align="center">
<img alt="C" src="https://img.shields.io/badge/C-00599C?logo=c&logoColor=white">
<img alt="Java" src="https://img.shields.io/badge/Java-ED8B00?logo=openjdk&logoColor=white">
<img alt="Python" src="https://img.shields.io/badge/Python-3776AB?logo=python&logoColor=white">
<img alt="JavaScript" src="https://img.shields.io/badge/JavaScript-F7DF1E?logo=javascript&logoColor=black">
<img alt="Haskell" src="https://img.shields.io/badge/Haskell-5D4F85?logo=haskell&logoColor=white">
<img alt="Scheme" src="https://img.shields.io/badge/Scheme-9F1D20">
</p>

## 프로젝트

| | 프로젝트 | 한 줄 소개 | 언어 |
|:--:|---|---|---|
| 💬 | [**network-chat**](network-chat) | 멀티스레드 TCP 채팅 서버. 대화방 · 방장 권한 · 귓속말 · UDP 음성 채팅 | C |
| 🌳 | [**database-bplus-tree**](database-bplus-tree) | 4KB 페이지로 파일에 저장하는 B+ 트리. 분할 · 병합 · 재분배 | C |
| 🧮 | [**programming-languages**](programming-languages) | 산술 표현식 인터프리터와 구문 분석기 | Scheme · Haskell · Python |
| 🧱 | [**data-structures**](data-structures) | 연결 리스트, 스택 · 큐, 트리 · 힙 · 그래프, 스킵 리스트, 정렬 · 탐색 27개 | C |
| ☕ | [**java**](java) | 렌터카 관리 프로그램(옵저버 · 스레드 · 제네릭), Spring Boot 주문 관리 | Java |
| 📚 | [**web-book-rental**](web-book-rental) | 도서 대여 사이트. 대여 규칙과 통계 | Django · MySQL |
| 🐾 | [**web-pet-hotel**](web-pet-hotel) | 펫호텔 중개 사이트. 외부 패키지 없는 Node.js 서버 | JavaScript |
| 📰 | [**news-data-eda**](news-data-eda) | FakeNewsNet 뉴스 본문 · 트윗 수집 스크립트 | Python |

폴더마다 README 가 있다.

## 주요 프로젝트

**[network-chat](network-chat)** — 106줄짜리 예제 서버를 1,029줄의 채팅 서버로 다시 짰다. 경쟁 상태와 메시지 경계 문제를 고치고 UDP 음성 채팅을 붙였다.

```bash
cd network-chat && make
./chat_server 9000
./chat_client 127.0.0.1 9000
```

**[database-bplus-tree](database-bplus-tree)** — 디스크에 저장하는 B+ 트리. 파일을 닫았다 열어도 그대로 찾는다.

```bash
cd database-bplus-tree && gcc main.c -o main && ./main
```

**[web-pet-hotel](web-pet-hotel)** — `npm start` 한 줄로 실행된다.

<p align="center">
<img src="web-pet-hotel/docs/home.png" width="760" alt="PAW SURE 첫 화면">
</p>
