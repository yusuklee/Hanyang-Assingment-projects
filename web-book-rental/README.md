<h1 align="center">Book Rental</h1>

<h4 align="center">Django 로 만든 도서 대여 사이트. 회원 · 도서 · 대여 · 통계</h4>

<p align="center">
<img alt="Django" src="https://img.shields.io/badge/Django-6.0-092E20">
<img alt="MySQL" src="https://img.shields.io/badge/MySQL-8.0-4479A1">
<img alt="Docker" src="https://img.shields.io/badge/Docker-Compose-2496ED">
<img alt="Gunicorn" src="https://img.shields.io/badge/server-Gunicorn-499848">
</p>

## 빠른 실행

```bash
cp .env.example .env                                # DB_PASSWORD 를 정한다
docker compose up --build
docker compose exec web python manage.py migrate     # 처음 한 번
```

http://localhost:8000 을 연다.

## 기능

| 앱 | 주소 | 하는 일 |
|---|---|---|
| `accounts` | `/accounts/register/` · `login/` · `logout/` · `members/` | 회원가입, 로그인, 회원 목록 |
| `books` | `/books/`, `/books/<id>/`, `add/` · `edit/` · `delete/` | 도서 목록(제목 · 저자 검색, 정렬, 카테고리 필터) · 상세 · 등록 · 수정 · 삭제 |
| | `/books/categories/`, `/books/<id>/review/` | 카테고리 관리, 별점(1 ~ 5)과 후기 |
| `loans` | `/loans/borrow/<id>/` · `return/<id>/` · `history/` | 대여, 반납, 내 대여 기록 |
| `stats` | `/stats/popular/` · `monthly/` · `category-ratio/` | 최근 3개월 인기 도서, 월별 대여 추이, 카테고리 비율 |

## 대여 규칙

- 한 사람이 동시에 3권까지
- 같은 책을 이미 빌린 상태면 다시 빌릴 수 없음
- 7일 넘게 반납하지 않은 책이 있으면 새로 빌릴 수 없음
- 책 한 권에 실물이 여러 권(`BookCopy`) 있고, 남은 실물이 있을 때만 대여

## 데이터 모델

```mermaid
erDiagram
  User ||--o{ Loan : 빌림
  User ||--o{ Review : 작성
  Book ||--o{ BookCopy : 실물
  Book ||--o{ Review : 후기
  Book }o--o{ Category : 분류
  BookCopy ||--o{ Loan : 대여
```

## 구성

```text
web-book-rental/
├─ Dockerfile            python 3.13 + gunicorn
├─ docker-compose.yml    web(8000) + db(MySQL 8.0)
└─ project/
   ├─ accounts/          사용자 모델(AbstractUser), 로그인
   ├─ books/             도서 · 카테고리 · 실물 · 후기
   ├─ loans/             대여 · 반납
   ├─ stats/             통계
   └─ templates/ · static/
```
