#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Token Types
typedef enum {
    TOKEN_KEYWORD,
    TOKEN_IDENTIFIER,
    TOKEN_NUMBER,
    TOKEN_STRING,
    TOKEN_OPERATOR,
    TOKEN_DELIMITER,
    TOKEN_ERROR,
    TOKEN_EOF
} TokenType;

// Token Structure
typedef struct {
    TokenType type;
    char *value;
    int line;
    int column;
} Token;

// Token List Structure (Dynamic Array)
typedef struct {
    Token *tokens;
    size_t count;
    size_t capacity;
} TokenList;

// Keywords List
const char *KEYWORDS[] = {
    "programa", "inicio", "fim", "inteiro", "flutuante", "se", "entao", "senao", "fimse",
    "para", "de", "ate", "passo", "faca", "fimpara", "enquanto", "fimenquanto",
    "e", "ou", "nao", "leia", "escreva", "escreval", "procedimento", "retorna", "vazio", "div",
    NULL // Sentinel
};

// Function Prototypes
void init_token_list(TokenList *list);
void add_token(TokenList *list, TokenType type, const char *value, int line, int column);
void free_tokens(TokenList *list);
TokenList scan_tokens(const char *source);
char *read_file(const char *filename);
const char *get_token_type_name(TokenType type);

// Initialize the token list
void init_token_list(TokenList *list) {
    list->tokens = NULL;
    list->count = 0;
    list->capacity = 0;
}

// Add a token to the list (handles dynamic resizing)
void add_token(TokenList *list, TokenType type, const char *value, int line, int column) {
    if (list->count >= list->capacity) {
        size_t new_capacity = (list->capacity == 0) ? 8 : list->capacity * 2;
        Token *new_tokens = realloc(list->tokens, new_capacity * sizeof(Token));
        if (!new_tokens) {
            fprintf(stderr, "Error: Memory allocation failed for token list.\n");
            exit(EXIT_FAILURE);
        }
        list->tokens = new_tokens;
        list->capacity = new_capacity;
    }

    list->tokens[list->count].type = type;
    list->tokens[list->count].value = strdup(value); // Copy the value string
    if (!list->tokens[list->count].value) {
        fprintf(stderr, "Error: Memory allocation failed for token value.\n");
        exit(EXIT_FAILURE);
    }
    list->tokens[list->count].line = line;
    list->tokens[list->count].column = column;
    list->count++;
}

// Free all memory associated with the token list
void free_tokens(TokenList *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->tokens[i].value);
    }
    free(list->tokens);
    list->tokens = NULL;
    list->count = 0;
    list->capacity = 0;
}

// Read the entire file into a dynamically allocated string
char *read_file(const char *filename) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        fprintf(stderr, "Error: Could not open file '%s'.\n", filename);
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (length < 0) {
        fclose(file);
        return NULL;
    }

    char *buffer = malloc(length + 1);
    if (!buffer) {
        fclose(file);
        fprintf(stderr, "Error: Memory allocation failed for file buffer.\n");
        exit(EXIT_FAILURE);
    }

    size_t read_length = fread(buffer, 1, length, file);
    buffer[read_length] = '\0';
    fclose(file);
    return buffer;
}

// Helper to get string representation of token type
const char *get_token_type_name(TokenType type) {
    switch (type) {
        case TOKEN_KEYWORD: return "KEYWORD";
        case TOKEN_IDENTIFIER: return "IDENTIFIER";
        case TOKEN_NUMBER: return "NUMBER";
        case TOKEN_STRING: return "STRING";
        case TOKEN_OPERATOR: return "OPERATOR";
        case TOKEN_DELIMITER: return "DELIMITER";
        case TOKEN_ERROR: return "ERROR";
        case TOKEN_EOF: return "EOF";
        default: return "UNKNOWN";
    }
}

// Check if a string is a keyword
int is_keyword(const char *str) {
    for (int i = 0; KEYWORDS[i] != NULL; i++) {
        if (strcmp(str, KEYWORDS[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

// Main Scanner Logic
TokenList scan_tokens(const char *source) {
    TokenList tokens;
    init_token_list(&tokens);

    int line = 1;
    int column = 1;
    const char *current = source;

    while (*current != '\0') {
        const char *start = current;
        int start_column = column;
        char c = *current;

        // Whitespace
        if (isspace(c)) {
            if (c == '\n') {
                line++;
                column = 1;
            } else {
                column++;
            }
            current++;
            continue;
        }

        // Comments
        if (c == '/') {
            if (*(current + 1) == '/') {
                // Single-line comment: // ...
                while (*current != '\n' && *current != '\0') {
                    current++;
                    // column is not tracked strictly inside comments as we ignore them,
                    // but we must reset on newline if we hit it.
                    // Actually, let's just loop until newline.
                }
                // We do NOT consume the newline here, so the next iteration handles it (increments line).
                // column tracking inside ignored comment is irrelevant until newline resets it.
                continue;
            } else if (*(current + 1) == '*') {
                // Block comment: /* ... */
                current += 2;
                column += 2;
                while (*current != '\0') {
                    if (*current == '*' && *(current + 1) == '/') {
                        current += 2;
                        column += 2;
                        break;
                    }
                    if (*current == '\n') {
                        line++;
                        column = 1;
                    } else {
                        column++;
                    }
                    current++;
                }
                continue;
            }
        }

        // Strings
        if (c == '"') {
            current++;
            column++;

            // We need a buffer to store the parsed string (handling escapes)
            // Worst case size is same as source remainder
            size_t max_len = strlen(current) + 1;
            char *buffer = malloc(max_len);
            int buf_idx = 0;

            while (*current != '"' && *current != '\0') {
                if (*current == '\n') {
                    line++;
                    column = 1;
                }

                if (*current == '\\') {
                    // Escape sequence
                    current++;
                    column++;
                    if (*current == 'n') buffer[buf_idx++] = '\n';
                    else if (*current == 't') buffer[buf_idx++] = '\t';
                    else if (*current == '"') buffer[buf_idx++] = '"';
                    else if (*current == '\\') buffer[buf_idx++] = '\\';
                    else {
                         // Unknown escape, just keep as is
                         buffer[buf_idx++] = '\\';
                         buffer[buf_idx++] = *current;
                    }
                } else {
                    buffer[buf_idx++] = *current;
                }
                current++;
                column++;
            }

            if (*current == '"') {
                buffer[buf_idx] = '\0';
                add_token(&tokens, TOKEN_STRING, buffer, line, start_column);
                free(buffer);
                current++;
                column++;
            } else {
                // Unterminated string
                add_token(&tokens, TOKEN_ERROR, "Unterminated string", line, start_column);
                free(buffer);
            }
            continue;
        }

        // Numbers
        if (isdigit(c)) {
            // Integer part
            const char *num_start = current;
            while (isdigit(*current)) {
                current++;
                column++;
            }

            // Fraction part
            if (*current == '.' && isdigit(*(current + 1))) {
                current++; // Consume .
                column++;
                while (isdigit(*current)) {
                    current++;
                    column++;
                }
            }

            // Scientific notation
            if ((*current == 'e' || *current == 'E') &&
                (isdigit(*(current + 1)) ||
                 ((*(current + 1) == '+' || *(current + 1) == '-') && isdigit(*(current + 2))))) {

                current++; // Consume e/E
                column++;

                if (*current == '+' || *current == '-') {
                    current++;
                    column++;
                }

                while (isdigit(*current)) {
                    current++;
                    column++;
                }
            }

            // Create token
            int len = current - num_start;
            char *val = malloc(len + 1);
            strncpy(val, num_start, len);
            val[len] = '\0';
            add_token(&tokens, TOKEN_NUMBER, val, line, start_column);
            free(val);
            continue;
        }

        // Identifiers and Keywords
        if (isalpha(c) || c == '_') {
            const char *id_start = current;
            while (isalnum(*current) || *current == '_') {
                current++;
                column++;
            }

            int len = current - id_start;
            char *val = malloc(len + 1);
            strncpy(val, id_start, len);
            val[len] = '\0';

            if (is_keyword(val)) {
                add_token(&tokens, TOKEN_KEYWORD, val, line, start_column);
            } else {
                add_token(&tokens, TOKEN_IDENTIFIER, val, line, start_column);
            }
            free(val);
            continue;
        }

        // Operators and Delimiters
        // Lookahead for multi-char operators: ==, !=, <=, >=, &&, ||

        // Logical Operators (&&, ||)
        if (c == '&' && *(current + 1) == '&') {
            add_token(&tokens, TOKEN_OPERATOR, "&&", line, start_column);
            current += 2; column += 2; continue;
        }
        if (c == '|' && *(current + 1) == '|') {
            add_token(&tokens, TOKEN_OPERATOR, "||", line, start_column);
            current += 2; column += 2; continue;
        }

        // Comparison/Assignment Operators (==, !=, <=, >=, =, <, >, !)
        if (c == '=' && *(current + 1) == '=') {
            add_token(&tokens, TOKEN_OPERATOR, "==", line, start_column);
            current += 2; column += 2; continue;
        }
        if (c == '!' && *(current + 1) == '=') {
            add_token(&tokens, TOKEN_OPERATOR, "!=", line, start_column);
            current += 2; column += 2; continue;
        }
        if (c == '<' && *(current + 1) == '=') {
            add_token(&tokens, TOKEN_OPERATOR, "<=", line, start_column);
            current += 2; column += 2; continue;
        }
        if (c == '>' && *(current + 1) == '=') {
            add_token(&tokens, TOKEN_OPERATOR, ">=", line, start_column);
            current += 2; column += 2; continue;
        }

        // Single char operators
        if (strchr("+-*/=<>!", c)) {
            char op[2] = {c, '\0'};
            add_token(&tokens, TOKEN_OPERATOR, op, line, start_column);
            current++; column++; continue;
        }

        // Delimiters
        if (strchr("(){}[];,", c)) {
            char del[2] = {c, '\0'};
            add_token(&tokens, TOKEN_DELIMITER, del, line, start_column);
            current++; column++; continue;
        }

        // Error (Unknown character)
        char err_val[2] = {c, '\0'};
        add_token(&tokens, TOKEN_ERROR, err_val, line, start_column);
        current++;
        column++;
    }

    // End of File
    add_token(&tokens, TOKEN_EOF, "EOF", line, column);

    return tokens;
}

int main(int argc, char *argv[]) {
    char *source = NULL;

    if (argc > 1) {
        source = read_file(argv[1]);
        if (!source) {
            return EXIT_FAILURE;
        }
    } else {
        // Default test string
        const char *default_code =
            "programa teste\n"
            "inicio\n"
            "  inteiro x = 10;\n"
            "  flutuante y = 3.14;\n"
            "  se (x > 5) entao\n"
            "    escreva(\"Maior que 5\");\n"
            "  fimse\n"
            "fim";
        source = strdup(default_code);
        if (!source) {
            fprintf(stderr, "Error: Memory allocation failed for default source.\n");
            return EXIT_FAILURE;
        }
    }

    TokenList tokens = scan_tokens(source);

    printf("%-20s %-15s %s\n", "LOCATION", "TYPE", "VALUE");
    printf("------------------------------------------------------------\n");

    for (size_t i = 0; i < tokens.count; i++) {
        Token t = tokens.tokens[i];
        if (t.type == TOKEN_EOF) {
            // Optional: Print EOF or just break.
            // Requirement says "Iterate ... without generating tokens for them" for whitespace/comments.
            // EOF is useful to signal end. Let's print it.
             char location[32];
            snprintf(location, sizeof(location), "[LINE: %02d, COL: %02d]", t.line, t.column);
             printf("%-20s %-15s \"%s\"\n",
               location,
               get_token_type_name(t.type),
               t.value);
            break;
        }

        char location[32];
        snprintf(location, sizeof(location), "[LINE: %02d, COL: %02d]", t.line, t.column);

        printf("%-20s %-15s \"%s\"\n",
               location,
               get_token_type_name(t.type),
               t.value);
    }

    free_tokens(&tokens);
    free(source);

    return EXIT_SUCCESS;
}
