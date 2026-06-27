//
// Created by Abhiyan Shakya (shak0102) on 5/18/2026.
//

/**
 *I acknowledge the use of
 *[Anthropic Claude opus 4.8 and OpenAI CHATGPT] to assist in the
 *[Understanding the assignment specification requirements and idea generation].
 *I take full responsibility for the integrity, accuracy, and originality of the final submitted code and written content.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// DETERMINISTIC FINITE AUTOMATON (DFA) STATES
typedef enum {
  STATE_START,
  STATE_IN_WORD, //read letters/ _
  STATE_IN_NUMBER, //read digits
  STATE_ERROR,
  STATE_IN_ASSIGN,
  STATE_ACCEPT,
} State;

/**
 * TOKEN TYPE ENUMERATIONS
 */
// Enum for Separator/Delimiter token types (;,,,(,),{,},[,])
typedef enum {
  SEMICOLON,
  COMMA,
  COLON,
  OPEN_PARENTHESIS,
  CLOSE_PARENTHESIS,
  OPEN_CURLYBRACKET,
  CLOSE_CURLYBRACKET,
  OPEN_SQUAREBRACKET,
  CLOSE_SQUAREBRACKET,
} TypeSeparator;

// Enum for keyword token types (int, char, if, else, while, for, do, return, class, public, private, protected, new, delete)
typedef enum {
  KW_INT,
  KW_CHAR,
  KW_IF,
  KW_ELSE,
  KW_WHILE,
  KW_FOR,
  KW_DO,
  KW_RETURN,
  KW_CLASS,
  KW_PUBLIC,
  KW_PRIVATE,
  KW_PROTECTED,
  KW_NEW,
  KW_DELETE,
} TypeKeyword;

// Enum for literal token types (0,1,2,3,4,5,6,7,8,9)
typedef enum {
  LIT_INT,
} TypeLiteral;

// Enum for Operator token types (+, -, *, /, =, <, >, ==)
typedef enum {
  OP_PLUS,
  OP_MINUS,
  OP_MULTIPLY,
  OP_DIVIDE,
  OP_ASSIGN,
  OP_LESS,
  OP_GREATER,
  OP_EQUAL,
} TypeOperator;

// Enum for identifier token type (Sequences starting with an alphabet letter or underscore followed by letters, digits, or underscores)
typedef enum {
  IDENTIFIER,
} TypeIdentifier;

// Token struct for keywords, holds its type
typedef struct {
  TypeKeyword type;
} TokenKeyword;

// Token struct for separators, holds its type
typedef struct {
  TypeSeparator type;
} TokenSeparator;

// Token struct for literals, hold its type and int value
typedef struct {
  TypeLiteral type;
  int value;
} TokenLiteral;

// Token struct for operators, holds its type
typedef struct {
  TypeOperator type;
} TokenOperator;

// Token struct for Identifier, hold its type and
typedef struct {
  TypeIdentifier type;
  char name[256];
} TokenIdentifier;

/**
 *char next_char()
 * @param input -> Source code file to read from
 * @param prev  -> The character we are leaving (the one currently in `current`)
 * @param line  -> Pointer to the running line counter
 * @param col   -> Pointer to the running column counter
 */
char next_char(FILE *input, char prev, int *line, int *col) {
  if (prev == '\n') {
    (*line)++;
    *col = 1;
  } else {
    (*col)++;
  }
  return fgetc(input);
}

/**
 *void lexer()
 * @param input -> Source code file to read from
 * @param append -> Output file to write tokens into
 */
void lexer(FILE *input, FILE *append) {
  State state = STATE_START;
  char buffer[256];
  int i = 0;

/**
 * POSITION TRACKING:-
 * line/col always describe the character currently held in `current`.
 * tokLine/tokCol remember where the lexeme being built started.
 * Since a multi-character token (word, number, ==) is only emitted after we have already read past its final character.
 */
  int line = 1, col = 1;
  int tokLine = 1, tokCol = 1;
  char current = fgetc(input); //first character sits at line 1, column 1
  /*
   *Continue until End Of File (EOF)
   */
  while (current != EOF) {
    switch (state) {
      /*
       *STATE_START (DEFAULT STATE OF LEXER)
       */
      case STATE_START:
        //Begins with alphabet or _
        if (isalpha(current) || current == '_') {
          tokLine = line; //remember where this word starts
          tokCol = col;
          buffer[i++] = current;
          state = STATE_IN_WORD;
          current = next_char(input, current, &line, &col);
        }

        //Begins with digit
        else if (isdigit(current)) {
          tokLine = line; //remember where this number starts
          tokCol = col;
          buffer[i++] = current;
          state = STATE_IN_NUMBER;
          current = next_char(input, current, &line, &col);
        }

        //Ignores the WhiteSpaces
        else if (isspace(current)) {
          current = next_char(input, current, &line, &col);
        }

        //CHECKS FOR DELIMITERS/ SEPARATORS
        else if (current == ';') {
          TokenSeparator *token = malloc(sizeof(TokenSeparator));
          token->type = SEMICOLON;
          fprintf(stdout, "\n<DELIMITER, ;, %d, %d>", line, col);
          fprintf(append, "\n<DELIMITER, ;, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == ':') {
          TokenSeparator *token = malloc(sizeof(TokenSeparator));
          token->type = COLON;
          fprintf(stdout, "\n<DELIMITER, :, %d, %d>", line, col);
          fprintf(append, "\n<DELIMITER, :, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == ',') {
          TokenSeparator *token = malloc(sizeof(TokenSeparator));
          token->type = COMMA;
          fprintf(stdout, "\n<DELIMITER, ,, %d, %d>", line, col);
          fprintf(append, "\n<DELIMITER, ,, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '(') {
          TokenSeparator *token = malloc(sizeof(TokenSeparator));
          token->type = OPEN_PARENTHESIS;
          fprintf(stdout, "\n<DELIMITER, (, %d, %d>", line, col);
          fprintf(append, "\n<DELIMITER, (, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == ')') {
          TokenSeparator *token = malloc(sizeof(TokenSeparator));
          token->type = CLOSE_PARENTHESIS;
          fprintf(stdout, "\n<DELIMITER, ), %d, %d>", line, col);
          fprintf(append, "\n<DELIMITER, ), %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '{') {
          TokenSeparator *token = malloc(sizeof(TokenSeparator));
          token->type = OPEN_CURLYBRACKET;
          fprintf(stdout, "\n<DELIMITER, {, %d, %d>", line, col);
          fprintf(append, "\n<DELIMITER, {, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '}') {
          TokenSeparator *token = malloc(sizeof(TokenSeparator));
          token->type = CLOSE_CURLYBRACKET;
          fprintf(stdout, "\n<DELIMITER, }, %d, %d>", line, col);
          fprintf(append, "\n<DELIMITER, }, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '[') {
          TokenSeparator *token = malloc(sizeof(TokenSeparator));
          token->type = OPEN_SQUAREBRACKET;
          fprintf(stdout, "\n<DELIMITER, [, %d, %d>", line, col);
          fprintf(append, "\n<DELIMITER, [, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == ']') {
          TokenSeparator *token = malloc(sizeof(TokenSeparator));
          token->type = CLOSE_SQUAREBRACKET;
          fprintf(stdout, "\n<DELIMITER, ], %d, %d>", line, col);
          fprintf(append, "\n<DELIMITER, ], %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        //CHECKS FOR OPERATORS
        else if (current == '+') {
          TokenOperator *token = malloc(sizeof(TokenOperator));
          token->type = OP_PLUS;
          fprintf(stdout, "\n<OPERATOR, +, %d, %d>", line, col);
          fprintf(append, "\n<OPERATOR, +, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '-') {
          TokenOperator *token = malloc(sizeof(TokenOperator));
          token->type = OP_MINUS;
          fprintf(stdout, "\n<OPERATOR, -, %d, %d>", line, col);
          fprintf(append, "\n<OPERATOR, -, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '*') {
          TokenOperator *token = malloc(sizeof(TokenOperator));
          token->type = OP_MULTIPLY;
          fprintf(stdout, "\n<OPERATOR, *, %d, %d>", line, col);
          fprintf(append, "\n<OPERATOR, *, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '/') {
          TokenOperator *token = malloc(sizeof(TokenOperator));
          token->type = OP_DIVIDE;
          fprintf(stdout, "\n<OPERATOR, /, %d, %d>", line, col);
          fprintf(append, "\n<OPERATOR, /, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '<') {
          TokenOperator *token = malloc(sizeof(TokenOperator));
          token->type = OP_LESS;
          fprintf(stdout, "\n<OPERATOR, <, %d, %d>", line, col);
          fprintf(append, "\n<OPERATOR, <, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '>') {
          TokenOperator *token = malloc(sizeof(TokenOperator));
          token->type = OP_GREATER;
          fprintf(stdout, "\n<OPERATOR, >, %d, %d>", line, col);
          fprintf(append, "\n<OPERATOR, >, %d, %d>", line, col);
          free(token);
          current = next_char(input, current, &line, &col);
        }

        else if (current == '=') {
          tokLine = line; //remember where '=' (or '==') starts
          tokCol = col;
          state = STATE_IN_ASSIGN;
          current = next_char(input, current, &line, &col);
        }

      //ERROR HANDLING (INVALID CHARACTER)
        else {
          state = STATE_ERROR;
        } break;

      /**
       *STATE_IN-WORD (READING THE IDENTIFIERS/ KEYWORDS)
       */
      case STATE_IN_WORD:
        //READ LETTERS, DIGITS, _
        if (isalpha(current) || isdigit(current) || current == '_') {
          buffer[i++] = current;
          current = next_char(input, current, &line, &col);
        }
        else {
          buffer[i] = '\0';
          i = 0;

           //CHECK FOR KEYWORDS
          if (strcmp(buffer, "int") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_INT;
            fprintf(stdout, "\n<KEYWORD, int, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, int, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "char") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_CHAR;
            fprintf(stdout, "\n<KEYWORD, char, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, char, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "if") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_IF;
            fprintf(stdout, "\n<KEYWORD, if, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, if, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "else") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_ELSE;
            fprintf(stdout, "\n<KEYWORD, else, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, else, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "while") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_WHILE;
            fprintf(stdout, "\n<KEYWORD, while, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, while, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "for") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_FOR;
            fprintf(stdout, "\n<KEYWORD, for, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, for, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "do") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_DO;
            fprintf(stdout, "\n<KEYWORD, do, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, do, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "return") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_RETURN;
            fprintf(stdout, "\n<KEYWORD, return, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, return, %d, %d>", tokLine, tokCol);
            free(token);
          }

          //CHECK FOR OBJECT-ORIENTED KEYWORDS
          else if (strcmp(buffer, "class") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_CLASS;
            fprintf(stdout, "\n<KEYWORD, class, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, class, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "public") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_PUBLIC;
            fprintf(stdout, "\n<KEYWORD, public, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, public, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "private") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_PRIVATE;
            fprintf(stdout, "\n<KEYWORD, private, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, private, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "protected") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_PROTECTED;
            fprintf(stdout, "\n<KEYWORD, protected, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, protected, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "new") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_NEW;
            fprintf(stdout, "\n<KEYWORD, new, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, new, %d, %d>", tokLine, tokCol);
            free(token);
          }

          else if (strcmp(buffer, "delete") == 0) {
            TokenKeyword *token = malloc(sizeof(TokenKeyword));
            token->type = KW_DELETE;
            fprintf(stdout, "\n<KEYWORD, delete, %d, %d>", tokLine, tokCol);
            fprintf(append, "\n<KEYWORD, delete, %d, %d>", tokLine, tokCol);
            free(token);
          }

          //ELSE --> CHECK FOR IDENTIFIER
          else {
            TokenIdentifier *token = malloc(sizeof(TokenIdentifier));
            token->type = IDENTIFIER;
            //pointer arithmetic to copy buffer into token name
            char *src = buffer;
            char *dst = token->name;
            while (*src != '\0') {
              *dst++ = *src++;
            }
            *dst = '\0';
            fprintf(stdout, "\n<IDENTIFIER, %s, %d, %d>", token->name, tokLine, tokCol);
            fprintf(append, "\n<IDENTIFIER, %s, %d, %d>", token->name, tokLine, tokCol);
            free(token);
          }
          //RETURNS TO THE START STATE
          state = STATE_START;
        }
        break;

      /**
       * STATE_IN_NUMBER (READING INT LITERALS)
       */
      case STATE_IN_NUMBER:
        if (isdigit(current)) {
          buffer[i++] = current;
          current = next_char(input, current, &line, &col);
        } else {
          buffer[i] = '\0';
          i = 0;
          TokenLiteral *token = malloc(sizeof(TokenLiteral));
          token->type = LIT_INT;
          token->value = atoi(buffer); //converting numeric str into int
          fprintf(stdout, "\n<INTEGER, %d, %d, %d>", token->value, tokLine, tokCol);
          fprintf(append, "\n<INTEGER, %d, %d, %d>", token->value, tokLine, tokCol);
          free(token);
          state = STATE_START;
        }
        break;

      /**
       *STATE_IN_ASSIGN (HANDLING '=' AND '==')
       */
      case STATE_IN_ASSIGN:
        if (current == '=') {
          // it is '=='
          TokenOperator *token = malloc(sizeof(TokenOperator));
          token->type = OP_EQUAL;
          fprintf(stdout, "\n<OPERATOR, ==, %d, %d>", tokLine, tokCol);
          fprintf(append, "\n<OPERATOR, ==, %d, %d>", tokLine, tokCol);
          free(token);
          current = next_char(input, current, &line, &col);
        } else {
          // it is just '='
          TokenOperator *token = malloc(sizeof(TokenOperator));
          token->type = OP_ASSIGN;
          fprintf(stdout, "\n<OPERATOR, =, %d, %d>", tokLine, tokCol);
          fprintf(append, "\n<OPERATOR, =, %d, %d>", tokLine, tokCol);
          free(token);
        }
      state = STATE_START;
      break;

      /**
       * STATE_ERROR (HANDLES INVALID CHAR)
       */
      case STATE_ERROR:
        fprintf(stdout, "\n<ERROR, unrecognised character: '%c', %d, %d>", current, line, col);
        fprintf(append, "\n<ERROR, unrecognised character: '%c', %d, %d>", current, line, col);
        //Skip invalid sequences until whitespaces/ delimiter is found
        while (current != EOF && !isspace(current) &&
               current != ';' && current != ',' &&
               current != '(' && current != ')' &&
               current != '{' && current != '}' &&
               current != '[' && current != ']' &&
               current != ':') {
          current = next_char(input, current, &line, &col);
        }
        state = STATE_START;
        break;
    }
  }
}

int main() {
  FILE *input = fopen("test.c", "r");
  if (input == NULL) {
    printf ("Not able to read anything.");
    return 1;
  }
  FILE *output = fopen("output.txt", "w");
  if (output == NULL) {
    printf("Note able to write anything.");
  }
  FILE *append = fopen("output.txt", "a");
  lexer(input, append);
  fclose(input);
  fclose(output);
  fclose(append);
  return 0;
}
