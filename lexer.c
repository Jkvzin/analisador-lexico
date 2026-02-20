#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

// Token Types
typedef enum {
    TOKEN_KEYWORD,
    TOKEN_IDENTIFIER,
    TOKEN_INTEGER,
    TOKEN_FLOAT,
    TOKEN_STRING,
    TOKEN_OPERATOR,
    TOKEN_DELIMITER,
    TOKEN_EOF,
    TOKEN_UNKNOWN // For error handling
} TokenType;

// Token Structure
typedef struct {
    TokenType type;
    char *lexeme;
    int line;
    int column;
} Token;

// Dynamic Token List
typedef struct {
    Token *tokens;
    size_t count;
    size_t capacity;
} TokenList;

// Lexer State
typedef struct {
    const char *source;
    size_t pos;
    size_t len;
    int line;
    int column;
} LexerState;

// Function Prototypes
void init_token_list(TokenList *list);
void add_token(TokenList *list, TokenType type, const char *lexeme, int line, int column);
void free_token_list(TokenList *list);
TokenList tokenize(const char *source);
const char* token_type_to_string(TokenType type);
void print_tokens(const TokenList *list);
char* my_strdup(const char *s);

// Helper Prototypes
char peek(LexerState *lexer);
char peek_next(LexerState *lexer);
char advance(LexerState *lexer);
bool match(LexerState *lexer, char expected);
bool is_keyword(const char *lexeme);

char* read_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Error opening file");
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);

    char *buffer = malloc(length + 1);
    if (!buffer) {
        fprintf(stderr, "Memory allocation failed for file buffer.\n");
        fclose(file);
        return NULL;
    }

    size_t read_bytes = fread(buffer, 1, length, file);
    buffer[read_bytes] = '\0';
    fclose(file);
    return buffer;
}

int main(int argc, char *argv[]) {
    char *file_content = NULL;
    const char *source_code = NULL;

    if (argc > 1) {
        file_content = read_file(argv[1]);
        if (!file_content) {
            return 1;
        }
        source_code = file_content;
        printf("Processing file: %s\n", argv[1]);
    } else {
        // Comprehensive test case
        source_code =
            "programa exemplo_lexer\n"
            "  inteiro x = 10;\n"
            "  flutuante y = 3.14;\n"
            "  flutuante z = 1e-5;\n" // Scientific notation test
            "  /* Comentario\n"
            "     de bloco */\n"
            "  se (x >= 5 && z != 0.0) entao\n" // Multi-char operators
            "    escreval(\"Ola \\\"Mundo\\\"!\");\n" // String escape test
            "  senao\n"
            "    // Single line comment\n"
            "    x = x + 1;\n"
            "  fimse\n"
            "  @InvalidChar\n" // Error handling test
            "fim\n";
        printf("Processing hardcoded test case:\n");
    }

    printf("--------------------------------------------------\n");
    // printf("%s\n", source_code); // Optional: print source code

    TokenList tokens = tokenize(source_code);
    print_tokens(&tokens);
    free_token_list(&tokens);

    if (file_content) {
        free(file_content);
    }

    return 0;
}

// Implementations
void init_token_list(TokenList *list) {
    list->tokens = NULL;
    list->count = 0;
    list->capacity = 0;
}

void add_token(TokenList *list, TokenType type, const char *lexeme, int line, int column) {
    if (list->count >= list->capacity) {
        list->capacity = (list->capacity == 0) ? 10 : list->capacity * 2;
        list->tokens = realloc(list->tokens, list->capacity * sizeof(Token));
        if (list->tokens == NULL) {
            fprintf(stderr, "Memory allocation failed for token list.\n");
            exit(1);
        }
    }

    Token *token = &list->tokens[list->count];
    token->type = type;
    token->lexeme = my_strdup(lexeme); // Duplicate the string
    if (token->lexeme == NULL) {
        fprintf(stderr, "Memory allocation failed for token lexeme.\n");
        exit(1);
    }
    token->line = line;
    token->column = column;

    list->count++;
}

void free_token_list(TokenList *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->tokens[i].lexeme);
    }
    free(list->tokens);
    list->tokens = NULL;
    list->count = 0;
    list->capacity = 0;
}

char* my_strdup(const char *s) {
    if (s == NULL) return NULL;
    size_t len = strlen(s) + 1;
    char *copy = malloc(len);
    if (copy) {
        memcpy(copy, s, len);
    }
    return copy;
}

// Keywords List
static const char *keywords[] = {
    "programa", "inicio", "fim", "inteiro", "flutuante", "se", "entao",
    "senao", "fimse", "para", "de", "ate", "passo", "faca", "fimpara",
    "enquanto", "fimenquanto", "e", "ou", "nao", "leia", "escreva",
    "escreval", "procedimento", "retorna", "vazio", "div", NULL
};

bool is_keyword(const char *lexeme) {
    for (int i = 0; keywords[i] != NULL; i++) {
        if (strcmp(lexeme, keywords[i]) == 0) {
            return true;
        }
    }
    return false;
}

char peek(LexerState *lexer) {
    if (lexer->pos >= lexer->len) return '\0';
    return lexer->source[lexer->pos];
}

char peek_next(LexerState *lexer) {
    if (lexer->pos + 1 >= lexer->len) return '\0';
    return lexer->source[lexer->pos + 1];
}

char advance(LexerState *lexer) {
    if (lexer->pos >= lexer->len) return '\0';
    char current = lexer->source[lexer->pos];
    lexer->pos++;

    if (current == '\n') {
        lexer->line++;
        lexer->column = 1;
    } else {
        lexer->column++;
    }
    return current;
}

bool match(LexerState *lexer, char expected) {
    if (peek(lexer) == expected) {
        advance(lexer);
        return true;
    }
    return false;
}

TokenList tokenize(const char *source) {
    TokenList list;
    init_token_list(&list);

    LexerState lexer;
    lexer.source = source;
    lexer.pos = 0;
    lexer.len = strlen(source);
    lexer.line = 1;
    lexer.column = 1;

    while (peek(&lexer) != '\0') {
        char c = peek(&lexer);
        int start_line = lexer.line;
        int start_col = lexer.column;

        // Whitespace
        if (isspace((unsigned char)c)) {
            advance(&lexer);
            continue;
        }

        // Comments
        if (c == '/' && peek_next(&lexer) == '/') {
            // Single-line comment
            while (peek(&lexer) != '\n' && peek(&lexer) != '\0') {
                advance(&lexer);
            }
            continue;
        }
        if (c == '/' && peek_next(&lexer) == '*') {
            // Multi-line comment
            advance(&lexer); // consume /
            advance(&lexer); // consume *
            while (peek(&lexer) != '\0') {
                if (peek(&lexer) == '*' && peek_next(&lexer) == '/') {
                    advance(&lexer); // consume *
                    advance(&lexer); // consume /
                    break;
                }
                advance(&lexer);
            }
            continue;
        }

        // Identifiers and Keywords
        if (isalpha((unsigned char)c) || c == '_') {
            size_t start_pos = lexer.pos;
            while (isalnum((unsigned char)peek(&lexer)) || peek(&lexer) == '_') {
                advance(&lexer);
            }
            size_t length = lexer.pos - start_pos;
            char *lexeme = malloc(length + 1);
            strncpy(lexeme, lexer.source + start_pos, length);
            lexeme[length] = '\0';

            TokenType type = is_keyword(lexeme) ? TOKEN_KEYWORD : TOKEN_IDENTIFIER;
            add_token(&list, type, lexeme, start_line, start_col);
            free(lexeme);
            continue;
        }

        // Numbers (Integer and Float)
        if (isdigit((unsigned char)c)) {
            size_t start_pos = lexer.pos;
            bool is_float = false;

            while (isdigit((unsigned char)peek(&lexer))) {
                advance(&lexer);
            }

            // Check for decimal point
            if (peek(&lexer) == '.') {
                is_float = true;
                advance(&lexer); // consume .
                while (isdigit((unsigned char)peek(&lexer))) {
                    advance(&lexer);
                }
            }

            // Check for scientific notation
            if (peek(&lexer) == 'e' || peek(&lexer) == 'E') {
                is_float = true;
                advance(&lexer); // consume e/E
                if (peek(&lexer) == '+' || peek(&lexer) == '-') {
                    advance(&lexer);
                }
                while (isdigit((unsigned char)peek(&lexer))) {
                    advance(&lexer);
                }
            }

            size_t length = lexer.pos - start_pos;
            char *lexeme = malloc(length + 1);
            strncpy(lexeme, lexer.source + start_pos, length);
            lexeme[length] = '\0';

            add_token(&list, is_float ? TOKEN_FLOAT : TOKEN_INTEGER, lexeme, start_line, start_col);
            free(lexeme);
            continue;
        }

        // Strings
        if (c == '"') {
            size_t start_pos = lexer.pos;
            advance(&lexer); // consume opening quote
            while (peek(&lexer) != '"' && peek(&lexer) != '\0') {
                if (peek(&lexer) == '\\') {
                    advance(&lexer); // consume backslash
                }
                advance(&lexer);
            }

            if (peek(&lexer) == '"') {
                advance(&lexer); // consume closing quote
                size_t length = lexer.pos - start_pos;
                char *lexeme = malloc(length + 1);
                strncpy(lexeme, lexer.source + start_pos, length);
                lexeme[length] = '\0';
                add_token(&list, TOKEN_STRING, lexeme, start_line, start_col);
                free(lexeme);
            } else {
                fprintf(stderr, "Error: Unterminated string at line %d, column %d\n", start_line, start_col);
            }
            continue;
        }

        // Operators and Delimiters
        // Check for multi-char operators first
        // Logical/Relational: ==, !=, <=, >=, &&, ||
        // Arithmetic/Assignment: =, +, -, *, /
        // Delimiters: (, ), {, }, ,, ;
        // <, >

        bool handled = false;
        char next = peek_next(&lexer);

        // Multi-character checks
        if ((c == '=' && next == '=') ||
            (c == '!' && next == '=') ||
            (c == '<' && next == '=') ||
            (c == '>' && next == '=') ||
            (c == '&' && next == '&') ||
            (c == '|' && next == '|')) {

            char lexeme[3] = {c, next, '\0'};
            add_token(&list, TOKEN_OPERATOR, lexeme, start_line, start_col);
            advance(&lexer);
            advance(&lexer);
            handled = true;
        } else {
            // Single-character checks
            char lexeme[2] = {c, '\0'};
            TokenType type = TOKEN_UNKNOWN;

            switch (c) {
                case '+': case '-': case '*': case '/': case '=':
                case '<': case '>':
                    type = TOKEN_OPERATOR;
                    break;
                case '(': case ')': case '{': case '}': case ',': case ';':
                    type = TOKEN_DELIMITER;
                    break;
            }

            if (type != TOKEN_UNKNOWN) {
                add_token(&list, type, lexeme, start_line, start_col);
                advance(&lexer);
                handled = true;
            }
        }

        if (handled) continue;

        // If we reached here, it's an unknown character (error)
        fprintf(stderr, "Error: Unknown character '%c' at line %d, column %d\n", c, start_line, start_col);
        advance(&lexer);
    }

    add_token(&list, TOKEN_EOF, "EOF", lexer.line, lexer.column);

    return list;
}

const char* token_type_to_string(TokenType type) {
    switch (type) {
        case TOKEN_KEYWORD: return "KEYWORD";
        case TOKEN_IDENTIFIER: return "IDENTIFIER";
        case TOKEN_INTEGER: return "INTEGER";
        case TOKEN_FLOAT: return "FLOAT";
        case TOKEN_STRING: return "STRING";
        case TOKEN_OPERATOR: return "OPERATOR";
        case TOKEN_DELIMITER: return "DELIMITER";
        case TOKEN_EOF: return "EOF";
        case TOKEN_UNKNOWN: return "UNKNOWN";
        default: return "UNKNOWN";
    }
}

void print_tokens(const TokenList *list) {
    printf("%-10s %-10s %-15s %s\n", "Line", "Column", "Type", "Lexeme");
    printf("--------------------------------------------------\n");
    for (size_t i = 0; i < list->count; i++) {
        Token t = list->tokens[i];
        printf("%-10d %-10d %-15s %s\n", t.line, t.column, token_type_to_string(t.type), t.lexeme);
    }
}
