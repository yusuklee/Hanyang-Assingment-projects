module Main where

import Data.Char (isDigit, isSpace)

-- AST 정의: 산술 표현식을 트리로 표현
data Expr = Num Int
          | Add Expr Expr
          | Sub Expr Expr
          | Mul Expr Expr
          | Div Expr Expr
          deriving (Show)

-- ===================== Tokenizer =====================


tokenize :: String -> [String]
tokenize [] = []
tokenize (c:cs)
  | isSpace c = tokenize cs                            
  | isDigit c = let (num, rest) = span isDigit (c:cs)  
                in num : tokenize rest
  | otherwise = [c] : tokenize cs                      

-- ===================== Parser =====================


-- expr -> term {(+ | -) term}  (좌측 결합)
parseExpr :: [String] -> (Expr, [String])
parseExpr tokens = go (parseTerm tokens)
  where
    go (left, "+":rest) = go (let (r, rest') = parseTerm rest in (Add left r, rest'))
    go (left, "-":rest) = go (let (r, rest') = parseTerm rest in (Sub left r, rest'))
    go (left, rest)     = (left, rest)


parseTerm :: [String] -> (Expr, [String])
parseTerm tokens = go (parseFactor tokens)
  where
    go (left, "*":rest) = go (let (r, rest') = parseFactor rest in (Mul left r, rest'))
    go (left, "/":rest) = go (let (r, rest') = parseFactor rest in (Div left r, rest'))
    go (left, rest)     = (left, rest)

-- factor -> number | "(" expr ")"
parseFactor :: [String] -> (Expr, [String])
parseFactor ("(":rest) = let (e, rest') = parseExpr rest
                         in (e, drop 1 rest')          
parseFactor (tok:rest) = (Num (read tok), rest)
parseFactor []         = error "Unexpected end of input"

-- 최상위 parse: AST만 반환
parse :: [String] -> Expr
parse = fst . parseExpr

-- ===================== Evaluator =====================

evalAst :: Expr -> Int
evalAst (Num n)   = n
evalAst (Add a b) = evalAst a + evalAst b
evalAst (Sub a b) = evalAst a - evalAst b
evalAst (Mul a b) = evalAst a * evalAst b
evalAst (Div a b) = evalAst a `div` evalAst b         

-- ===================== 최종 실행 =====================
evalPythonExpr :: String -> Int
evalPythonExpr input = evalAst (parse (tokenize input))

main :: IO ()
main = do
  print (evalPythonExpr "3 + 2 * 5")     -- 13
  print (evalPythonExpr "3 + (2 * 5)")   -- 13
  print (evalPythonExpr "(10 - 4) * 2")  -- 12
  print (evalPythonExpr "20 / 4 + 1")    -- 6
  print (evalPythonExpr "7 - 2 * 3")     -- 1