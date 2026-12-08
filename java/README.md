<h1 align="center">Java</h1>

<h4 align="center">객체지향으로 짠 렌터카 관리 프로그램과 Spring Boot 주문 관리 예제</h4>

<p align="center">
<img alt="Java" src="https://img.shields.io/badge/Java-OOP-ED8B00">
<img alt="Spring Boot" src="https://img.shields.io/badge/Spring%20Boot-JPA-6DB33F">
<img alt="Maven" src="https://img.shields.io/badge/Maven-project01-C71A36">
</p>

| 폴더 | 내용 |
|---|---|
| [CarSystem](CarSystem) | 콘솔 렌터카 관리 프로그램 |
| [spring-demo](spring-demo) | Spring Boot + JPA 로 회원 · 상품 · 주문 다루기 |
| [project01](project01) | 수업 실습 (Maven) |

## CarSystem — 렌터카 관리

메뉴에서 차량 등록, 고객 등록, 대여, 주문 조회, 저장 · 불러오기, 포인트 조회, 대여 기록 조회를 고른다.

```mermaid
classDiagram
  class RentalOrder { <<abstract>> +calculateTotalPrice() }
  RentalOrder <|-- ShortTermRental
  RentalOrder <|-- LongTermRental
  class RentalObserver { <<interface>> }
  RentalObserver <|.. OrderManager
  class FileHandler~T~ { <<interface>> }
  FileHandler <|.. CSVHandler
  Thread <|-- RentalProcess
  RentalProcess --> RentalObserver : 대여가 끝나면 알림
  CarRentalSystem --> RentalOrder
  CarRentalSystem --> RentalProcess
```

| 기법 | 적용한 곳 |
|---|---|
| 추상 클래스 · 다형성 | 7일 이하는 `ShortTermRental`, 넘으면 `LongTermRental`. 요금 계산을 각자 구현 |
| 옵저버 패턴 | 대여가 끝나면 `RentalProcess` 가 `OrderManager` 에 알려 기록을 남김 |
| 스레드 · 동기화 | 대여 한 건이 스레드 하나. 차가 대여 중이면 대기 줄(`WaitingCustomer`)에 넣고, 반납되면 다음 고객에게 배정 |
| 제네릭 인터페이스 | `FileHandler<T>` 를 `CSVHandler` 가 구현해 CSV 로 저장 · 불러오기 |
| 예외 처리 | CSV 형식이 틀리면 `DataFormatException` 을 던짐 |

## spring-demo — 주문 관리

컨트롤러 → 서비스 → 리포지토리(`JpaRepository`) 구조. 화면은 정적 HTML 7개.

| 엔티티 | 관계 |
|---|---|
| `Member` | 주소(`Address`)를 값 타입으로 포함, 주문과 1 : N |
| `Order` | 회원과 N : 1, 주문 상품과 1 : N, 배송과 1 : 1 |
| `Item` | 단일 테이블 상속으로 `Book` · `Album` · `Movie` |

| 요청 | 하는 일 |
|---|---|
| `POST /회원가입`, `GET /회원목록` | 회원 |
| `POST /상품등록_책` · `_앨범` · `_영화`, `GET /상품목록` | 상품 |
| `POST /주문`, `GET /주문내역`, `DELETE /order/{id}` | 주문과 취소 |
