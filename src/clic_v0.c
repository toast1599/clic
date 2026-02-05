#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cli_rt.h" 

typedef enum {
    T_AT, T_F, T_LBRACE, T_RBRACE, T_LPAREN, T_RPAREN, 
    T_LBRACK, T_RBRACK, T_IDENT, T_STRING, 
    T_EQUAL, T_EQEQ, T_COLON, T_COMMA, T_PLUS, T_MINUS, 
    T_LESS, T_GREATER, T_DOT, T_STAR, T_ARROW, T_EOF, T_AND, T_OR, T_BANG
} TokenType;

typedef struct { TokenType type; char* val; } Token;
typedef struct { const char* src; size_t pos; } Lexer;

char* xstrdup(const char* s) {
    char* d = malloc(strlen(s) + 1);
    if (d) strcpy(d, s);
    return d;
}

/* =========================
   Lexer
   ========================= */

Token get_tok(Lexer* l) {
    while (l->src[l->pos] && (isspace(l->src[l->pos]) || l->src[l->pos] == '#')) {
        if (l->src[l->pos] == '#')
            while (l->src[l->pos] && l->src[l->pos] != '\n') l->pos++;
        else
            l->pos++;
    }

    if (!l->src[l->pos]) return (Token){T_EOF, NULL};

    size_t start = l->pos; 
    char c = l->src[l->pos++];

    if (c == '\'') {
        char lit = l->src[l->pos++];
        if (l->src[l->pos] == '\'') l->pos++;
        char* buf = malloc(8);
        sprintf(buf, "%d", (int)lit);
        return (Token){T_IDENT, buf};
    }

    /* Multi-char symbols */
    if (c == '-') {
        if (l->src[l->pos] == '>') { l->pos++; return (Token){T_ARROW, "->"}; }
        return (Token){T_MINUS, "-"};
    }
    if (c == '=') {
        if (l->src[l->pos] == '=') { l->pos++; return (Token){T_EQEQ, "=="}; }
        return (Token){T_EQUAL, "="};
    }

    /* Single-char symbols */
    if (c == '@') return (Token){T_AT, "@"};
    if (c == '{') return (Token){T_LBRACE, "{"};
    if (c == '}') return (Token){T_RBRACE, "}"};
    if (c == '(') return (Token){T_LPAREN, "("};
    if (c == ')') return (Token){T_RPAREN, ")"};
    if (c == '[') return (Token){T_LBRACK, "["};
    if (c == ']') return (Token){T_RBRACK, "]"};
    if (c == '.') return (Token){T_DOT, "."};
    if (c == ':') return (Token){T_COLON, ":"};
    if (c == ',') return (Token){T_COMMA, ","};
    if (c == '+') return (Token){T_PLUS, "+"};
    if (c == '*') return (Token){T_STAR, "*"};
	/* Single-char or Multi-char Comparison */
    if (c == '<') {
        if (l->src[l->pos] == '=') { l->pos++; return (Token){T_IDENT, "<="}; }
        return (Token){T_LESS, "<"};
    }
    if (c == '>') {
        if (l->src[l->pos] == '=') { l->pos++; return (Token){T_IDENT, ">="}; }
        return (Token){T_GREATER, ">"};
    }
    if (c == '"') {
        size_t s = l->pos;
        while (l->src[l->pos] && l->src[l->pos] != '"') l->pos++;
        size_t len = l->pos - s;
        char* out = malloc(len + 1);
        memcpy(out, l->src + s, len);
        out[len] = 0;
        if (l->src[l->pos] == '"') l->pos++;
        return (Token){T_STRING, out};
    }
	/* Boolean Operators */
    if (c == '&' && l->src[l->pos] == '&') { 
        l->pos++; 
        return (Token){T_AND, "&&"}; 
    }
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
    if (isalnum(c) || c == '_') {
        while (isalnum(l->src[l->pos]) || l->src[l->pos] == '_')
            l->pos++;
        size_t len = l->pos - start;
        char* s = malloc(len + 1);
        memcpy(s, l->src + start, len);
        s[len] = 0;
        return (Token){T_IDENT, s};
    }

    return (Token){T_EOF, NULL};
}

Token cur;
void adv(Lexer* l) { cur = get_tok(l); }

/* =========================
   Expression Emitter (State Machine)
   ========================= */

static void emit_expr(Lexer* l) {
    int paren = 0;
    int expect_val = 1; 

    while (cur.type != T_EOF) {
        // 1. Track Parentheses
        if (cur.type == T_LPAREN) { paren++; expect_val = 1; }
        
        // --- NEW STOP CONDITIONS ---
        // Stop at commas if we aren't inside nested parentheses 
        // (This allows 'for' to handle its own parts)
        if (cur.type == T_COMMA && paren == 0) break;

        // Stop at closing paren if it matches our starting level
        if (cur.type == T_RPAREN && paren == 0) break;
        // ---------------------------

		if (expect_val == 0) {
            // Keep going if the next thing is a standard math/comp operator
            if (cur.type == T_PLUS || cur.type == T_MINUS || 
                cur.type == T_STAR || cur.type == T_LESS || 
                cur.type == T_GREATER || cur.type == T_EQUAL || 
                cur.type == T_EQEQ) {
                // do nothing, let it continue to the printer
            } 
            else if (cur.type == T_IDENT) {
                // If it's a compound operator hidden in an IDENT, keep going
                if (strcmp(cur.val, "<=") == 0 || strcmp(cur.val, ">=") == 0 || 
                    strcmp(cur.val, "!=") == 0 || strcmp(cur.val, "==") == 0) {
                    // do nothing, let it continue
                } else {
                    break; // It's a real identifier (a new variable), stop.
                }
            } 
            else if (cur.type == T_STRING || cur.type == T_LPAREN) {
                break;
            }
        }
        if (paren == 0 && (cur.type == T_LBRACE || cur.type == T_RBRACE)) break;
        // 3. Stop at block delimiters
        if (paren == 0 && (cur.type == T_LBRACE || cur.type == T_RBRACE)) break;
        // Stop if we hit a closing paren that isn't ours (e.g. inside an 'if' condition)
        if (cur.type == T_RPAREN && paren == 0) break;

        /* Output & State Update */
        if (cur.type == T_STRING) {
            printf("cli_make_string(\"%s\")", cur.val);
            expect_val = 0; 
        } 
        else if (cur.type == T_DOT || cur.type == T_ARROW) {
            printf("->"); 
            expect_val = 1; 
        }
        else if (cur.type == T_LBRACK) {
             printf("[");
             expect_val = 1;
        }
        else if (cur.type == T_RBRACK) {
             printf("]");
             expect_val = 0; // <--- FIX: Closing bracket means we just finished a value
        }
        else if (cur.type == T_RPAREN) {
             printf(")");
             paren--;
             expect_val = 0;
        }
		else if (cur.type == T_AND || cur.type == T_OR) {
            printf("%s ", cur.val);
            expect_val = 1; // We need something after the '&&'
        }
        else if (cur.type == T_BANG) {
            printf("!"); // Not operator doesn't need a space
            expect_val = 1;
        }
		else if (cur.type == T_COMMA) {
            printf(", ");
            expect_val = 1; // We definitely expect another value after a comma
        }
	else if (cur.val) {
            printf("%s ", cur.val);
            
            // Determine if this 'IDENT' is actually a comparison/assignment operator
            int is_sticky_op = (strcmp(cur.val, "<=") == 0 || strcmp(cur.val, ">=") == 0 || 
                               strcmp(cur.val, "==") == 0 || strcmp(cur.val, "!=") == 0 ||
                               strcmp(cur.val, "=") == 0);

            // If it's a normal variable, we don't expect another value immediately (expect_val = 0)
            // If it's a sticky operator, we MUST expect another value (expect_val = 1)
            if (cur.type == T_IDENT && !is_sticky_op) {
                expect_val = 0;
            } else {
                expect_val = 1;
            }
        }
        adv(l);
    }
}

/* =========================
   Statements
   ========================= */

void parse_stmt(Lexer* l) {
    if (cur.type == T_EOF) return;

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
            if (cur.type == T_RBRACE) adv(l);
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
                if (cur.type == T_RBRACE) adv(l);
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
        if (cur.type == T_LPAREN) adv(l);
        
        // Part 1: Init
        if (cur.type == T_IDENT && strcmp(cur.val, "v") == 0) {
            adv(l); if (cur.type == T_LPAREN) adv(l);
            char* name = xstrdup(cur.val); adv(l);
            if (cur.type == T_COLON) adv(l);
            char* type = xstrdup(cur.val); adv(l);
            if (cur.type == T_RPAREN) adv(l);
            printf("int32_t %s", name);
            if (cur.type == T_EQUAL) { printf(" = "); adv(l); emit_expr(l); }
            free(name); free(type);
        } else {
            emit_expr(l);
        }
        
        printf("; "); 
        if (cur.type == T_COMMA) adv(l); 
        
        // Part 2: Condition
        emit_expr(l); 
        printf("; ");
        if (cur.type == T_COMMA) adv(l);
        
        // Part 3: Step
        emit_expr(l); 
        if (cur.type == T_RPAREN) adv(l);
        printf(") "); // Close the for header

        // Body Handling
        if (cur.type == T_LBRACE) {
            printf("{\n");
            adv(l); 
            while (cur.type != T_RBRACE && cur.type != T_EOF) {
                parse_stmt(l);
            }
            printf("    }\n");
            if (cur.type == T_RBRACE) adv(l);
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
            if (cur.type == T_RBRACE) adv(l);
        } else {
            parse_stmt(l);
        }
        return; 
    }

    /* 4. Variable declaration */
    if (cur.type == T_IDENT && strcmp(cur.val, "v") == 0) {
        adv(l); 
        if (cur.type == T_LPAREN) adv(l);
        char* name = xstrdup(cur.val); adv(l);
        if (cur.type == T_COLON) adv(l);
        char* type = xstrdup(cur.val); adv(l);
        if (cur.type == T_RPAREN) adv(l);
        
        if (!strcmp(type, "int")) printf("    int32_t %s", name);
        else if (!strcmp(type, "string")) printf("    cli_string %s", name);
        else printf("    %s %s", type, name);
        
        if (cur.type == T_EQUAL) {
            printf(" = ");
            adv(l);
            emit_expr(l);
        }
        printf(";\n");
        free(name); free(type);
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
        char* name = xstrdup(cur.val);
        adv(l);
        if (cur.type == T_DOT || cur.type == T_ARROW) {
            printf("    %s->%s", name, cur.val);
            adv(l);
        } else {
            if (!strcmp(name, "pl")) printf("    pl_s");
            else printf("    %s", name);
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

int main(int argc, char** argv) {
    if (argc < 2) return 1;

    FILE* f = fopen(argv[1], "rb");
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    char* src = malloc(sz + 1);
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
                char* name = xstrdup(cur.val); adv(&l);
                printf("typedef struct {\n");
                if (cur.type == T_LBRACE) adv(&l);
                while (cur.type != T_RBRACE && cur.type != T_EOF) {
                    if (cur.type == T_IDENT && strcmp(cur.val, "v") == 0) {
                        adv(&l); if (cur.type == T_LPAREN) adv(&l);
                        char* field = xstrdup(cur.val); adv(&l);
                        if (cur.type == T_COLON) adv(&l);
                        char* type = xstrdup(cur.val); adv(&l);
                        if (cur.type == T_RPAREN) adv(&l);
                        if (!strcmp(type, "int")) printf("    int32_t %s;\n", field);
                        else printf("    cli_string %s;\n", field);
                        free(field); free(type);
                    } else adv(&l);
                }
                printf("} %s;\n\n", name);
                if (cur.type == T_RBRACE) adv(&l);
                free(name);
            }
            else if (cur.type == T_IDENT && strcmp(cur.val, "f") == 0) {
                adv(&l);
                char* fname = xstrdup(cur.val); adv(&l);
                if (strcmp(fname, "main") == 0) printf("int main");
                else printf("int32_t %s", fname);
                if (cur.type == T_LPAREN) {
                    printf("("); adv(&l);
                    while (cur.type != T_RPAREN && cur.type != T_EOF) {
                        if (cur.type == T_IDENT) {
                            char* pname = xstrdup(cur.val); adv(&l);
                            if (cur.type == T_COLON) adv(&l);
                            int is_ptr = 0;
                            if (cur.type == T_STAR) { is_ptr = 1; adv(&l); }
                            char* ptype = xstrdup(cur.val); adv(&l);
                            if (!strcmp(ptype, "int")) printf("int32_t %s%s", is_ptr ? "*" : "", pname);
                            else printf("%s %s%s", ptype, is_ptr ? "*" : "", pname);
                            free(pname); free(ptype);
                        } else if (cur.type == T_COMMA) { printf(", "); adv(&l); }
                        else adv(&l);
                    }
                    if (cur.type == T_RPAREN) { printf(")"); adv(&l); }
                }
                free(fname);
            }
        } 
        else if (cur.type == T_LBRACE) { printf(" {\n"); adv(&l); }
        else if (cur.type == T_RBRACE) { printf("}\n\n"); adv(&l); }
        else {
            parse_stmt(&l);
        }
    }

    free(src);
    return 0;
}
