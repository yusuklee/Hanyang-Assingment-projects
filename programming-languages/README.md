<h1 align="center">Programming Languages</h1>

<h4 align="center">산술 표현식을 읽고 계산하는 인터프리터와 구문 분석기. 같은 문제를 Scheme · Haskell · Python 으로</h4>

<p align="center">
<img alt="Scheme" src="https://img.shields.io/badge/Scheme-interpreter-9F1D20">
<img alt="Haskell" src="https://img.shields.io/badge/Haskell-interpreter-5D4F85">
<img alt="Python" src="https://img.shields.io/badge/Python-parsers-3776AB">
</p>

| 폴더 | 내용 |
|---|---|
| [HW3_Interpreter](HW3_Interpreter) | 내장 `eval` 과 파서 라이브러리 없이 만든 인터프리터 (Scheme · Haskell) |
| [parsers](parsers) | 재귀 하강 구문 분석기, LR 구문 분석기 (Python) |

## HW3_Interpreter

문자열 → 토큰 → AST → 값의 세 단계로 나눠 두 언어로 각각 구현했다.

```mermaid
flowchart LR
  S["&quot;3 + 2 * 5&quot;"] -->|Tokenizer| T["3  +  2  *  5"]
  T -->|Parser| A["add(num 3, mul(num 2, num 5))"]
  A -->|Evaluator| V[13]
```

**문제 1. 산술 표현식** (`problem1.scm` · `problem1.hs`)

```text
expr   → term {(+ | -) term}
term   → factor {(* | /) factor}
factor → number | "(" expr ")"
```

| 입력 | 결과 |
|---|---|
| `3 + 2 * 5` | 13 |
| `(10 - 4) * 2` | 12 |
| `20 / 4 + 1` | 6 |
| `7 - 2 * 3` | 1 |

**문제 2. 변수와 대입문** (`problem2.scm` · `problem2.hs`)

여러 줄 프로그램을 차례로 실행하면서 변수 표(environment)를 갱신한다.

```text
x = 3
y = x * 5        →  환경: x = 3, y = 15
```

두 언어의 차이(AST 표현, 조건 분기와 패턴 매칭, 환경 표현)는 [보고서](HW3_Interpreter/REPORT.md)에 정리했다. 과제 조건은 [REQUIREMENTS.md](HW3_Interpreter/REQUIREMENTS.md).

## parsers

**재귀 하강 구문 분석기** ([recursive_descent.py](parsers/recursive_descent.py)). 좌재귀를 없앤 문법의 비단말마다 함수를 하나씩 두고, 들어가고 나올 때마다 남은 입력을 찍는다.

```text
E  → T E'
E' → + T E' | - T E' | ε
T  → F T'
T' → * F T' | / F T' | ε
F  → ( E ) | num
```

```bash
python parsers/recursive_descent.py
```

```text
(00) enter E                             | remaining input: num(100) - num(12) / num(12) $
(01) enter T                             | remaining input: num(100) - num(12) / num(12) $
(02) enter F                             | remaining input: num(100) - num(12) / num(12) $
(03) match num -> 100                    | remaining input: - num(12) / num(12) $
…
Result: 99
```

**LR 구문 분석기** ([lr_parser.py](parsers/lr_parser.py)). 어휘 분석기와, 파싱 표를 보고 shift · reduce 하며 값을 계산하는 분석기.
