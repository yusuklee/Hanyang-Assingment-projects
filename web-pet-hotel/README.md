<h1 align="center">PAW SURE</h1>

<h4 align="center">펫호텔을 지역 · 조건으로 찾아 예약을 요청하는 중개 사이트. 외부 패키지 없이 Node.js 기본 모듈만으로 만든 서버</h4>

<p align="center">
<img alt="Node.js" src="https://img.shields.io/badge/Node.js-18%2B-339933">
<img alt="Dependencies" src="https://img.shields.io/badge/dependencies-0-2ea44f">
<img alt="Frontend" src="https://img.shields.io/badge/frontend-Vanilla%20JS-F7DF1E">
<img alt="Docker" src="https://img.shields.io/badge/Docker-node%3A20--slim-2496ED">
</p>

<p align="center">
<img src="docs/home.png" width="820" alt="PAW SURE 첫 화면: 검색 막대, 조건 버튼, 숙소 카드">
</p>

## 빠른 실행

```bash
npm start            # http://localhost:3000
```

Docker 로는 `docker build -t paw-sure . && docker run -p 3000:3000 paw-sure`. Render 배포 방법은 [DEPLOY.md](DEPLOY.md).

## 화면

| 숙소 목록 | 숙소 상세 · 예약 |
|:--:|:--:|
| ![숙소 목록](docs/home.png) | ![숙소 상세](docs/room.png) |

<sup>화면 그림 속 숙소 사진은 모자이크했다.</sup>

## 기능

- **찾기** — 지역 · 날짜 · 반려동물 수로 검색, 조건 버튼(서울 · 경기 · 인천 · 유치원 · 24시간 돌봄 · 고양이 가능)
- **숙소 상세** — 사진, 객실 정보, 별점과 후기, 날짜에 따른 요금
- **회원** — 회원가입 · 로그인 · 로그아웃. 비밀번호는 PBKDF2(SHA-256, 100,000회)로 해시, 세션은 HttpOnly 쿠키
- **예약 요청** — 요청을 서버의 JSON 파일에 저장

## API

| 요청 | 하는 일 |
|---|---|
| `GET /api/hotels`, `GET /api/hotels/:id`, `GET /api/hotels/:id/reviews` | 숙소 목록 · 상세 · 후기 |
| `POST /api/auth/signup` · `login` · `logout`, `GET /api/auth/me` | 회원 |
| `POST /api/bookings` | 예약 요청 저장 |

## 구성

| 파일 | 내용 |
|---|---|
| `server.js` | `http` · `fs` · `crypto` 만 쓰는 서버. 정적 파일, API, 세션 |
| `index.html` · `app.js` | 첫 화면과 검색 · 필터 |
| `room.html` · `room.js` | 숙소 상세와 예약 |
| `auth.js` | 로그인 · 회원가입 창 |
| `styles.css` | 화면 모양 |

회원과 예약은 `data/` 의 JSON 파일에 저장한다. 데모용이라 서버를 다시 배포하면 지워질 수 있다.
