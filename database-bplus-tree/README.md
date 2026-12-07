<h1 align="center">Disk-based B+ Tree</h1>

<h4 align="center">4KB 페이지 단위로 파일에 저장하는 B+ 트리. 삽입 · 검색 · 삭제와 노드 분할 · 병합 · 재분배까지 C 로 구현</h4>

<p align="center">
<img alt="C" src="https://img.shields.io/badge/C-language-00599C">
<img alt="Page" src="https://img.shields.io/badge/page-4096%20bytes-555555">
<img alt="Record" src="https://img.shields.io/badge/record-key%208B%20%2B%20value%20120B-555555">
</p>

## 실행

```bash
gcc main.c -o main
./main
```

```text
=== B+ Tree ===
> o demo.db
Opened: demo.db
> i 5 v5
Inserted: 5
> i 3 v3
Inserted: 3
> i 8 v8
Inserted: 8
> f 8
Found: key=8, value=v8
> f 7
Not found: 7
> d 3
Deleted: 3
> p
[5 8]
```

| 명령 | 뜻 |
|---|---|
| `o <파일>` | 테이블 파일 열기 (없으면 새로 만듦) |
| `i <키> <값>` | 삽입 (같은 키가 있으면 실패) |
| `f <키>` | 검색 |
| `d <키>` | 삭제 |
| `p` | 트리를 층별로 출력 |
| `q` | 종료 |

키 1 ~ 100 을 넣으면 리프가 16개씩 나뉘고 루트에 구분 키가 올라간다. 파일을 닫았다 다시 열어도 그대로 찾는다.

```text
> p
[17 33 49 65 81]
[1 2 … 16] [17 18 … 32] [33 34 … 48] [49 50 … 64] [65 66 … 80] [81 82 … 100]
```

## API

```c
int   open_table(char *pathname);          // 0 = 성공
int   db_insert(int64_t key, char *value); // 0 = 성공, 중복 키면 실패
char* db_find(int64_t key);                // 없으면 NULL, 받은 쪽에서 free
int   db_delete(int64_t key);
```

## 페이지 구조

파일은 4,096바이트 페이지의 나열이고, 0번 페이지가 헤더다.

| 페이지 | 내용 |
|---|---|
| 헤더 (0번) | 빈 페이지 목록의 첫 번호, 루트 페이지 번호, 전체 페이지 수 |
| 빈 페이지 | 다음 빈 페이지 번호 (연결 리스트) |
| 리프 | 노드 헤더 128B + 레코드 31개 × 128B (키 8B + 값 120B) |
| 내부 | 노드 헤더 128B + 엔트리 248개 × 16B (키 8B + 자식 페이지 번호 8B) |

노드 헤더의 마지막 8바이트는 리프에서는 오른쪽 형제 페이지 번호, 내부 노드에서는 맨 왼쪽 자식 페이지 번호로 쓴다.

## 동작

```mermaid
flowchart LR
  I[db_insert] --> F[find_leaf]
  F --> A{자리가 있나}
  A -->|있음| L[리프에 넣기]
  A -->|없음| S[리프 분할] --> P[부모에 구분 키 넣기]
  P --> B{부모도 가득}
  B -->|예| IS[내부 노드 분할] --> P
  B -->|아니오| D[끝]
```

- **삽입**: 리프가 가득 차면 반으로 나누고 구분 키를 부모에 올린다. 부모도 가득 차면 위로 계속 나눈다. 루트가 나뉘면 새 루트를 만든다.
- **삭제**: 키 수가 최소 개수 아래로 내려가면 이웃 노드와 합칠 수 있을 때 병합(`coalesce`), 아니면 이웃에서 하나를 가져온다(`redistribute`).
- **페이지 관리**: 지운 페이지는 빈 페이지 목록에 넣어 두었다가 다음 할당 때 다시 쓴다.

## 파일

| 파일 | 내용 |
|---|---|
| `bpt.h` | 페이지 · 레코드 구조체, API 선언 |
| `bpt.c` | 페이지 입출력, 검색, 삽입(분할), 삭제(병합 · 재분배), 출력 |
| `main.c` | 명령어로 써 보는 프로그램 |
