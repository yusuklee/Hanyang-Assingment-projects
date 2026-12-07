# HW #3 요구사항 정리 — Implementation of Interpreter Using Functional Languages

## 공통 사항

- **사용 언어**: Scheme, Haskell **두 언어 모두**로 각각 구현
- **금지**: 내장 `eval` 함수, 외부 parser 라이브러리 사용 금지
- **숫자**: 정수만 처리 (`/`는 정수 나눗셈)
- **결합 방향**: 같은 우선순위 연산자는 좌측 결합 (왼쪽 → 오른쪽)
- **우선순위**: Python과 동일 — `*`, `/`가 `+`, `-`보다 먼저
- **스타일**: 각 언어의 idiomatic 방식 준수 (Haskell은 camelCase 관례)
- **주석**: 코드에 설명 주석 필수
- **테스트**: 여러 입력에 대해 테스트 및 분석 필요
- 실험 환경 자유 (예: OneCompiler https://onecompiler.com 사용 가능)

### 제출
- **마감**: 6월 16일(화) 23:59
- **형식**: 코드 + 분석 보고서
- **분량**: 보고서 6페이지 이내, 각 문제당 3페이지 이내

---

## 문제 1 — Python-like 산술 표현식 인터프리터

### 목표
문자열로 주어진 정수 산술 표현식을 입력받아 해석하고 계산 결과(정수)를 반환.

### 지원 문법
```
expr   → term {(+ | -) term}
term   → factor {(* | /) factor}
factor → number | "(" expr ")"
```

### 구현 단계 (3단계)

1. **Tokenizer**: 문자열 → 토큰 리스트
   - 예: `(tokenize "3 + (2 * 5)")` → `'("3" "+" "(" "2" "*" "5" ")")`

2. **Parser**: 토큰 리스트 → AST
   - 예: `(parse '("3" "+" "(" "2" "*" "5" ")"))` → `'(add (num 3) (mul (num 2) (num 5)))`

3. **Evaluator**: AST를 재귀적으로 평가 → 정수
   - 예: `(eval-ast '(add (num 3) (mul (num 2) (num 5))))` → `13`

4. **최종 실행**: Tokenizer → Parser → Evaluator 순차 적용
   - Scheme: `(define (eval-python-expr s) (eval-ast (parse (tokenize s))))`
   - Haskell: `evalPythonExpr :: String -> Int` / `evalPythonExpr input = evalAst (parse (tokenize input))`

### 동작 예시
| 입력 | 결과 |
|------|------|
| `"3 + 2 * 5"` | 13 |
| `"3 + (2 * 5)"` | 13 |
| `"(10 - 4) * 2"` | 12 |
| `"20 / 4 + 1"` | 6 |
| `"7 - 2 * 3"` | 1 |

### AST 표현
`3 + 2 * 5` →
```
      add
     /   \
  num3    mul
         /   \
      num2   num5
```
Scheme: `'(add (num 3) (mul (num 2) (num 5)))`

### 분석 보고서 질문
- **Q1.** interpreter 전체 구조 설명 (Tokenizer/Parser/Evaluator 역할)
- **Q2.** `"3 + 2 * 5"` → 13 계산 과정을 token list, AST, evaluation 단계별로 제시
- **Q3.** Scheme vs Haskell 비교 — 재귀 호출, 패턴 매칭/조건 분기 방식 차이

---

## 문제 2 — 변수와 대입문을 지원하는 인터프리터

### 목표
문제 1을 확장하여 **변수(variable)**와 **대입문(assignment)**을 지원.
여러 줄 프로그램 문자열을 입력받아 각 문장을 순차 실행하고 environment를 갱신.

### 지원 문법
```
program   → stmt_list
stmt_list → stmt | stmt newline stmt_list
stmt      → variable "=" expr
expr      → term {("+" | "-") term}
term      → factor {("*" | "/") factor}
factor    → number | variable | "(" expr ")"
```
(newline = 줄바꿈 기호)

### 구현 단계

1. **Tokenizer**: 변수 이름, 대입 연산자(`=`), newline(문장 구분자) 인식
   - 예: `(tokenize "x = 3")` → `'("x" "=" "3")`

2. **Parser**: 토큰 → AST
   - 예: `(parse-stmt '("y" "=" "x" "*" "5"))` → `'(assign "y" (mul (var "x") (num 5)))`

3. **Environment**: 변수 이름–값 저장 자료구조
   - Scheme: `'(("x" . 3) ("y" . 10))`
   - Haskell: `[("x", 3), ("y", 10)]`
   - 대입 실행 시 environment 갱신, 기존 변수 재대입 시 값 갱신
   - binding 순서는 구현에 따라 달라도 됨 (대응 관계만 맞으면 정답)

4. **Evaluator**: expression AST는 정수로 평가, assignment는 environment 갱신
   - 예: `x = 3` / `y = x * 5` → 최종 env `'(("y" . 15) ("x" . 3))`

5. **최종 평가**: Tokenizer → Parser → Evaluator 순차 적용
   - Scheme: `(define (run-python-program s) (execute-program (parse-program (tokenize s)) '()))`
   - Haskell: `runPythonProgram :: String -> Env` / `runPythonProgram input = executeProgram (parseProgram (tokenize input)) []`

### 동작 예시
```
"x = 3
 y = x * 5"          → '(("y" . 15) ("x" . 3))

"x = 10
 y = x + 2
 z = y * 3"          → '(("z" . 36) ("y" . 12) ("x" . 10))
```

### 추가 요구사항 (문제 1 외)
- 변수 이름은 알파벳으로 시작, 알파벳·숫자로 구성
- assignment 실행 시 environment 갱신
- **정의되지 않은 변수 사용 시 error 발생**
- 각 statement는 한 줄에 하나씩

### 분석 보고서 질문
- **Q1.** 문제 1(expression interpreter) vs 문제 2(statement interpreter) 구조적 차이 — expression evaluation과 statement execution의 차이
- **Q2.** Environment의 역할 설명 + `x = 3`, `y = x * 5` 실행 시 environment 변화 단계별 제시
- **Q3.** Scheme vs Haskell 비교 — environment 표현, recursive execution, variable lookup 방식 차이
