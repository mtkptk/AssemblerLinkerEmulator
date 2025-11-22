%{
  #include <stdio.h>
  #include <iostream>
  #include <memory>

  #include "../../inc/Assembler.hpp"

  using namespace std;

  extern int yylex();
  extern int yyparse();
  
  //extern void yyabort();

  extern char* yytext;
  
  extern FILE *yyin;
  extern int lineNumber;
  extern unique_ptr<Assembler> as;

  void yyerror(const char *s);

%}

%output  "./bison/parser.cpp"
%defines "./bison/parser.hpp"

%union{
  int  ival;
  char *sval;
}

%token <ival> LITERAL GPRX CSRX
%token <sval> SYMBOL

%token GLOBAL EXTERN SECTION WORD SKIP END
%token HALT INT IRET CALL RET JMP BEQ BNE BGT 
%token PUSH POP XCHG ADD SUB MUL DIV NOT AND OR XOR
%token SHL SHR LD ST CSRRD CSRWR
%token EOL

%define parse.error verbose

%start prog;

%%

prog: statement_list;

statement_list: statement_list statement | statement;

statement:  directive |
            instruction EOL |
            label EOL |
            label directive |
            label instruction |
            EOL;

label: SYMBOL ':' {as->ADD_LABEL($1);};

directive:  GLOBAL symbol_list EOL {
              as->GLOBAL_DIRECTIVE();
              as->flushParsedSymbols();
            }
            | EXTERN symbol_list EOL {
              as->EXTERN_DIRECTIVE();
              as->flushParsedSymbols();
            }
            | SECTION SYMBOL EOL {
              as->SECTION_DIRECTIVE($2);
            }
            | WORD symbol_or_literal_list EOL{
              as->WORD_DIRECTIVE();
              as->flushParsedSymbols();
              as->flushParsedLiterals();
            }
            | SKIP LITERAL EOL {
              as->SKIP_DIRECTIVE($2);
            }
            | END EOL{
              as->END_DIRECTIVE();
              YYACCEPT;
            };

symbol_list: SYMBOL {
                as->parseSymbol($1);
              }
            | symbol_list ',' SYMBOL {
                as->parseSymbol($3);
              };

symbol_or_literal_list: SYMBOL {
                as->parseSymbol($1);
              }
            | symbol_or_literal_list ',' SYMBOL {
                as->parseSymbol($3);
              }
            | LITERAL {
                as->parseLiteral($1);
              }
            | symbol_or_literal_list ',' LITERAL {
                as->parseLiteral($3);
              };




instruction: HALT {
              as->HALT_INSTRUCTION();
            }
            | INT {
              as->INT_INSTRUCTION();
            }
            | IRET {
              as->IRET_INSTRUCTION();
            }
            | CALL LITERAL {
              as->CALL_LITERAL_INSTRUCTION($2);
            }
            | CALL SYMBOL {
              as->CALL_SYMBOL_INSTRUCTION($2);
            }
            | RET {
              as->RET_INSTRUCTION();
            }
            | JMP LITERAL{
              as->JMP_LITERAL_INSTRUCTION($2);
            }
            | JMP SYMBOL {
              as->JMP_SYMBOL_INSTRUCTION($2);
            }
            | BEQ GPRX ',' GPRX ',' LITERAL {
              as->BEQ_LITERAL_INSTRUCTION($2, $4, $6);
            }
            | BEQ GPRX ',' GPRX ',' SYMBOL {
              as->BEQ_SYMBOL_INSTRUCTION($2, $4, $6);
            }
            | BNE GPRX ',' GPRX ',' LITERAL {
              as->BNE_LITERAL_INSTRUCTION($2, $4, $6);
            }
            | BNE GPRX ',' GPRX ',' SYMBOL {
              as->BNE_SYMBOL_INSTRUCTION($2, $4, $6);
            }
            | BGT GPRX ',' GPRX ',' LITERAL {
              as->BGT_LITERAL_INSTRUCTION($2, $4, $6);
            }
            | BGT GPRX ',' GPRX ',' SYMBOL {
              as->BGT_SYMBOL_INSTRUCTION($2, $4, $6);
            }
            | PUSH GPRX {
              as->PUSH_INSTRUCTION($2);
            }
            | POP GPRX {
              as->POP_INSTRUCTION($2);
            }
            | XCHG GPRX ',' GPRX{
              as->XCHG_INSTRUCTION($2, $4);
            }
            | ADD GPRX ',' GPRX {
              as->ADD_INSTRUCTION($2, $4);
            }
            | SUB GPRX ',' GPRX {
              as->SUB_INSTRUCTION($2, $4);
            }
            | MUL GPRX ',' GPRX {
              as->MUL_INSTRUCTION($2, $4);
            }
            | DIV GPRX ',' GPRX {
              as->DIV_INSTRUCTION($2, $4);
            }
            | NOT GPRX{
              as->NOT_INSTRUCTION($2);
            }
            | AND GPRX ',' GPRX {
              as->AND_INSTRUCTION($2, $4);
            }
            | OR GPRX ',' GPRX {
              as->OR_INSTRUCTION($2, $4);
            }
            | XOR GPRX ',' GPRX {
              as->XOR_INSTRUCTION($2, $4);
            }
            | SHL GPRX ',' GPRX {
              as->SHL_INSTRUCTION($2, $4);
            }
            | SHR GPRX ',' GPRX {
              as->SHR_INSTRUCTION($2, $4);
            }
            | LD '$' LITERAL ',' GPRX {
              as->LD_LITERAL_DIRECT_INSTRUCTION($5, $3);
            }
            | LD '$' SYMBOL ',' GPRX {
              as->LD_SYMBOL_DIRECT_INSTRUCTION($5, $3);
            }
            | LD LITERAL ',' GPRX {
              as->LD_LITERAL_INDIRECT_INSTRUCTION($4, $2);
            }
            | LD SYMBOL ',' GPRX {
              as->LD_SYMBOL_INDIRECT_INSTRUCTION($4, $2);
            }
            | LD GPRX ',' GPRX {
              as->LD_REGISTER_DIRECT_INSTRUCTION($4, $2);
            }
            | LD '[' GPRX ']' ',' GPRX {
              as->LD_REGISTER_INDIRECT_INSTRUCTION($6, $3);
            }
            | LD '[' GPRX '+' LITERAL ']' ',' GPRX {
              as->LD_REGISTER_INDIRECT_DISP_LITERAL_INSTRUCTION($8, $3, $5);
            }
            | LD '[' GPRX '+' SYMBOL ']' ',' GPRX {
              as->LD_REGISTER_INDIRECT_DISP_SYMBOL_INSTRUCTION($8, $3, $5);
            }
            | ST GPRX ',' '$' LITERAL {
              as->ST_LITERAL_INSTRUCTION($2, $5);
            }
            | ST GPRX ',' '$' SYMBOL {
              as->ST_SYMBOL_INSTRUCTION($2, $5);
            }
            | ST GPRX ',' LITERAL {
              as->ST_LITERAL_INDIRECT_INSTRUCTION($2, $4);
            }
            | ST GPRX ',' SYMBOL {
              as->ST_SYMBOL_INDIRECT_INSTRUCTION($2, $4);
            }
            | ST GPRX ',' GPRX {
              as->ST_REGISTER_DIRECT_INSTRUCTION($4, $2);
            }
            | ST GPRX ',' '[' GPRX ']' {
              as->ST_REGISTER_INDIRECT_INSTRUCTION($5, $2);
            }
            | ST GPRX ',' '[' GPRX '+' LITERAL ']' {
              as->ST_REGISTER_INDIRECT_DISP_LITERAL_INSTRUCTION($5, $2, $7);
            }
            | ST GPRX ',' '[' GPRX '+' SYMBOL ']' {
              as->ST_REGISTER_INDIRECT_DISP_SYMBOL_INSTRUCTION($5, $2, $7);
            }
            | CSRRD CSRX ',' GPRX {
              as->CSRRD_INSTRUCTION($2, $4);
            }
            | CSRWR GPRX ',' CSRX {
              as->CSRWR_INSTRUCTION($2, $4);
            }

%%

void yyerror(const char *s){
  cout << "PARSER ERROR on line " << lineNumber << "\n "<<"token " << yytext << "\n" << s;
  exit(-2);
}