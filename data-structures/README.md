<h1 align="center">Data Structures in C</h1>

<h4 align="center">자료구조 수업에서 직접 짠 구현 27개. 파일 하나가 실행 파일 하나</h4>

<p align="center">
<img alt="C" src="https://img.shields.io/badge/C-language-00599C">
<img alt="Files" src="https://img.shields.io/badge/files-27-555555">
</p>

```bash
gcc Tree/BinarySearchTree.c -o bst && ./bst
```

## 목록

**연결 리스트** — [LinkedList](LinkedList)

| 파일 | 내용 |
|---|---|
| `linked_list_full.c` | 단일 연결 리스트 (삽입 · 삭제 · 탐색 · 출력) |
| `doubly_linked_list.c` | 이중 연결 리스트 (뒤에 붙이기, 앞 · 뒤 방향 출력) |
| `doubly_linked_list_insert_delete.c` | 스택 기본 연산 (push · pop) |
| `struct_student.c` | 구조체 배열로 학생 입력 · 검색 · 점수순 정렬 |

**스택과 큐** — [Stack_and_queue](Stack_and_queue)

| 파일 | 내용 |
|---|---|
| `stack_array.c` · `stack_link.c` | 배열 스택, 연결 스택 |
| `linearqueue.c` · `Circularqueue.c` | 선형 큐, 원형 큐 |
| `infix_to_postfix.c` | 스택으로 중위식을 후위식으로 변환 |

**트리와 그래프** — [Tree](Tree)

| 파일 | 내용 |
|---|---|
| `BinarySearchTree.c` · `BSTWithArray.c` | 이진 탐색 트리 (연결, 배열) |
| `ThreadBinaryTree.c` | 스레드 이진 트리와 중위 순회 |
| `MInHeap.c` | 최소 힙 |
| `adj_list.c` · `BFS.c` | 인접 리스트 그래프, 너비 우선 탐색 |

**리스트 응용** — [Using_list](Using_list)

| 파일 | 내용 |
|---|---|
| `SkipList.c` | 스킵 리스트 (무작위 레벨, 삽입 · 삭제 · 탐색) |
| `polynode.c` | 연결 리스트로 다항식 덧셈 |
| `sparse_matrices.c` | 연결 리스트로 희소 행렬 읽기 · 쓰기 · 지우기 |

**정렬과 탐색** — [sort](sort) · [search](search)

| 파일 | 내용 |
|---|---|
| `bubblesort.c` · `selectionsort.c` · `inesertionsort.c` | 버블 · 선택 · 삽입 정렬 |
| `mergesort.c` · `quicksort.c` | 병합 · 퀵 정렬 |
| `linearsearch.c` | 선형 탐색 |
| `Iterative_binary_search.c` · `RecursiveBinarySearch.c` | 이진 탐색 (반복, 재귀) |
| `SortingAndSearching.c` | 삽입 정렬 뒤 이진 탐색 |
