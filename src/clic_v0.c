#include "cli_rt.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
  T_AT,
  T_F,
  T_LBRACE,
  T_RBRACE,
  T_LPAREN,
  T_RPAREN,
  T_LBRACK,
  T_RBRACK,
  T_IDENT,
  T_STRING,
  T_EQUAL,
  T_EQEQ,
  T_COLON,
  T_COMMA,
  T_PLUS,
  T_MINUS,
  T_LESS,
  T_GREATER,
  T_DOT,
  T_STAR,
  T_ARROW,
  T_EOF,
  T_AND,
  T_OR,
  T_BANG,
  T_NEW
} TokenType;

typedef struct {
  TokenType type;
  char *val;
} Token;
typedef struct {
  const char *src;
  size_t pos;
} Lexer;

char *xstrdup(const char *s) {
  char *d = malloc(strlen(s) + 1);
  if (d)
    strcpy(d, s);
  return d;
}

/* =========================
   Lexer
   ========================= */

Token get_tok(Lexer *l) {
  while (l->src[l->pos] && (isspace(l->src[l->pos]) || l->src[l->pos] == '#')) {
    if (l->src[l->pos] == '#')
      while (l->src[l->pos] && l->src[l->pos] != '\n')
        l->pos++;
    else
      l->pos++;
  }

  if (!l->src[l->pos])
    return (Token){T_EOF, NULL};

  size_t start = l->pos;
  char c = l->src[l->pos++];

  if (c == '\'') {
    char lit = l->src[l->pos++];
    if (l->src[l->pos] == '\'')
      l->pos++;
    char *buf = malloc(8);
    sprintf(buf, "%d", (int)lit);
    return (Token){T_IDENT, buf};
  }

  if (isdigit(c)) {
    while (isdigit(l->src[l->pos]))
      l->pos++;
    char *s = malloc(l->pos - start + 1);
    memcpy(s, l->src + start, l->pos - start);
    s[l->pos - start] = 0;
    return (Token){T_IDENT, s};
  }

  /* Multi-char symbols */
  if (c == '-') {
    if (l->src[l->pos] == '>') {
      l->pos++;
      return (Token){T_ARROW, "->"};
    }
    return (Token){T_MINUS, "-"};
  }
  if (c == '=') {
    if (l->src[l->pos] == '=') {
      l->pos++;
      return (Token){T_EQEQ, "=="};
    }
    return (Token){T_EQUAL, "="};
  }

  /* Single-char symbols */
  if (c == '@')
    return (Token){T_AT, "@"};
  if (c == '{')
    return (Token){T_LBRACE, "{"};
  if (c == '}')
    return (Token){T_RBRACE, "}"};
  if (c == '(')
    return (Token){T_LPAREN, "("};
  if (c == ')')
    return (Token){T_RPAREN, ")"};
  if (c == '[')
    return (Token){T_LBRACK, "["};
  if (c == ']')
    return (Token){T_RBRACK, "]"};
  if (c == '.')
    return (Token){T_DOT, "."};
  if (c == ':')
    return (Token){T_COLON, ":"};
  if (c == ',')
    return (Token){T_COMMA, ","};
  if (c == '+')
    return (Token){T_PLUS, "+"};
  if (c == '*')
    return (Token){T_STAR, "*"};
  /* Single-char or Multi-char Comparison */
  if (c == '<') {
    if (l->src[l->pos] == '=') {
      l->pos++;
      return (Token){T_IDENT, "<="};
    }
    return (Token){T_LESS, "<"};
  }
  if (c == '>') {
    if (l->src[l->pos] == '=') {
      l->pos++;
      return (Token){T_IDENT, ">="};
    }
    return (Token){T_GREATER, ">"};
  }
  if (c == '"') {
    size_t s = l->pos;
    // first pass: calculate len (find closing quote)
    while (l->src[l->pos]) {
      if (l->src[l->pos] == '"')
        break;
      if (l->src[l->pos] == '\\' && l->src[l->pos + 1])
        l->pos += 2;
      else
        l->pos++;
    }

    size_t raw_len = l->pos - s;
    char *out = malloc(raw_len + 1);

    // second pass: copy and unescape
    size_t i = 0;
    size_t p = s;
    while (p < l->pos) {
      if (l->src[p] == '\\' && l->src[p + 1]) {
        char next = l->src[p + 1];
        if (next == 'n')
          out[i++] = '\n';
        else if (next == 'r')
          out[i++] = '\r';
        else if (next == 't')
          out[i++] = '\t';
        else if (next == '"')
          out[i++] = '"';
        else if (next == '\\')
          out[i++] = '\\';
        else
          out[i++] = next; // fallback
        p += 2;
      } else {
        out[i++] = l->src[p++];
      }
    }
    out[i] = 0;

    if (l->src[l->pos] == '"')
      l->pos++; // consume closing quote
    return (Token){T_STRING, out};
  }
  /* Boolean Operators */
  if (c == '&' && l->src[l->pos] == '&') {
    l->pos++;
    return (Token){T_AND, "&&"};
  }
  if (c == '&')
    return (Token){T_AND,
                   "&"}; // Re-using T_AND for simplicity for now, or add T_AMP
  if (c == '|' && l->src[l->pos] == '|') {
    l->pos++;
    return (Token){T_OR, "||"};
  }
  if (c == '!') {
    if (l->src[l->pos] == '=') {
      l->pos++;
      return (Token){T_IDENT, "!="}; // We'll treat != as a value-shaper
    }
    return (Token){T_BANG, "!"};
  }
  if (isalpha(c) || c == '_') {
    while (isalnum(l->src[l->pos]) || l->src[l->pos] == '_')
      l->pos++;
    size_t len = l->pos - start;
    char *s = malloc(len + 1);
    memcpy(s, l->src + start, len);
    s[len] = 0;
    if (!strcmp(s, "new")) {
      free(s);
      return (Token){T_NEW, "new"};
    }
    return (Token){T_IDENT, s};
  }

  return (Token){T_EOF, NULL};
}

Token cur;
void adv(Lexer *l) { cur = get_tok(l); }

/* =========================
   Expression Emitter (State Machine)
   ========================= */

int is_global = 0;

static char *escape_c_string(const char *s) {
  size_t len = strlen(s);
  size_t new_len = len * 2 + 1;
  char *res = malloc(new_len);
  char *p = res;
  for (size_t i = 0; i < len; i++) {
    if (s[i] == '"') {
      *p++ = '\\';
      *p++ = '"';
    } else if (s[i] == '\n') {
      *p++ = '\\';
      *p++ = 'n';
    } else if (s[i] == '\t') {
      *p++ = '\\';
      *p++ = 't';
    } else if (s[i] == '\\') {
      *p++ = '\\';
      *p++ = '\\';
    } else {
      *p++ = s[i];
    }
  }
  *p = '\0';
  return res;
}

static void emit_expr(Lexer *l) {
  int paren = 0;
  int expect_val = 1;

  while (cur.type != T_EOF) {
    // 1. Track Parentheses
    if (cur.type == T_LPAREN) {
      paren++;
      expect_val = 1;
    }

    // --- NEW STOP CONDITIONS ---
    // Stop at commas if we aren't inside nested parentheses
    // (This allows 'for' to handle its own parts)
    if (cur.type == T_COMMA && paren == 0)
      break;

    // Stop at closing paren if it matches our starting level
    if (cur.type == T_RPAREN && paren == 0)
      break;
    // ---------------------------

    if (expect_val == 0) {
      // Keep going if the next thing is a standard math/comp operator
      if (cur.type == T_PLUS || cur.type == T_MINUS || cur.type == T_STAR ||
          cur.type == T_LESS || cur.type == T_GREATER || cur.type == T_EQUAL ||
          cur.type == T_EQEQ) {
        // do nothing, let it continue to the printer
      } else if (cur.type == T_IDENT) {
        // If it's a compound operator hidden in an IDENT, keep going
        if (strcmp(cur.val, "<=") == 0 || strcmp(cur.val, ">=") == 0 ||
            strcmp(cur.val, "!=") == 0 || strcmp(cur.val, "==") == 0) {
          // do nothing, let it continue
        } else {
          break; // It's a real identifier (a new variable), stop.
        }
      } else if (cur.type == T_STRING || cur.type == T_LPAREN ||
                 cur.type == T_RPAREN) {
        if (cur.type == T_RPAREN && paren == 0)
          break;
        // Otherwise, it's a string, nested call, or our matching paren, keep
        // going
      }
    }
    if (paren == 0 &&
        (cur.type == T_LBRACE || cur.type == T_RBRACE || cur.type == T_AT))
      break;
    // 3. Stop at block delimiters
    if (paren == 0 && (cur.type == T_LBRACE || cur.type == T_RBRACE))
      break;
    // Stop if we hit a closing paren that isn't ours (e.g. inside an 'if'
    // condition)
    if (cur.type == T_RPAREN && paren == 0)
      break;

    /* Output & State Update */
    if (cur.type == T_STRING) {
      char *esc = escape_c_string(cur.val);
      if (is_global)
        printf("CLI_STR(\"%s\")", esc);
      else
        printf("cli_make_string(\"%s\")", esc);
      free(esc);
      expect_val = 0;
      expect_val = 0;
    } else if (cur.type == T_DOT || cur.type == T_ARROW) {
      if (cur.type == T_DOT)
        printf(".");
      else
        printf("->");
      expect_val = 1;
    } else if (cur.type == T_LBRACK) {
      printf("[");
      expect_val = 1;
    } else if (cur.type == T_RBRACK) {
      printf("]");
      expect_val =
          0; // <--- FIX: Closing bracket means we just finished a value
    } else if (cur.type == T_RPAREN) {
      printf(")");
      paren--;
      expect_val = 0;
    } else if (cur.type == T_AND || cur.type == T_OR) {
      printf("%s ", cur.val);
      expect_val = 1; // We need something after the '&&'
    } else if (cur.type == T_BANG) {
      printf("!"); // Not operator doesn't need a space
      expect_val = 1;
    } else if (cur.type == T_AND && !strcmp(cur.val, "&")) {
      printf("&"); // Address-of
      expect_val = 1;
    } else if (cur.type == T_COMMA) {
      printf(", ");
      expect_val = 1; // We definitely expect another value after a comma
    } else if (cur.type == T_NEW) {
      adv(l);
      char *type = xstrdup(cur.val);
      printf("(%s*)cli_alloc(sizeof(%s))", type, type);
      free(type);
      expect_val = 0;
    } else if (cur.val) {
      printf("%s ", cur.val);

      // Determine if this 'IDENT' is actually a comparison/assignment operator
      int is_sticky_op =
          (strcmp(cur.val, "<=") == 0 || strcmp(cur.val, ">=") == 0 ||
           strcmp(cur.val, "==") == 0 || strcmp(cur.val, "!=") == 0 ||
           strcmp(cur.val, "=") == 0);

      // If it's a normal variable, we don't expect another value immediately
      // (expect_val = 0) If it's a sticky operator, we MUST expect another
      // value (expect_val = 1)
      if (cur.type == T_IDENT && !is_sticky_op) {
        expect_val = 0;
      } else {
        expect_val = 1;
      }
    }
    adv(l);
  }
}
static void emit_interpolated_string(const char *s, int newline) {
  const char *p = s;
  const char *start = s;
  while (*p) {
    if (*p == '{') {
      const char *scan = p + 1;
      while (*scan && *scan != '}' && *scan != '\n')
        scan++;
      if (*scan == '}') {
        // Print prefix
        if (p > start) {
          printf("ps(\"");
          for (const char *i = start; i < p; i++) {
            if (*i == '"')
              printf("\\\"");
            else if (*i == '\n')
              printf("\\n");
            else
              printf("%c", *i);
          }
          printf("\"); ");
        }
        p++;
        start = p;
        while (*p != '}')
          p++;
        printf("ps(");
        for (const char *i = start; i < p; i++)
          printf("%c", *i);
        printf("); ");
        p++;
        start = p;
      } else {
        p++;
      }
    } else {
      p++;
    }
  }
  if (p > start) {
    printf("ps(\"");
    for (const char *i = start; i < p; i++) {
      if (*i == '"')
        printf("\\\"");
      else if (*i == '\n')
        printf("\\n");
      else
        printf("%c", *i);
    }
    printf("\"); ");
  }
  if (newline)
    printf("ps(\"\\n\");");
  printf("\n");
}

/* =========================
   Statements
   ========================= */

void parse_stmt(Lexer *l) {
  if (cur.type == T_EOF)
    return;

  /* 1. If / Else Statements (RESTORED) */
  if (cur.type == T_IDENT && strcmp(cur.val, "if") == 0) {
    adv(l);
    printf("    if (");
    emit_expr(l);
    printf(") ");

    if (cur.type == T_LBRACE) {
      printf("{\n");
      adv(l);
      while (cur.type != T_RBRACE && cur.type != T_EOF) {
        parse_stmt(l);
      }
      printf("    }\n");
      if (cur.type == T_RBRACE)
        adv(l);
    } else {
      parse_stmt(l);
    }

    if (cur.type == T_IDENT && strcmp(cur.val, "else") == 0) {
      adv(l);
      printf("    else ");
      if (cur.type == T_IDENT && strcmp(cur.val, "if") == 0) {
        parse_stmt(l); // Handle else if
      } else if (cur.type == T_LBRACE) {
        printf("{\n");
        adv(l);
        while (cur.type != T_RBRACE && cur.type != T_EOF) {
          parse_stmt(l);
        }
        printf("    }\n");
        if (cur.type == T_RBRACE)
          adv(l);
      } else {
        parse_stmt(l);
      }
    }
    return;
  }

  /* 2. For loops (CLEANED) */
  if (cur.type == T_IDENT && strcmp(cur.val, "for") == 0) {
    adv(l);
    printf("    for (");
    if (cur.type == T_LPAREN)
      adv(l);

    // Part 1: Init
    if (cur.type == T_IDENT && strcmp(cur.val, "v") == 0) {
      adv(l);
      if (cur.type == T_LPAREN)
        adv(l);
      char *name = xstrdup(cur.val);
      adv(l);
      if (cur.type == T_COLON)
        adv(l);
      char *type = xstrdup(cur.val);
      adv(l);
      if (cur.type == T_RPAREN)
        adv(l);
      printf("int32_t %s", name);
      if (cur.type == T_EQUAL) {
        printf(" = ");
        adv(l);
        emit_expr(l);
      }
      free(name);
      free(type);
    } else {
      emit_expr(l);
    }

    printf("; ");
    if (cur.type == T_COMMA)
      adv(l);

    // Part 2: Condition
    emit_expr(l);
    printf("; ");
    if (cur.type == T_COMMA)
      adv(l);

    // Part 3: Step
    emit_expr(l);
    if (cur.type == T_RPAREN)
      adv(l);
    printf(") "); // Close the for header

    // Body Handling
    if (cur.type == T_LBRACE) {
      printf("{\n");
      adv(l);
      while (cur.type != T_RBRACE && cur.type != T_EOF) {
        parse_stmt(l);
      }
      printf("    }\n");
      if (cur.type == T_RBRACE)
        adv(l);
    } else {
      // Single statement body: print on a new line with indentation
      printf("\n    ");
      parse_stmt(l);
    }
    return;
  }

  /* 3. While loops */
  if (cur.type == T_IDENT && strcmp(cur.val, "while") == 0) {
    adv(l);
    printf("    while (");
    emit_expr(l);
    printf(") ");

    if (cur.type == T_LBRACE) {
      printf("{\n");
      adv(l);
      while (cur.type != T_RBRACE && cur.type != T_EOF) {
        parse_stmt(l);
      }
      printf("    }\n");
      if (cur.type == T_RBRACE)
        adv(l);
    } else {
      parse_stmt(l);
    }
    return;
  }

  /* 4. Variable declaration */
  if (cur.type == T_IDENT && strcmp(cur.val, "v") == 0) {
    adv(l);
    if (cur.type == T_LPAREN)
      adv(l);
    char *name = xstrdup(cur.val);
    adv(l);
    if (cur.type == T_COLON)
      adv(l);

    int ptr_count = 0;
    while (cur.type == T_STAR) {
      ptr_count++;
      adv(l);
    }
    char *type = xstrdup(cur.val);
    adv(l);
    if (cur.type == T_RPAREN)
      adv(l);

    printf("    ");
    if (!strcmp(type, "int"))
      printf("int32_t ");
    else if (!strcmp(type, "str") || !strcmp(type, "string"))
      printf("cli_string ");
    else
      printf("%s ", type);

    for (int i = 0; i < ptr_count; i++)
      printf("*");
    printf("%s", name);

    if (cur.type == T_EQUAL) {
      printf(" = ");
      adv(l);
      emit_expr(l);
    }
    printf(";\n");
    free(name);
    free(type);
    return;
  }

  /* 4.5 Delete */
  if (cur.type == T_IDENT && strcmp(cur.val, "delete") == 0) {
    adv(l);
    printf("    free(");
    emit_expr(l);
    printf(");\n");
    return;
  }

  /* 5. Return */
  if (cur.type == T_IDENT && strcmp(cur.val, "return") == 0) {
    printf("    return ");
    adv(l);
    emit_expr(l);
    printf(";\n");
    return;
  }

  /* 6. Assignments / Calls (Catch-all) */
  if (cur.type == T_IDENT) {
    char *name = xstrdup(cur.val);
    adv(l);

    // Special Case: p and pl for interpolation
    if ((!strcmp(name, "p") || !strcmp(name, "pl")) && cur.type == T_LPAREN) {
      int newline = !strcmp(name, "pl");
      adv(l);
      if (cur.type == T_STRING) {
        printf("    ");
        emit_interpolated_string(cur.val, newline);
        adv(l);
        if (cur.type == T_RPAREN)
          adv(l);
        free(name);
        return;
      } else {
        // Not a string literal, fall back to normal call behavior
        // We just need to restore the state slightly or handle it here
        printf("    %s(", name);
        emit_expr(l);
        if (cur.type == T_RPAREN)
          adv(l);
        printf(";\n");
        free(name);
        return;
      }
    }

    if (cur.type == T_DOT || cur.type == T_ARROW) {
      if (cur.type == T_DOT)
        printf("    %s.", name);
      else
        printf("    %s->", name);
      adv(l); // consume . or ->
      printf("%s", cur.val);
      adv(l); // consume field name
    } else {
      if (!strcmp(name, "pl"))
        printf("    pl_s");
      else
        printf("    %s", name);
    }

    if (cur.type == T_EQUAL) {
      printf(" = ");
      adv(l);
      emit_expr(l);
    } else {
      emit_expr(l);
    }
    printf(";\n");
    free(name);
    return;
  }
  adv(l);
}

/* =========================
   Main
   ========================= */

int main(int argc, char **argv) {
  if (argc < 2)
    return 1;

  FILE *f = fopen(argv[1], "rb");
  fseek(f, 0, SEEK_END);
  long sz = ftell(f);
  rewind(f);
  char *src = malloc(sz + 1);
  fread(src, 1, sz, f);
  src[sz] = 0;
  fclose(f);

  Lexer l = {src, 0};
  adv(&l);

  printf("#include <stdio.h>\n#include <stdint.h>\n#include \"cli_rt.h\"\n\n");

  while (cur.type != T_EOF) {
    if (cur.type == T_AT) {
      adv(&l);
      if (cur.type == T_IDENT && strcmp(cur.val, "s") == 0) {
        adv(&l);
        char *name = xstrdup(cur.val);
        adv(&l);
        printf("typedef struct %s %s;\n", name, name);
        printf("struct %s {\n", name);
        if (cur.type == T_LBRACE)
          adv(&l);
        while (cur.type != T_RBRACE && cur.type != T_EOF) {
          if (cur.type == T_IDENT && strcmp(cur.val, "v") == 0) {
            adv(&l);
            if (cur.type == T_LPAREN)
              adv(&l);
            char *field = xstrdup(cur.val);
            adv(&l);
            if (cur.type == T_COLON)
              adv(&l);

            int ptr_count = 0;
            while (cur.type == T_STAR) {
              ptr_count++;
              adv(&l);
            }

            char *type = xstrdup(cur.val);
            adv(&l);
            if (cur.type == T_RPAREN)
              adv(&l);

            printf("    ");
            if (!strcmp(type, "int"))
              printf("int32_t ");
            else if (!strcmp(type, "str") || !strcmp(type, "string"))
              printf("cli_string ");
            else {
              if (ptr_count > 0)
                printf("struct %s ", type);
              else
                printf("%s ", type);
            }

            for (int i = 0; i < ptr_count; i++)
              printf("*");
            printf("%s;\n", field);

            free(field);
            free(type);
          } else
            adv(&l);
        }
        printf("};\n\n");
        if (cur.type == T_RBRACE)
          adv(&l);
        free(name);
      } else if (cur.type == T_IDENT && strcmp(cur.val, "f") == 0) {
        adv(&l);
        char *fname = xstrdup(cur.val);
        adv(&l);

        if (strcmp(fname, "main") == 0) {
          printf("int main");
        } else {
          // Lookahead for return type: @f name(params): type

          size_t saved_pos = l.pos;
          Token saved_tok = cur;

          // Scan past params
          if (cur.type == T_LPAREN) {
            int depth = 0;
            do {
              if (cur.type == T_LPAREN)
                depth++;
              else if (cur.type == T_RPAREN)
                depth--;
              adv(&l);
            } while (cur.type != T_EOF && depth > 0);
          }

          char *ret_type = NULL;
          int ret_ptr = 0;

          if (cur.type == T_COLON) {
            adv(&l);
            while (cur.type == T_STAR) {
              ret_ptr++;
              adv(&l);
            }
            if (cur.type == T_IDENT) { // int, str, etc.
              ret_type = xstrdup(cur.val);
            }
          }

          // Restore state
          l.pos = saved_pos;
          cur = saved_tok;

          // Print Type
          if (ret_type) {
            if (!strcmp(ret_type, "int"))
              printf("int32_t ");
            else if (!strcmp(ret_type, "str"))
              printf("cli_string ");
            else if (!strcmp(ret_type, "void"))
              printf("void ");
            else
              printf("%s ", ret_type);

            for (int i = 0; i < ret_ptr; i++)
              printf("*");
            free(ret_type);
          } else {
            printf("int32_t ");
          }

          printf("%s", fname);
        }

        if (cur.type == T_LPAREN) {
          printf("(");
          adv(&l);
          while (cur.type != T_RPAREN && cur.type != T_EOF) {
            if (cur.type == T_IDENT) {
              char *pname = xstrdup(cur.val);
              adv(&l);
              if (cur.type == T_COLON)
                adv(&l);
              int ptr_count = 0;
              while (cur.type == T_STAR) {
                ptr_count++;
                adv(&l);
              }
              char *ptype = xstrdup(cur.val);
              adv(&l);
              if (!strcmp(ptype, "int"))
                printf("int32_t ");
              else if (!strcmp(ptype, "str") || !strcmp(ptype, "string"))
                printf("cli_string ");
              else
                printf("%s ", ptype);
              for (int i = 0; i < ptr_count; i++)
                printf("*");
              printf("%s", pname);
              free(pname);
              free(ptype);
            } else if (cur.type == T_COMMA) {
              printf(", ");
              adv(&l);
            } else
              adv(&l);
          }
          if (cur.type == T_RPAREN) {
            printf(")");
            adv(&l);
          }
        }

        // Skip return type suffix: : [*] type
        if (cur.type == T_COLON) {
          adv(&l);
          while (cur.type == T_STAR)
            adv(&l);
          if (cur.type == T_IDENT)
            adv(&l);
        }

        free(fname);
      } else if (cur.type == T_IDENT && strcmp(cur.val, "gv") == 0) {
        adv(&l);
        char *gname = xstrdup(cur.val);
        adv(&l);
        if (cur.type == T_COLON)
          adv(&l);
        int ptr_count = 0;
        while (cur.type == T_STAR) {
          ptr_count++;
          adv(&l);
        }
        char *gtype = xstrdup(cur.val);
        adv(&l);
        if (!strcmp(gtype, "int"))
          printf("int32_t ");
        else if (!strcmp(gtype, "str") || !strcmp(gtype, "string"))
          printf("cli_string ");
        else
          printf("%s ", gtype);
        for (int i = 0; i < ptr_count; i++)
          printf("*");
        printf("%s", gname);
        if (cur.type == T_EQUAL) {
          printf(" = ");
          adv(&l);
          is_global = 1;
          emit_expr(&l);
          is_global = 0;
        }
        printf(";\n\n");
        free(gname);
        free(gtype);
      }
    } else if (cur.type == T_LBRACE) {
      printf(" {\n");
      adv(&l);
    } else if (cur.type == T_RBRACE) {
      printf("}\n\n");
      adv(&l);
    } else {
      parse_stmt(&l);
    }
  }
  free(src);
  return 0;
}
