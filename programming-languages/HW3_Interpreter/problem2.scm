

;  program   -> stmt_list
;   tmt_list -> stmt | stmt newline stmt_list
;  stmt      -> variable "=" expr
;  expr      -> term {(+ | -) term}
;  term      -> factor {(* | /) factor}
;  factor    -> number | variable | "(" expr ")"

;;; ===================== Tokenizer =====================
; 문자열을 토큰 리스트로 변환한다.
; 변수 이름, 대입 연산자(=), 줄바꿈("\n")을 인식한다.
; 예: (tokenize "x = 3") -> ("x" "=" "3")
(define (tokenize str)
  (let loop ((chars (string->list str)) (tokens '()))
    (cond
      ((null? chars) (reverse tokens))
      ; 줄바꿈은 statement 구분자 토큰으로 처리 (공백 체크보다 먼저)
      ((char=? (car chars) #\newline)
       (loop (cdr chars) (cons "\n" tokens)))
      ; 기타 공백은 무시
      ((char-whitespace? (car chars))
       (loop (cdr chars) tokens))
      ; 숫자: 연속된 digit 묶기
      ((char-numeric? (car chars))
       (let digit-loop ((cs chars) (num '()))
         (if (and (pair? cs) (char-numeric? (car cs)))
             (digit-loop (cdr cs) (cons (car cs) num))
             (loop cs (cons (list->string (reverse num)) tokens)))))
      ; 변수: 알파벳으로 시작, 알파벳과 숫자로 구성
      ((char-alphabetic? (car chars))
       (let id-loop ((cs chars) (id '()))
         (if (and (pair? cs)
                  (or (char-alphabetic? (car cs)) (char-numeric? (car cs))))
             (id-loop (cdr cs) (cons (car cs) id))
             (loop cs (cons (list->string (reverse id)) tokens)))))
      ;그 외(=, 연산자, 괄호)는 한 글자 토큰
      (else
       (loop (cdr chars) (cons (string (car chars)) tokens))))))

; ===================== Parser =====================

; 한 줄(다음 "\n" 또는 끝까지)의 토큰을 (한줄 . 나머지)로 분리
(define (split-line tokens)
  (let loop ((toks tokens) (line '()))
    (cond
      ((null? toks) (cons (reverse line) '()))
      ((string=? (car toks) "\n") (cons (reverse line) (cdr toks)))
      (else (loop (cdr toks) (cons (car toks) line))))))

;parse-program: 토큰 리스트 -> statement AST 리스트
(define (parse-program tokens)
  (let loop ((toks tokens) (stmts '()))
    (cond
      ((null? toks) (reverse stmts))
      ((string=? (car toks) "\n") (loop (cdr toks) stmts))   ; 빈 줄 건너뜀
      (else
       (let ((split (split-line toks)))
         (loop (cdr split) (cons (parse-stmt (car split)) stmts)))))))

; parse-stmt: 한 문장 토큰 -> (assign var expr)
; 예: (parse-stmt '("y" "=" "x" "*" "5"))
;     -> (assign "y" (mul (var "x") (num 5)))
(define (parse-stmt tokens)
  (let ((var (car tokens)))      ; 첫 토큰: 변수, 둘째 토큰: "="
    (list 'assign var (parse (cddr tokens)))))

; expr -> term {(+ | -) term}  (좌측 결합)
(define (parse-expr tokens)
  (let loop ((acc (parse-term tokens)))
    (let ((node (car acc)) (rest (cdr acc)))
      (if (and (pair? rest) (member (car rest) '("+" "-")))
          (let* ((op (car rest))
                 (right (parse-term (cdr rest)))
                 (new-node (list (if (string=? op "+") 'add 'sub)
                                 node (car right))))
            (loop (cons new-node (cdr right))))
          acc))))

;term -> factor {(* | /) factor}  (좌측 결합)
(define (parse-term tokens)
  (let loop ((acc (parse-factor tokens)))
    (let ((node (car acc)) (rest (cdr acc)))
      (if (and (pair? rest) (member (car rest) '("*" "/")))
          (let* ((op (car rest))
                 (right (parse-factor (cdr rest)))
                 (new-node (list (if (string=? op "*") 'mul 'div)
                                 node (car right))))
            (loop (cons new-node (cdr right))))
          acc))))

; factor -> number | variable | "(" expr ")"
(define (parse-factor tokens)
  (let ((tok (car tokens)))
    (cond
      ((string=? tok "(")
       (let* ((inner (parse-expr (cdr tokens)))
              (rest (cdr inner)))
         (cons (car inner) (cdr rest))))             ; ")" 소비
      ((char-numeric? (string-ref tok 0))
       (cons (list 'num (string->number tok)) (cdr tokens)))
      (else
       (cons (list 'var tok) (cdr tokens))))))        ; 변수 참조

;; expr 토큰 -> AST (남은 토큰 없이 AST만 반환)
(define (parse tokens)
  (car (parse-expr tokens)))

; ===================== Environment =====================
; 변수 이름과 값을 저장하는 assoc list: (("x" . 3) ("y" . 10))

; 변수 조회. 없으면 error.
(define (env-lookup env name)
  (let ((binding (assoc name env)))
    (if binding
        (cdr binding)
        (error "Undefined variable:" name))))

; 변수 갱신. 기존 binding은 제거 후 새 값으로 추가.
(define (env-update env name val)
  (cons (cons name val)
        (filter (lambda (b) (not (string=? (car b) name))) env)))

; ===================== Evaluator =====================

; expression AST를 environment 하에서 정수로 평가
(define (eval-expr ast env)
  (cond
    ((eq? (car ast) 'num) (cadr ast))
    ((eq? (car ast) 'var) (env-lookup env (cadr ast)))
    ((eq? (car ast) 'add) (+ (eval-expr (cadr ast) env) (eval-expr (caddr ast) env)))
    ((eq? (car ast) 'sub) (- (eval-expr (cadr ast) env) (eval-expr (caddr ast) env)))
    ((eq? (car ast) 'mul) (* (eval-expr (cadr ast) env) (eval-expr (caddr ast) env)))
    ((eq? (car ast) 'div) (quotient (eval-expr (cadr ast) env) (eval-expr (caddr ast) env)))))

;statement(assign) 실행 -> 갱신된 environment 반환
(define (exec-stmt stmt env)
  (let ((var (cadr stmt))
        (val (eval-expr (caddr stmt) env)))
    (env-update env var val)))

; 문장 리스트를 순차 실행하며 environment를 누적 갱신
(define (execute-program stmts env)
  (if (null? stmts)
      env
      (execute-program (cdr stmts) (exec-stmt (car stmts) env))))

; ===================== 최종 실행 =====================
(define (run-python-program program-string)
  (execute-program
   (parse-program
    (tokenize program-string))
   '()))

; ===================== Test =====================
(display (run-python-program "x = 3\ny = x * 5")) (newline)
; -> (("y" . 15) ("x" . 3))
(display (run-python-program "x = 10\ny = x + 2\nz = y * 3")) (newline)
