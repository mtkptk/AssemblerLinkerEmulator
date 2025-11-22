%{
  #include <iostream>
  #include <cstring>
  #include "../bison/parser.hpp"
  using namespace std;

  extern int lineNumber;
  extern int yyerror(const char*);
%}

%option outfile="./flex/lexer.cpp" header-file="./flex/lexer.hpp"

%option noyywrap

GLOB ".global"
EXTE ".extern"
SECT ".section"
WORD ".word"
SKIP ".skip"
END  ".end"

HALT "halt"
INT  "int"
IRET "iret"
CALL "call"
RET  "ret"
JMP  "jmp"
BEQ  "beq"
BNE  "bne"
BGT  "bgt"
PUSH "push"
POP  "pop"
XCHG "xchg"
ADD  "add"
SUB  "sub"
MUL  "mul"
DIV  "div"
NOT  "not"
AND  "and"
OR   "or"
XOR  "xor"
SHL  "shl"
SHR  "shr"
LD   "ld"
ST   "st"
CSRRD "csrrd"
CSRWR "csrwr"

GPRX %((r1[0-5])|(r[0-9]))
SP "%sp"
PC "%pc"
CSR_STATUS "%status"
CSR_HANDLER "%handler"
CSR_CAUSE "%cause"

LITERAL ((0[Xx])[0-9A-Fa-f]+)|([0-9]+)
SYMBOL [A-Za-z_][A-Za-z0-9_]*
COMMENT "#"[^\n\r]*
WHITESPACE [ \t\r]*

%%

{WHITESPACE}    {}
{COMMENT}       {}
[-+().,:$\[\]]  {return yytext[0];}
\n              {lineNumber++; return EOL;}

{GLOB}      {return GLOBAL;}
{EXTE}      {return EXTERN;}
{SECT}      {return SECTION;}
{WORD}      {return WORD;}
{SKIP}      {return SKIP;}
{END}       {return END;}
{HALT}      {return HALT;}
{INT}       {return INT;}
{IRET}      {return IRET;}
{CALL}      {return CALL;}
{RET}       {return RET;}
{JMP}       {return JMP;}
{BEQ}       {return BEQ;}
{BNE}       {return BNE;}
{BGT}       {return BGT;}
{PUSH}      {return PUSH;}
{POP}       {return POP;}
{XCHG}      {return XCHG;}
{ADD}       {return ADD;}
{SUB}       {return SUB;}
{MUL}       {return MUL;}
{DIV}       {return DIV;}
{NOT}       {return NOT;}
{AND}       {return AND;}
{OR}        {return OR;}
{XOR}       {return XOR;}
{SHL}       {return SHL;}
{SHR}       {return SHR;}
{LD}        {return LD;} 
{ST}        {return ST;}
{CSRRD}     {return CSRRD;}
{CSRWR}     {return CSRWR;}

{GPRX}            {yylval.ival = atoi(yytext + 2); return GPRX;}
{SP}              {yylval.ival = 14; return GPRX;}
{PC}              {yylval.ival = 15; return GPRX;}
{CSR_STATUS}      {yylval.ival = 0; return CSRX;}
{CSR_HANDLER}     {yylval.ival = 1; return CSRX;}
{CSR_CAUSE}       {yylval.ival = 2; return CSRX;}

{LITERAL}    {yylval.ival = strtol(yytext, NULL, 0); return LITERAL;}
{SYMBOL}      {yylval.sval = strdup(yytext); return SYMBOL;}

.               {yyerror("LEXER ERROR..."); exit(-1);}

%%