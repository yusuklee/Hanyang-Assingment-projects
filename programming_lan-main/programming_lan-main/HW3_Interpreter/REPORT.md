# HW #3 분석 보고서
## Implementation of Interpreter Using Functional Languages

---

# Problem 1. Python-like 산술 표현식 인터프리터

## Q1. 인터프리터의 전체 구조

본 인터프리터는 문자열로 주어진 산술 표현식을 입력받아 정수 결과를 반환하며,
Tokenizer → Parser → Evaluator 세 단계를 순차적으로 거친다. 최종 함수는 세 단계를
단순히 합성한 것이다.

```
eval-python-expr = eval-ast ∘ parse ∘ tokenize
```

### (1) Tokenizer — 문자열을 토큰 리스트로

입력 문자열을 의미 단위(token)로 분리한다. 문자를 하나씩 순회하면서 공백은 버리고,
연속된 숫자는 하나의 토큰으로 묶으며, 연산자와 괄호는 한 글자 토큰으로 만든다.

```
"3 + 2 * 5"  →  ("3" "+" "2" "*" "5")
```

토큰 단위로 끊어 읽는 단계이며, 아직 의미나 우선순위는 고려하지 않는다.

### (2) Parser — 토큰 리스트를 AST로

토큰 리스트를 받아 연산자 우선순위와 결합 방향이 반영된 트리(AST)를 만든다.
재귀 하강(recursive descent) 방식으로 구현했으며, 문법의 3계층 구조가 그대로
우선순위를 결정한다.

```
expr   → term {(+ | -) term}      덧셈/뺄셈 (가장 바깥, 늦게 계산)
term   → factor {(* | /) factor}  곱셈/나눗셈 (안쪽, 먼저 계산)
factor → number | "(" expr ")"    숫자 또는 괄호 (가장 안쪽)
```

곱셈/나눗셈을 처리하는 term이 덧셈/뺄셈을 처리하는 expr보다 항상 한 계층 안쪽에
위치하므로, *와 /가 자동으로 +와 -보다 먼저 묶인다. 또한 각 계층에서 토큰을
왼쪽에서 오른쪽으로 누적하며 묶기 때문에 동일 우선순위 연산자는 좌측 결합된다.

각 parse 함수는 "(만들어진 AST, 아직 소비하지 않은 나머지 토큰)" 쌍을 반환한다.
이 쌍 전달 방식 덕분에 상태(가변 변수)를 사용하지 않고도 토큰 소비 위치를 함수형
스타일로 추적할 수 있다.

```
("3" "+" "2" "*" "5")  →  (add (num 3) (mul (num 2) (num 5)))
```

### (3) Evaluator — AST를 정수로 평가

AST를 재귀적으로 순회하며 계산한다. 노드의 종류(num, add, sub, mul, div)에 따라
분기하고, 연산 노드는 자식을 먼저 평가한 뒤 해당 연산을 적용한다. num 노드는 더
이상 자식이 없는 잎(leaf)이므로 재귀의 종료 조건이 된다. /는 정수 나눗셈으로
처리한다.

```
(add (num 3) (mul (num 2) (num 5)))  →  13
```

세 단계는 각각 "표현(representation)을 한 단계씩 변환"하는 역할을 한다.
문자열 → 토큰 리스트 → 트리 → 정수 순서로 추상화 수준이 점점 올라간다.

---

## Q2. "3 + 2 * 5"가 13으로 계산되는 과정

### 단계 1: Tokenize

문자를 순회하며 공백을 제거하고 토큰을 분리한다.

```
입력:   "3 + 2 * 5"
토큰:   ("3" "+" "2" "*" "5")
```

### 단계 2: Parse (AST 생성)

parse-expr가 호출되어 다음 순서로 진행된다.

1. parse-expr가 먼저 parse-term을 호출해 첫 term을 얻는다.
   parse-term은 parse-factor로 "3"을 읽어 (num 3)을 만든다. 다음 토큰이 "+"이고
   이는 * / 가 아니므로 term은 (num 3)에서 멈춘다.
2. parse-expr는 다음 토큰이 "+"임을 확인하고 오른쪽 term을 다시 파싱한다.
   parse-term이 "2"를 읽어 (num 2)를 얻은 뒤, 다음 토큰 "*"를 확인하고
   "5"를 읽어 (mul (num 2) (num 5))로 묶는다.
3. parse-expr는 왼쪽 (num 3)과 오른쪽 (mul (num 2) (num 5))를 add로 결합한다.

생성된 AST:

```
(add (num 3) (mul (num 2) (num 5)))

        add
       /   \
   (num 3)  mul
           /   \
      (num 2) (num 5)
```

곱셈이 트리에서 한 단계 더 깊은 곳(자식)에 위치하므로, 평가 시 자연히 먼저
계산된다. 즉 트리의 모양 자체가 연산 순서를 담고 있다.

### 단계 3: Evaluate

트리를 아래에서 위로 재귀적으로 계산한다.

```
eval-ast (add (num 3) (mul (num 2) (num 5)))
 = eval-ast(num 3)  +  eval-ast(mul (num 2) (num 5))
 = 3                +  ( eval-ast(num 2) * eval-ast(num 5) )
 = 3                +  ( 2 * 5 )
 = 3                +  10
 = 13
```

최종 결과는 13이다. 만약 우선순위 없이 왼쪽부터 계산했다면 (3+2)*5 = 25가
나왔겠지만, Parser가 만든 트리 구조 덕분에 곱셈이 먼저 계산되어 올바른 결과 13을
얻는다.

---

## Q3. Scheme과 Haskell 구현 비교

두 구현은 동일한 알고리즘(재귀 하강 파싱 + 재귀 평가)을 따르지만, 언어 패러다임
차이로 AST 표현과 분기 방식이 다르다.

### (1) AST의 표현 방식

- Scheme: AST를 태그가 붙은 리스트로 표현한다. 예: `(add (num 3) (num 5))`.
  별도의 타입 선언 없이 심볼('add, 'num)을 첫 원소로 두어 노드 종류를 구분한다.
  유연하지만 타입 검사가 없어 잘못된 구조를 컴파일 시점에 잡지 못한다.

- Haskell: 대수적 자료형(ADT)으로 AST를 명시적으로 선언한다.

```haskell
data Expr = Num Int | Add Expr Expr | Sub Expr Expr
          | Mul Expr Expr | Div Expr Expr
```

  각 노드의 종류와 인자 타입이 컴파일 시점에 고정되므로, 구조가 어긋나면 컴파일
  에러로 즉시 잡힌다.

### (2) 분기 방식: 조건 분기 vs 패턴 매칭

- Scheme: cond와 eq?로 노드의 태그를 직접 검사하고 car/cadr/caddr로 자식을
  꺼낸다. 분기 조건과 데이터 추출이 분리되어 있다.

```scheme
(define (eval-ast ast)
  (cond
    ((eq? (car ast) 'num) (cadr ast))
    ((eq? (car ast) 'add) (+ (eval-ast (cadr ast)) (eval-ast (caddr ast))))
    ...))
```

- Haskell: 패턴 매칭으로 노드 종류 구분과 자식 추출을 동시에 수행한다.
  `Add a b` 한 줄로 "이것이 Add 노드이며 자식은 a, b"임을 모두 표현한다.

```haskell
evalAst (Num n)   = n
evalAst (Add a b) = evalAst a + evalAst b
...
```

  코드가 더 간결하고, 처리하지 않은 노드가 있으면 컴파일러가 경고로 알려준다.

### (3) 재귀 호출 방식

- Parser의 반복(좌측 결합) 처리에서 Scheme은 명시적 named let 루프
  (`let loop ... (loop ...)`)로 토큰을 누적한다.
- Haskell은 where 절의 보조 함수 go가 패턴 매칭으로 다음 연산자를 확인하며
  꼬리 재귀로 누적한다. `go (left, "+":rest) = ...` 처럼 남은 토큰의 첫 원소를
  패턴으로 바로 분해한다.
- Evaluator의 재귀는 두 언어 모두 자식을 먼저 평가한 뒤 연산을 적용하는 구조로
  동일하나, Haskell은 함수 정의 자체가 여러 패턴 줄로 나뉘어 종료 조건(Num)과
  재귀 조건(연산 노드)이 시각적으로 분리된다.

요약하면 Scheme은 "데이터를 리스트로 자유롭게 다루고 cond로 분기"하는 반면,
Haskell은 "타입으로 구조를 고정하고 패턴 매칭으로 분기"한다. Haskell 쪽이
타입 안정성과 간결함에서 유리하고, Scheme 쪽이 표현의 유연성에서 자유롭다.

---
---

# Problem 2. 변수와 대입문을 지원하는 인터프리터

## Q1. Problem 1과 Problem 2의 구조적 차이

### Expression evaluation vs Statement execution

Problem 1은 표현식(expression)을 평가하여 하나의 정수 값을 만든다. 입력에 대해
항상 같은 값을 내며, 외부 상태를 읽거나 바꾸지 않는다(순수 계산).

```
eval-ast : AST → Int          (값을 반환)
```

Problem 2는 여기에 문장(statement) 실행이라는 개념이 추가된다. 대입문
`x = 3`은 값을 만드는 것이 목적이 아니라, environment(변수 저장소)를 갱신하는
것이 목적이다. 즉 부수 효과(상태 변경)를 표현한다.

```
exec-stmt : (Stmt, Env) → Env   (값이 아니라 갱신된 환경을 반환)
```

### 구조적 차이 정리

1. 평가 함수의 입출력이 달라진다.
   - Problem 1의 eval-ast는 인자가 AST 하나이고 Int를 반환한다.
   - Problem 2의 eval-expr는 AST와 Env를 함께 받는다. 변수 값을 environment에서
     찾아야 하기 때문이다: `eval-expr : (AST, Env) → Int`.

2. 두 종류의 노드가 생긴다.
   - 표현식 노드: num, var, add, sub, mul, div → 값으로 평가된다.
   - 문장 노드: assign → 환경을 갱신한다.
   factor 문법에 variable이 추가되어 (var "x") 노드가 새로 생겼고, stmt 문법이
   추가되어 (assign "x" expr) 노드가 생겼다.

3. 프로그램이 여러 줄(문장의 나열)이 된다.
   - Problem 1은 표현식 하나를 평가하면 끝이다.
   - Problem 2는 문장들을 순서대로 실행하면서 environment를 계속 누적·전달한다.
     앞 문장이 만든 environment를 다음 문장이 입력으로 받는 fold 구조다.

```
execute-program: 문장들을 차례로 실행하며 Env를 누적
   Env0=∅ → (stmt1) → Env1 → (stmt2) → Env2 → ... → 최종 Env
```

핵심 차이는 "값을 계산하느냐(expression)" 대 "상태를 바꾸느냐(statement)"이며,
이를 위해 environment라는 추가 입출력이 모든 평가 함수에 끼어든다.

---

## Q2. Environment의 역할과 변화 과정

### Environment의 역할

Environment는 변수 이름과 그 값의 대응 관계를 저장하는 자료구조이다. 본 구현에서는
(이름 . 값) 쌍의 연관 리스트(assoc list)로 표현했다.

```
(("x" . 3) ("y" . 15))
```

두 가지 핵심 연산을 제공한다.

- 조회(lookup): 표현식에서 변수가 나오면 environment에서 값을 찾아 사용한다.
  정의되지 않은 변수를 조회하면 error를 발생시킨다.
- 갱신(update): 대입문을 실행하면 해당 변수의 binding을 새 값으로 갱신한다.
  이미 있는 변수면 기존 값을 교체하고, 없으면 새로 추가한다.

함수형 언어이므로 environment를 제자리에서 수정하지 않고, 갱신된 새 environment를
만들어 반환한다. 이 새 environment가 다음 문장으로 전달된다.

### 변화 과정: x = 3, y = x * 5

초기 environment는 비어 있다.

```
Env0 = ()
```

문장 1: `x = 3`

1. 우변 expr `3`을 Env0 하에서 평가 → 3 (변수 참조 없음).
2. environment에 ("x" . 3)을 추가.

```
Env1 = (("x" . 3))
```

문장 2: `y = x * 5`

1. 우변 expr `x * 5`를 Env1 하에서 평가한다.
   - 변수 x를 조회 → Env1에서 ("x" . 3)을 찾아 3.
   - 3 * 5 = 15.
2. environment에 ("y" . 15)를 추가.

```
Env2 = (("y" . 15) ("x" . 3))
```

최종 environment는 (("y" . 15) ("x" . 3))이다. binding의 나열 순서는 구현 방식
(새 binding을 앞에 추가)에 따라 달라질 수 있으나, x→3, y→15라는 대응 관계가
올바르면 정답으로 인정된다. 이 과정에서 environment가 "문장 사이를 흐르며 점점
채워지는" 모습을 볼 수 있다.

---

## Q3. Scheme과 Haskell 구현 비교

### (1) Environment의 표현

- Scheme: (이름 . 값) 점쌍(dotted pair)의 리스트로 표현한다.
  예: `(("x" . 3) ("y" . 15))`. cons로 쌍을 만들고 assoc로 조회한다.

- Haskell: (String, Int) 튜플의 리스트로 표현하고, 타입 별칭으로 명시한다.

```haskell
type Env = [(String, Int)]
```

  표준 함수 lookup이 Maybe Int를 반환하므로, 변수 존재 여부가 타입에 드러난다.

### (2) Variable lookup 방식

- Scheme: assoc로 binding을 찾고, 못 찾으면(#f) error를 호출한다. 성공/실패를
  if로 분기한다.

```scheme
(define (env-lookup env name)
  (let ((binding (assoc name env)))
    (if binding (cdr binding) (error "Undefined variable:" name))))
```

- Haskell: lookup의 결과 Maybe를 case 패턴 매칭으로 처리한다. Just/Nothing 두
  경우를 명시적으로 다루므로, "없을 수 있음"을 컴파일러가 강제로 처리하게 한다.

```haskell
lookupVar env name = case lookup name env of
  Just v  -> v
  Nothing -> error ("Undefined variable: " ++ name)
```

  Scheme의 #f 검사가 런타임 관례라면, Haskell의 Maybe는 타입 수준의 안전장치다.

### (3) Recursive execution (문장 순차 실행)

두 언어 모두 문장 리스트를 재귀로 순회하며 environment를 누적 전달한다. 이는
본질적으로 fold(왼쪽 접기) 패턴이다.

- Scheme: 빈 리스트면 현재 env 반환, 아니면 첫 문장을 실행한 결과 env로 나머지를
  재귀 호출한다.

```scheme
(define (execute-program stmts env)
  (if (null? stmts)
      env
      (execute-program (cdr stmts) (exec-stmt (car stmts) env))))
```

- Haskell: 패턴 매칭으로 빈 리스트([])와 비어있지 않은 리스트(s:ss)를 구분한다.

```haskell
executeProgram []     env = env
executeProgram (s:ss) env = executeProgram ss (execStmt s env)
```

  종료 조건과 재귀 조건이 두 개의 패턴 줄로 자연스럽게 분리된다.

### 종합

환경 갱신(env-update / updateEnv) 역시 두 언어 모두 기존 binding을 제거한 뒤 새
binding을 앞에 붙이는 동일한 전략을 쓴다. 차이는 패러다임에서 온다. Scheme은
리스트 조작과 if/cond 분기로 모든 것을 표현하는 반면, Haskell은 타입(Env, Maybe)과
패턴 매칭으로 구조와 예외 상황을 명시적으로 드러낸다. 결과적으로 Haskell 구현은
"정의되지 않은 변수" 같은 예외 경로를 타입 차원에서 다루도록 유도하고, Scheme
구현은 더 적은 형식적 제약 안에서 간결하게 같은 동작을 구현한다.
