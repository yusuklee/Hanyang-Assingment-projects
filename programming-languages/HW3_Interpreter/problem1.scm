

; expr   -> term {(+ | -) term}
; term   -> factor {(* | /) factor}
;factor -> number | "(" expr ")"


;문자열을 토큰 리스트로 변환한다.
;  (tokenize "3 + (2 * 5)") -> ("3" "+" "(" "2" "*" "5" ")")
(define (tokenize str)
  (let loop ((chars (string->list str)) (tokens '()))
    (cond
      ((null? chars) (reverse tokens))
      ;; 공백은 무시
      ((char-whitespace? (car chars))
       (loop (cdr chars) tokens))
      ;; 숫자: 연속된 digit 들을 하나의 토큰으로 묶는다
      ((char-numeric? (car chars))
       (let digit-loop ((cs chars) (num '()))
         (if (and (pair? cs) (char-numeric? (car cs)))
             (digit-loop (cdr cs) (cons (car cs) num))
             (loop cs (cons (list->string (reverse num)) tokens)))))
      ;; 그 외(연산자, 괄호)는 한 글자 토큰
      (else
       (loop (cdr chars) (cons (string (car chars)) tokens))))))

; ===================== Parser =====================
; 재귀 하강 파서. 각 parse 함수는 (AST . 남은토큰) 쌍을 반환한다.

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

; term -> factor {(* | /) factor}  (좌측 결합)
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

; factor -> number | "(" expr ")"
(define (parse-factor tokens)
  (let ((tok (car tokens)))
    (cond
      ((string=? tok "(")
       (let* ((inner (parse-expr (cdr tokens)))   ; 괄호 안 expr 파싱
              (rest (cdr inner)))                 ; rest 첫 토큰은 ")"
         (cons (car inner) (cdr rest))))          ; ")" 소비
      (else
       (cons (list 'num (string->number tok)) (cdr tokens))))))

; 최상위 parse: AST만 반환한다.
; 예: (parse '("3" "+" "(" "2" "*" "5" ")"))
;     -> (add (num 3) (mul (num 2) (num 5)))
(define (parse tokens)
  (car (parse-expr tokens)))

; ===================== Evaluator =====================
; AST를 재귀적으로 평가하여 정수를 반환한다.
(define (eval-ast ast)
  (cond
    ((eq? (car ast) 'num) (cadr ast))
    ((eq? (car ast) 'add) (+ (eval-ast (cadr ast)) (eval-ast (caddr ast))))
    ((eq? (car ast) 'sub) (- (eval-ast (cadr ast)) (eval-ast (caddr ast))))
    ((eq? (car ast) 'mul) (* (eval-ast (cadr ast)) (eval-ast (caddr ast))))
    ((eq? (car ast) 'div) (quotient (eval-ast (cadr ast)) (eval-ast (caddr ast))))))

; ===================== 최종 실행 =====================
(define (eval-python-expr expr-string)
  (eval-ast (parse (tokenize expr-string))))

; ===================== Test =====================
(display (eval-python-expr "3 + 2 * 5"))   (newline)  ; 13
(display (eval-python-expr "3 + (2 * 5)"))  (newline)  ; 13
(display (eval-python-expr "(10 - 4) * 2")) (newline)  ; 12
(display (eval-python-expr "20 / 4 + 1"))   (newline)  ; 6
(display (eval-python-expr "7 - 2 * 3"))    (newline)  ; 1