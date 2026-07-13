-- HW #3 - Problem 2: 변수와 대입문을 지원하는 인터프리터 (Haskell)
-- 문법:
--   program   -> stmt_list
--   stmt_list -> stmt | stmt newline stmt_list
--   stmt      -> variable "=" expr
--   expr      -> term {(+ | -) term}
--   term      -> factor {(* | /) factor}
--   factor    -> number | variable | "(" expr ")"

module Main where

import Data.Char (isDigit, isSpace, isAlpha, isAlphaNum)

-- 표현식 AST
data Expr = Num Int
          | Var String
          | Add Expr Expr
          | Sub Expr Expr
          | Mul Expr Expr
          | Div Expr Expr
          deriving (Show)

-- 문장 AST: 대입문
data Stmt = Assign String Expr deriving (Show)

-- Environment: 변수 이름 -> 값
type Env = [(String, Int)]

-- ===================== Tokenizer =====================
-- 변수 이름, 대입 연산자(=), 줄바꿈("\n")을 인식한다.
-- 예: tokenize "x = 3" -> ["x","=","3"]
tokenize :: String -> [String]
tokenize [] = []
tokenize (c:cs)
  | c == '\n'   = "\n" : tokenize cs                          -- 줄바꿈 = 문장 구분자
  | isSpace c   = tokenize cs                                 -- 기타 공백 무시
  | isDigit c   = let (num, rest) = span isDigit (c:cs)       -- 숫자 묶기
                  in num : tokenize rest
  | isAlpha c   = let (ident, rest) = span isAlphaNum (c:cs)  -- 변수 묶기
                  in ident : tokenize rest
  | otherwise   = [c] : tokenize cs                           -- =, 연산자, 괄호

-- ===================== Parser =====================

-- parse-program: 토큰 리스트 -> 문장 리스트
parseProgram :: [String] -> [Stmt]
parseProgram []          = []
parseProgram ("\n":rest) = parseProgram rest                 -- 빈 줄 건너뜀
parseProgram tokens =
  let (line, rest) = break (== "\n") tokens                  -- 한 줄 분리
  in parseStmt line : parseProgram (drop 1 rest)

-- parse-stmt: 한 문장 토큰 -> Assign
-- 예: parseStmt ["y","=","x","*","5"] -> Assign "y" (Mul (Var "x") (Num 5))
parseStmt :: [String] -> Stmt
parseStmt (var:"=":rest) = Assign var (parseExprTop rest)
parseStmt _              = error "Invalid statement"

-- expr 토큰 -> AST (AST만 반환)
parseExprTop :: [String] -> Expr
parseExprTop = fst . parseExpr

-- expr -> term {(+ | -) term}  (좌측 결합)
parseExpr :: [String] -> (Expr, [String])
parseExpr tokens = go (parseTerm tokens)
  where
    go (left, "+":rest) = go (let (r, rest') = parseTerm rest in (Add left r, rest'))
    go (left, "-":rest) = go (let (r, rest') = parseTerm rest in (Sub left r, rest'))
    go (left, rest)     = (left, rest)

-- term -> factor {(* | /) factor}  (좌측 결합)
parseTerm :: [String] -> (Expr, [String])
parseTerm tokens = go (parseFactor tokens)
  where
    go (left, "*":rest) = go (let (r, rest') = parseFactor rest in (Mul left r, rest'))
    go (left, "/":rest) = go (let (r, rest') = parseFactor rest in (Div left r, rest'))
    go (left, rest)     = (left, rest)

-- factor -> number | variable | "(" expr ")"
parseFactor :: [String] -> (Expr, [String])
parseFactor ("(":rest) = let (e, rest') = parseExpr rest
                         in (e, drop 1 rest')                -- ")" 소비
parseFactor (tok:rest)
  | all isDigit tok = (Num (read tok), rest)
  | otherwise       = (Var tok, rest)                       -- 변수 참조
parseFactor []      = error "Unexpected end of input"

-- ===================== Environment =====================

-- 변수 조회. 없으면 error.
lookupVar :: Env -> String -> Int
lookupVar env name = case lookup name env of
  Just v  -> v
  Nothing -> error ("Undefined variable: " ++ name)

-- 변수 갱신. 기존 binding 제거 후 새 값 추가.
updateEnv :: Env -> String -> Int -> Env
updateEnv env name val = (name, val) : filter ((/= name) . fst) env

-- ===================== Evaluator =====================

-- expression AST를 environment 하에서 정수로 평가
evalExpr :: Expr -> Env -> Int
evalExpr (Num n)   _   = n
evalExpr (Var x)   env = lookupVar env x
evalExpr (Add a b) env = evalExpr a env + evalExpr b env
evalExpr (Sub a b) env = evalExpr a env - evalExpr b env
evalExpr (Mul a b) env = evalExpr a env * evalExpr b env
evalExpr (Div a b) env = evalExpr a env `div` evalExpr b env

-- 대입문 실행 -> 갱신된 environment 반환
execStmt :: Stmt -> Env -> Env
execStmt (Assign var e) env = updateEnv env var (evalExpr e env)

-- 문장 리스트를 순차 실행하며 environment 누적 갱신
executeProgram :: [Stmt] -> Env -> Env
executeProgram []     env = env
executeProgram (s:ss) env = executeProgram ss (execStmt s env)

-- ===================== 최종 실행 =====================
runPythonProgram :: String -> Env
runPythonProgram input = executeProgram (parseProgram (tokenize input)) []

main :: IO ()
main = do
  print (runPythonProgram "x = 3\ny = x * 5")
  -- [("y",15),("x",3)]
  print (runPythonProgram "x = 10\ny = x + 2\nz = y * 3")
  -- [("z",36),("y",12),("x",10)]
