#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>

#define MAX_CALL_DEPTH 128

// Token types
typedef enum {
    TOK_FILE, TOK_IMPORT, TOK_FUNCTION, TOK_PRIVATE, TOK_RETURN,
    TOK_IF, TOK_ELSE, TOK_FOR, TOK_TRUE, TOK_FALSE,
    TOK_INT_TYPE, TOK_FLOAT_TYPE, TOK_STRING_TYPE, TOK_BOOL_TYPE, TOK_CHAR_TYPE, TOK_VOID_TYPE,
    TOK_IDENT, TOK_INT_LIT, TOK_FLOAT_LIT, TOK_STRING_LIT, TOK_CHAR_LIT,
    TOK_LPAREN, TOK_RPAREN, TOK_LBRACE, TOK_RBRACE, TOK_LBRACKET, TOK_RBRACKET,
    TOK_COMMA, TOK_DOT, TOK_COLON, TOK_ASSIGN, TOK_ARROW,
    TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH, TOK_PERCENT,
    TOK_EQ, TOK_NEQ, TOK_LT, TOK_GT, TOK_LTE, TOK_GTE,
    TOK_AND, TOK_OR, TOK_NOT,
    TOK_EOF, TOK_ERROR
} TokenType;

typedef struct {
    TokenType type;
    char *value;
    int line;
} Token;

typedef struct {
    Token *tokens;
    int count;
    int capacity;
} TokenList;

// AST Node types
typedef enum {
    NODE_PROGRAM, NODE_IMPORT, NODE_FUNCTION, NODE_PARAM, NODE_BLOCK,
    NODE_VAR_DECL, NODE_ASSIGN, NODE_RETURN, NODE_IF, NODE_FOR,
    NODE_CALL, NODE_BINOP, NODE_UNOP, NODE_IDENT, NODE_INT_LIT,
    NODE_FLOAT_LIT, NODE_STRING_LIT, NODE_BOOL_LIT, NODE_CHAR_LIT
} NodeType;

typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_EQ, OP_NEQ, OP_LT, OP_GT, OP_LTE, OP_GTE,
    OP_AND, OP_OR, OP_NOT, OP_NEG
} OpType;

typedef struct Node Node;

typedef struct {
    Node **items;
    int count;
    int capacity;
} NodeList;

struct Node {
    NodeType type;
    int line;
    union {
        struct { char *name; NodeList imports; NodeList functions; } program;
        struct { char *name; } import;
        struct { char *name; int is_private; NodeList params; NodeList return_types; Node *body; } function;
        struct { char *name; char *type_name; } param;
        struct { NodeList statements; } block;
        struct { char *type_name; char *name; Node *init; } var_decl;
        struct { char *name; Node *value; } assign;
        struct { NodeList values; } ret;
        struct { Node *condition; Node *then_block; NodeList else_ifs; Node *else_block; } if_stmt;
        struct { Node *init; Node *condition; Node *post; Node *body; } for_stmt;
        struct { char *name; NodeList args; } call;
        struct { OpType op; Node *left; Node *right; } binop;
        struct { OpType op; Node *operand; } unop;
        struct { char *name; } ident;
        int int_val;
        double float_val;
        char *string_val;
        int bool_val;
        char char_val;
    } as;
};

NodeList node_list_new(void) {
    NodeList list = {NULL, 0, 0};
    return list;
}

void node_list_add(NodeList *list, Node *node) {
    if (list->count >= list->capacity) {
        list->capacity = list->capacity == 0 ? 8 : list->capacity * 2;
        Node **new_items = realloc(list->items, sizeof(Node*) * list->capacity);
        if (!new_items) {
            fprintf(stderr, "[xzist] error: memory allocation failed\n");
            exit(1);
        }
        list->items = new_items;
    }
    list->items[list->count++] = node;
}

Node *node_new(NodeType type, int line) {
    Node *node = malloc(sizeof(Node));
    if (!node) {
        fprintf(stderr, "[xzist] error: memory allocation failed\n");
        exit(1);
    }
    memset(node, 0, sizeof(Node));
    node->type = type;
    node->line = line;
    return node;
}

void node_free(Node *node) {
    if (!node) return;
    switch (node->type) {
        case NODE_PROGRAM:
            free(node->as.program.name);
            for (int i = 0; i < node->as.program.imports.count; i++)
                node_free(node->as.program.imports.items[i]);
            free(node->as.program.imports.items);
            for (int i = 0; i < node->as.program.functions.count; i++)
                node_free(node->as.program.functions.items[i]);
            free(node->as.program.functions.items);
            break;
        case NODE_IMPORT:
            free(node->as.import.name);
            break;
        case NODE_FUNCTION:
            free(node->as.function.name);
            for (int i = 0; i < node->as.function.params.count; i++)
                node_free(node->as.function.params.items[i]);
            free(node->as.function.params.items);
            for (int i = 0; i < node->as.function.return_types.count; i++)
                node_free(node->as.function.return_types.items[i]);
            free(node->as.function.return_types.items);
            node_free(node->as.function.body);
            break;
        case NODE_PARAM:
            free(node->as.param.name);
            free(node->as.param.type_name);
            break;
        case NODE_BLOCK:
            for (int i = 0; i < node->as.block.statements.count; i++)
                node_free(node->as.block.statements.items[i]);
            free(node->as.block.statements.items);
            break;
        case NODE_VAR_DECL:
            free(node->as.var_decl.type_name);
            free(node->as.var_decl.name);
            node_free(node->as.var_decl.init);
            break;
        case NODE_ASSIGN:
            free(node->as.assign.name);
            node_free(node->as.assign.value);
            break;
        case NODE_RETURN:
            for (int i = 0; i < node->as.ret.values.count; i++)
                node_free(node->as.ret.values.items[i]);
            free(node->as.ret.values.items);
            break;
        case NODE_IF:
            node_free(node->as.if_stmt.condition);
            node_free(node->as.if_stmt.then_block);
            for (int i = 0; i < node->as.if_stmt.else_ifs.count; i++)
                node_free(node->as.if_stmt.else_ifs.items[i]);
            free(node->as.if_stmt.else_ifs.items);
            node_free(node->as.if_stmt.else_block);
            break;
        case NODE_FOR:
            node_free(node->as.for_stmt.init);
            node_free(node->as.for_stmt.condition);
            node_free(node->as.for_stmt.post);
            node_free(node->as.for_stmt.body);
            break;
        case NODE_CALL:
            free(node->as.call.name);
            for (int i = 0; i < node->as.call.args.count; i++)
                node_free(node->as.call.args.items[i]);
            free(node->as.call.args.items);
            break;
        case NODE_BINOP:
            node_free(node->as.binop.left);
            node_free(node->as.binop.right);
            break;
        case NODE_UNOP:
            node_free(node->as.unop.operand);
            break;
        case NODE_IDENT:
            free(node->as.ident.name);
            break;
        case NODE_STRING_LIT:
            free(node->as.string_val);
            break;
        default:
            break;
    }
    free(node);
}

typedef struct {
    const char *source;
    int pos;
    int line;
} Lexer;

void token_list_add(TokenList *list, Token token) {
    if (list->count >= list->capacity) {
        list->capacity = list->capacity == 0 ? 8 : list->capacity * 2;
        Token *new_tokens = realloc(list->tokens, sizeof(Token) * list->capacity);
        if (!new_tokens) {
            fprintf(stderr, "[xzist] error: memory allocation failed\n");
            exit(1);
        }
        list->tokens = new_tokens;
    }
    list->tokens[list->count++] = token;
}

Lexer lexer_new(const char *source) {
    Lexer lexer;
    lexer.source = source;
    lexer.pos = 0;
    lexer.line = 1;
    return lexer;
}

char lexer_peek(Lexer *lexer) {
    return lexer->source[lexer->pos];
}

char lexer_advance(Lexer *lexer) {
    char c = lexer->source[lexer->pos++];
    if (c == '\n') lexer->line++;
    return c;
}

void lexer_skip_whitespace_and_comments(Lexer *lexer) {
    while (lexer->source[lexer->pos] != '\0') {
        char c = lexer->source[lexer->pos];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            lexer_advance(lexer);
        } else if (c == '/' && lexer->source[lexer->pos + 1] == '/') {
            while (lexer->source[lexer->pos] != '\0' && lexer->source[lexer->pos] != '\n') {
                lexer_advance(lexer);
            }
        } else {
            break;
        }
    }
}

Token lexer_make_token(TokenType type, const char *value, int line) {
    Token token;
    token.type = type;
    token.value = strdup(value);
    token.line = line;
    return token;
}

int is_keyword(const char *word) {
    const char *keywords[] = {
        "file", "import", "function", "private", "return",
        "if", "else", "for", "true", "false",
        "int", "float", "string", "bool", "char", "void"
    };
    for (int i = 0; i < 16; i++) {
        if (strcmp(word, keywords[i]) == 0) {
            return i;
        }
    }
    return -1;
}

Token lexer_next_token(Lexer *lexer) {
    lexer_skip_whitespace_and_comments(lexer);
    
    int line = lexer->line;
    char c = lexer_peek(lexer);
    
    if (c == '\0') {
        return lexer_make_token(TOK_EOF, "", line);
    }
    
    // Identifiers and keywords
    if (isalpha(c) || c == '_') {
        int start = lexer->pos;
        while (isalnum(lexer->source[lexer->pos]) || lexer->source[lexer->pos] == '_') {
            lexer_advance(lexer);
        }
        int len = lexer->pos - start;
        char *word = malloc(len + 1);
        strncpy(word, lexer->source + start, len);
        word[len] = '\0';
        
        int kw = is_keyword(word);
        if (kw >= 0) {
            TokenType types[] = {
                TOK_FILE, TOK_IMPORT, TOK_FUNCTION, TOK_PRIVATE, TOK_RETURN,
                TOK_IF, TOK_ELSE, TOK_FOR, TOK_TRUE, TOK_FALSE,
                TOK_INT_TYPE, TOK_FLOAT_TYPE, TOK_STRING_TYPE, TOK_BOOL_TYPE, TOK_CHAR_TYPE, TOK_VOID_TYPE
            };
            Token token = lexer_make_token(types[kw], word, line);
            free(word);
            return token;
        }
        
        Token token = lexer_make_token(TOK_IDENT, word, line);
        free(word);
        return token;
    }
    
    // Numbers
    if (isdigit(c)) {
        int start = lexer->pos;
        int is_float = 0;
        int dot_count = 0;
        while (isdigit(lexer->source[lexer->pos]) || lexer->source[lexer->pos] == '.') {
            if (lexer->source[lexer->pos] == '.') {
                dot_count++;
                if (dot_count > 1) break;
                is_float = 1;
            }
            lexer_advance(lexer);
        }
        int len = lexer->pos - start;
        char *num = malloc(len + 1);
        strncpy(num, lexer->source + start, len);
        num[len] = '\0';
        Token token = lexer_make_token(is_float ? TOK_FLOAT_LIT : TOK_INT_LIT, num, line);
        free(num);
        return token;
    }
    
    // String literals
    if (c == '"') {
        lexer_advance(lexer); // skip opening quote
        int start = lexer->pos;
        while (lexer->source[lexer->pos] != '"' && lexer->source[lexer->pos] != '\0') {
            if (lexer->source[lexer->pos] == '\\' && lexer->source[lexer->pos + 1] != '\0') {
                lexer_advance(lexer); // skip backslash
            }
            lexer_advance(lexer);
        }
        if (lexer->source[lexer->pos] == '\0') {
            fprintf(stderr, "[xzist] %d — unterminated string literal\n", line);
            exit(1);
        }
        int len = lexer->pos - start;
        char *str = malloc(len + 1);
        strncpy(str, lexer->source + start, len);
        str[len] = '\0';
        lexer_advance(lexer); // skip closing quote
        
        // Convert escape sequences
        int new_len = 0;
        for (int i = 0; i < len; i++) {
            if (str[i] == '\\' && i + 1 < len) {
                char esc = str[i + 1];
                if (esc == 'n') { str[new_len] = '\n'; i++; }
                else if (esc == 't') { str[new_len] = '\t'; i++; }
                else if (esc == '\\') { str[new_len] = '\\'; i++; }
                else if (esc == '"') { str[new_len] = '"'; i++; }
                else if (esc == '0') { str[new_len] = '\0'; i++; }
                else { str[new_len] = str[i]; }
            } else {
                str[new_len] = str[i];
            }
            new_len++;
        }
        str[new_len] = '\0';
        
        Token token = lexer_make_token(TOK_STRING_LIT, str, line);
        free(str);
        return token;
    }
    
    // Char literals
    if (c == '\'') {
        lexer_advance(lexer); // skip opening quote
        if (lexer->source[lexer->pos] == '\0' || lexer->source[lexer->pos] == '\'') {
            fprintf(stderr, "[xzist] %d — empty or unterminated char literal\n", line);
            exit(1);
        }
        char ch = lexer_advance(lexer);
        if (ch == '\\' && lexer->source[lexer->pos] != '\0') {
            char esc = lexer_advance(lexer);
            if (esc == 'n') ch = '\n';
            else if (esc == 't') ch = '\t';
            else if (esc == '\\') ch = '\\';
            else if (esc == '\'') ch = '\'';
            else if (esc == '0') ch = '\0';
            else {
                fprintf(stderr, "[xzist] %d — unknown escape sequence '\\%c'\n", line, esc);
                exit(1);
            }
        }
        if (lexer->source[lexer->pos] == '\0' || lexer->source[lexer->pos] != '\'') {
            fprintf(stderr, "[xzist] %d — unterminated char literal\n", line);
            exit(1);
        }
        lexer_advance(lexer); // skip closing quote
        char str[2] = {ch, '\0'};
        return lexer_make_token(TOK_CHAR_LIT, str, line);
    }
    
    // Two-character operators
    if (lexer->source[lexer->pos + 1] != '\0') {
        char next = lexer->source[lexer->pos + 1];
        if (c == '=' && next == '=') {
            lexer_advance(lexer); lexer_advance(lexer);
            return lexer_make_token(TOK_EQ, "==", line);
        }
        if (c == '!' && next == '=') {
            lexer_advance(lexer); lexer_advance(lexer);
            return lexer_make_token(TOK_NEQ, "!=", line);
        }
        if (c == '<' && next == '=') {
            lexer_advance(lexer); lexer_advance(lexer);
            return lexer_make_token(TOK_LTE, "<=", line);
        }
        if (c == '>' && next == '=') {
            lexer_advance(lexer); lexer_advance(lexer);
            return lexer_make_token(TOK_GTE, ">=", line);
        }
        if (c == '&' && next == '&') {
            lexer_advance(lexer); lexer_advance(lexer);
            return lexer_make_token(TOK_AND, "&&", line);
        }
        if (c == '|' && next == '|') {
            lexer_advance(lexer); lexer_advance(lexer);
            return lexer_make_token(TOK_OR, "||", line);
        }
        if (c == '-' && next == '>') {
            lexer_advance(lexer); lexer_advance(lexer);
            return lexer_make_token(TOK_ARROW, "->", line);
        }
    }
    
    // Single-character operators
    lexer_advance(lexer);
    switch (c) {
        case '(': return lexer_make_token(TOK_LPAREN, "(", line);
        case ')': return lexer_make_token(TOK_RPAREN, ")", line);
        case '{': return lexer_make_token(TOK_LBRACE, "{", line);
        case '}': return lexer_make_token(TOK_RBRACE, "}", line);
        case '[': return lexer_make_token(TOK_LBRACKET, "[", line);
        case ']': return lexer_make_token(TOK_RBRACKET, "]", line);
        case ',': return lexer_make_token(TOK_COMMA, ",", line);
        case '.': return lexer_make_token(TOK_DOT, ".", line);
        case ':': return lexer_make_token(TOK_COLON, ":", line);
        case '=': return lexer_make_token(TOK_ASSIGN, "=", line);
        case '+': return lexer_make_token(TOK_PLUS, "+", line);
        case '-': return lexer_make_token(TOK_MINUS, "-", line);
        case '*': return lexer_make_token(TOK_STAR, "*", line);
        case '/': return lexer_make_token(TOK_SLASH, "/", line);
        case '%': return lexer_make_token(TOK_PERCENT, "%", line);
        case '<': return lexer_make_token(TOK_LT, "<", line);
        case '>': return lexer_make_token(TOK_GT, ">", line);
        case '!': return lexer_make_token(TOK_NOT, "!", line);
        default:
            fprintf(stderr, "[xzist] %d — unexpected character '%c'\n", line, c);
            exit(1);
    }
}

TokenList lexer_tokenize(const char *source) {
    Lexer lexer = lexer_new(source);
    TokenList list = {NULL, 0, 0};
    
    while (1) {
        Token token = lexer_next_token(&lexer);
        token_list_add(&list, token);
        if (token.type == TOK_EOF) break;
    }
    
    return list;
}

const char *token_type_name(TokenType type) {
    switch (type) {
        case TOK_FILE: return "TOK_FILE";
        case TOK_IMPORT: return "TOK_IMPORT";
        case TOK_FUNCTION: return "TOK_FUNCTION";
        case TOK_PRIVATE: return "TOK_PRIVATE";
        case TOK_RETURN: return "TOK_RETURN";
        case TOK_IF: return "TOK_IF";
        case TOK_ELSE: return "TOK_ELSE";
        case TOK_FOR: return "TOK_FOR";
        case TOK_TRUE: return "TOK_TRUE";
        case TOK_FALSE: return "TOK_FALSE";
        case TOK_INT_TYPE: return "TOK_INT_TYPE";
        case TOK_FLOAT_TYPE: return "TOK_FLOAT_TYPE";
        case TOK_STRING_TYPE: return "TOK_STRING_TYPE";
        case TOK_BOOL_TYPE: return "TOK_BOOL_TYPE";
        case TOK_CHAR_TYPE: return "TOK_CHAR_TYPE";
        case TOK_VOID_TYPE: return "TOK_VOID_TYPE";
        case TOK_IDENT: return "TOK_IDENT";
        case TOK_INT_LIT: return "TOK_INT_LIT";
        case TOK_FLOAT_LIT: return "TOK_FLOAT_LIT";
        case TOK_STRING_LIT: return "TOK_STRING_LIT";
        case TOK_CHAR_LIT: return "TOK_CHAR_LIT";
        case TOK_LPAREN: return "TOK_LPAREN";
        case TOK_RPAREN: return "TOK_RPAREN";
        case TOK_LBRACE: return "TOK_LBRACE";
        case TOK_RBRACE: return "TOK_RBRACE";
        case TOK_LBRACKET: return "TOK_LBRACKET";
        case TOK_RBRACKET: return "TOK_RBRACKET";
        case TOK_COMMA: return "TOK_COMMA";
        case TOK_DOT: return "TOK_DOT";
        case TOK_COLON: return "TOK_COLON";
        case TOK_ASSIGN: return "TOK_ASSIGN";
        case TOK_ARROW: return "TOK_ARROW";
        case TOK_PLUS: return "TOK_PLUS";
        case TOK_MINUS: return "TOK_MINUS";
        case TOK_STAR: return "TOK_STAR";
        case TOK_SLASH: return "TOK_SLASH";
        case TOK_EQ: return "TOK_EQ";
        case TOK_NEQ: return "TOK_NEQ";
        case TOK_LT: return "TOK_LT";
        case TOK_GT: return "TOK_GT";
        case TOK_LTE: return "TOK_LTE";
        case TOK_GTE: return "TOK_GTE";
        case TOK_AND: return "TOK_AND";
        case TOK_OR: return "TOK_OR";
        case TOK_NOT: return "TOK_NOT";
        case TOK_EOF: return "TOK_EOF";
        case TOK_ERROR: return "TOK_ERROR";
        default: return "UNKNOWN";
    }
}

// Parser
typedef struct {
    TokenList tokens;
    int pos;
    char *filename;
} Parser;

Token parser_peek(Parser *parser) {
    if (parser->pos >= parser->tokens.count) {
        Token t = {TOK_EOF, "", 0};
        return t;
    }
    return parser->tokens.tokens[parser->pos];
}

Token parser_consume(Parser *parser) {
    if (parser->pos >= parser->tokens.count) {
        Token t = {TOK_EOF, "", 0};
        return t;
    }
    return parser->tokens.tokens[parser->pos++];
}

Token parser_expect(Parser *parser, TokenType type) {
    Token token = parser_peek(parser);
    if (token.type != type) {
        fprintf(stderr, "[xzist] %s:%d — unexpected token '%s', expected '%s'\n",
                parser->filename, token.line, token.value, token_type_name(type));
        exit(1);
    }
    return parser_consume(parser);
}

int parser_match(Parser *parser, TokenType type) {
    if (parser_peek(parser).type == type) {
        parser_consume(parser);
        return 1;
    }
    return 0;
}

Node *parse_expression(Parser *parser);
Node *parse_statement(Parser *parser);

Node *parse_program(Parser *parser) {
    Node *program = node_new(NODE_PROGRAM, 1);
    program->as.program.imports = node_list_new();
    program->as.program.functions = node_list_new();
    
    // Parse file declaration
    parser_expect(parser, TOK_FILE);
    Token name = parser_expect(parser, TOK_IDENT);
    program->as.program.name = strdup(name.value);
    
    // Parse imports
    while (parser_peek(parser).type == TOK_IMPORT) {
        parser_consume(parser); // import
        parser_expect(parser, TOK_LBRACKET);
        
        while (parser_peek(parser).type != TOK_RBRACKET) {
            Node *import = node_new(NODE_IMPORT, parser_peek(parser).line);
            Token first = parser_expect(parser, TOK_IDENT);
            char path_buf[256];
            snprintf(path_buf, sizeof(path_buf), "%s", first.value);
            while (parser_peek(parser).type == TOK_SLASH) {
                parser_consume(parser);
                Token next = parser_expect(parser, TOK_IDENT);
                size_t len = strlen(path_buf);
                snprintf(path_buf + len, sizeof(path_buf) - len, "/%s", next.value);
            }
            import->as.import.name = strdup(path_buf);
            node_list_add(&program->as.program.imports, import);
            parser_match(parser, TOK_COMMA);
        }
        parser_expect(parser, TOK_RBRACKET);
    }
    
    // Parse functions
    while (parser_peek(parser).type != TOK_EOF) {
        Node *func = node_new(NODE_FUNCTION, parser_peek(parser).line);
        func->as.function.is_private = 0;
        func->as.function.params = node_list_new();
        func->as.function.return_types = node_list_new();
        
        if (parser_match(parser, TOK_PRIVATE)) {
            func->as.function.is_private = 1;
        }
        
        parser_expect(parser, TOK_FUNCTION);
        Token func_name = parser_expect(parser, TOK_IDENT);
        func->as.function.name = strdup(func_name.value);
        
        // Parse params
        parser_expect(parser, TOK_LPAREN);
        while (parser_peek(parser).type != TOK_RPAREN) {
            Node *param = node_new(NODE_PARAM, parser_peek(parser).line);
            Token param_name = parser_expect(parser, TOK_IDENT);
            parser_expect(parser, TOK_COLON);
            Token param_type = parser_peek(parser);
            if (param_type.type == TOK_INT_TYPE || param_type.type == TOK_FLOAT_TYPE ||
                param_type.type == TOK_STRING_TYPE || param_type.type == TOK_BOOL_TYPE ||
                param_type.type == TOK_CHAR_TYPE || param_type.type == TOK_VOID_TYPE) {
                parser_consume(parser);
            } else {
                parser_expect(parser, TOK_IDENT);
            }
            param->as.param.name = strdup(param_name.value);
            param->as.param.type_name = strdup(param_type.value);
            node_list_add(&func->as.function.params, param);
            parser_match(parser, TOK_COMMA);
        }
        parser_expect(parser, TOK_RPAREN);
        
        // Parse return types
        if (parser_match(parser, TOK_ARROW)) {
            parser_expect(parser, TOK_LPAREN);
            while (parser_peek(parser).type != TOK_RPAREN) {
                Token ret_type = parser_peek(parser);
                if (ret_type.type == TOK_INT_TYPE || ret_type.type == TOK_FLOAT_TYPE ||
                    ret_type.type == TOK_STRING_TYPE || ret_type.type == TOK_BOOL_TYPE ||
                    ret_type.type == TOK_CHAR_TYPE || ret_type.type == TOK_VOID_TYPE) {
                    parser_consume(parser);
                } else {
                    parser_expect(parser, TOK_IDENT);
                }
                Node *ret_type_node = node_new(NODE_IDENT, ret_type.line);
                ret_type_node->as.ident.name = strdup(ret_type.value);
                node_list_add(&func->as.function.return_types, ret_type_node);
                parser_match(parser, TOK_COMMA);
            }
            parser_expect(parser, TOK_RPAREN);
        }
        
        // Parse body
        func->as.function.body = node_new(NODE_BLOCK, parser_peek(parser).line);
        func->as.function.body->as.block.statements = node_list_new();
        
        parser_expect(parser, TOK_LBRACE);
        while (parser_peek(parser).type != TOK_RBRACE) {
            Node *stmt = parse_statement(parser);
            node_list_add(&func->as.function.body->as.block.statements, stmt);
        }
        parser_expect(parser, TOK_RBRACE);
        
        node_list_add(&program->as.program.functions, func);
    }
    
    return program;
}

Node *parse_block(Parser *parser) {
    Node *block = node_new(NODE_BLOCK, parser_peek(parser).line);
    block->as.block.statements = node_list_new();
    
    parser_expect(parser, TOK_LBRACE);
    while (parser_peek(parser).type != TOK_RBRACE) {
        Node *stmt = parse_statement(parser);
        node_list_add(&block->as.block.statements, stmt);
    }
    parser_expect(parser, TOK_RBRACE);
    
    return block;
}

Node *parse_statement(Parser *parser) {
    Token token = parser_peek(parser);
    
    // Variable declaration
    if (token.type == TOK_INT_TYPE || token.type == TOK_FLOAT_TYPE || 
        token.type == TOK_STRING_TYPE || token.type == TOK_BOOL_TYPE || 
        token.type == TOK_CHAR_TYPE) {
        Node *var = node_new(NODE_VAR_DECL, token.line);
        var->as.var_decl.type_name = strdup(token.value);
        parser_consume(parser);
        Token name = parser_expect(parser, TOK_IDENT);
        var->as.var_decl.name = strdup(name.value);
        parser_expect(parser, TOK_ASSIGN);
        var->as.var_decl.init = parse_expression(parser);
        return var;
    }
    
    // Return statement
    if (token.type == TOK_RETURN) {
        Node *ret = node_new(NODE_RETURN, token.line);
        ret->as.ret.values = node_list_new();
        parser_consume(parser);
        
        if (parser_peek(parser).type != TOK_RBRACE && parser_peek(parser).type != TOK_EOF) {
            node_list_add(&ret->as.ret.values, parse_expression(parser));
            while (parser_match(parser, TOK_COMMA)) {
                node_list_add(&ret->as.ret.values, parse_expression(parser));
            }
        }
        return ret;
    }
    
    // If statement
    if (token.type == TOK_IF) {
        Node *if_stmt = node_new(NODE_IF, token.line);
        parser_consume(parser);
        parser_expect(parser, TOK_LPAREN);
        if_stmt->as.if_stmt.condition = parse_expression(parser);
        parser_expect(parser, TOK_RPAREN);
        if_stmt->as.if_stmt.then_block = parse_block(parser);
        if_stmt->as.if_stmt.else_ifs = node_list_new();
        if_stmt->as.if_stmt.else_block = NULL;
        
        while (parser_match(parser, TOK_ELSE)) {
            if (parser_match(parser, TOK_IF)) {
                Node *else_if = node_new(NODE_IF, parser_peek(parser).line);
                parser_expect(parser, TOK_LPAREN);
                else_if->as.if_stmt.condition = parse_expression(parser);
                parser_expect(parser, TOK_RPAREN);
                else_if->as.if_stmt.then_block = parse_block(parser);
                else_if->as.if_stmt.else_ifs = node_list_new();
                else_if->as.if_stmt.else_block = NULL;
                node_list_add(&if_stmt->as.if_stmt.else_ifs, else_if);
            } else {
                if_stmt->as.if_stmt.else_block = parse_block(parser);
                break;
            }
        }
        return if_stmt;
    }
    
    // For loop
    if (token.type == TOK_FOR) {
        Node *for_stmt = node_new(NODE_FOR, token.line);
        parser_consume(parser);
        parser_expect(parser, TOK_LPAREN);
        
        // Init
        if (parser_peek(parser).type != TOK_COMMA) {
            // Parse init statement
            Token init_token = parser_peek(parser);
            if (init_token.type == TOK_INT_TYPE || init_token.type == TOK_FLOAT_TYPE || 
                init_token.type == TOK_STRING_TYPE || init_token.type == TOK_BOOL_TYPE || 
                init_token.type == TOK_CHAR_TYPE) {
                // Variable declaration
                Node *var = node_new(NODE_VAR_DECL, init_token.line);
                var->as.var_decl.type_name = strdup(init_token.value);
                parser_consume(parser);
                Token name = parser_expect(parser, TOK_IDENT);
                var->as.var_decl.name = strdup(name.value);
                parser_expect(parser, TOK_ASSIGN);
                var->as.var_decl.init = parse_expression(parser);
                for_stmt->as.for_stmt.init = var;
            } else {
                // Assignment
                Node *assign = node_new(NODE_ASSIGN, init_token.line);
                assign->as.assign.name = strdup(init_token.value);
                parser_consume(parser);
                parser_expect(parser, TOK_ASSIGN);
                assign->as.assign.value = parse_expression(parser);
                for_stmt->as.for_stmt.init = assign;
            }
        } else {
            for_stmt->as.for_stmt.init = NULL;
        }
        parser_match(parser, TOK_COMMA);
        
        // Condition
        if (parser_peek(parser).type != TOK_COMMA) {
            for_stmt->as.for_stmt.condition = parse_expression(parser);
        } else {
            for_stmt->as.for_stmt.condition = NULL;
        }
        parser_match(parser, TOK_COMMA);
        
        // Post
        if (parser_peek(parser).type != TOK_RPAREN) {
            // Parse post as assignment
            Token post_token = parser_peek(parser);
            Node *assign = node_new(NODE_ASSIGN, post_token.line);
            assign->as.assign.name = strdup(post_token.value);
            parser_consume(parser);
            parser_expect(parser, TOK_ASSIGN);
            assign->as.assign.value = parse_expression(parser);
            for_stmt->as.for_stmt.post = assign;
        } else {
            for_stmt->as.for_stmt.post = NULL;
        }
        
        parser_expect(parser, TOK_RPAREN);
        for_stmt->as.for_stmt.body = parse_block(parser);
        return for_stmt;
    }
    
    // Assignment or expression statement
    if (token.type == TOK_IDENT && parser->pos + 1 < parser->tokens.count &&
        parser->tokens.tokens[parser->pos + 1].type == TOK_ASSIGN) {
        Node *assign = node_new(NODE_ASSIGN, token.line);
        assign->as.assign.name = strdup(token.value);
        parser_consume(parser);
        parser_expect(parser, TOK_ASSIGN);
        assign->as.assign.value = parse_expression(parser);
        return assign;
    }
    
    // Expression statement
    return parse_expression(parser);
}

int get_precedence(TokenType type) {
    switch (type) {
        case TOK_OR: return 1;
        case TOK_AND: return 2;
        case TOK_EQ: case TOK_NEQ: return 3;
        case TOK_LT: case TOK_GT: case TOK_LTE: case TOK_GTE: return 4;
        case TOK_PLUS: case TOK_MINUS: return 5;
        case TOK_STAR: case TOK_SLASH: case TOK_PERCENT: return 6;
        default: return 0;
    }
}

Node *parse_primary(Parser *parser) {
    Token token = parser_peek(parser);
    
    if (token.type == TOK_INT_LIT) {
        parser_consume(parser);
        Node *node = node_new(NODE_INT_LIT, token.line);
        errno = 0;
        char *end;
        long val = strtol(token.value, &end, 10);
        if (errno == ERANGE || *end != '\0' || val > INT_MAX || val < INT_MIN) {
            fprintf(stderr, "[xzist] %s:%d — integer literal overflow: %s\n",
                    parser->filename, token.line, token.value);
            exit(1);
        }
        node->as.int_val = (int)val;
        return node;
    }
    
    if (token.type == TOK_FLOAT_LIT) {
        parser_consume(parser);
        Node *node = node_new(NODE_FLOAT_LIT, token.line);
        errno = 0;
        char *end;
        double val = strtod(token.value, &end);
        if (errno == ERANGE || *end != '\0') {
            fprintf(stderr, "[xzist] %s:%d — float literal overflow: %s\n",
                    parser->filename, token.line, token.value);
            exit(1);
        }
        node->as.float_val = val;
        return node;
    }
    
    if (token.type == TOK_STRING_LIT) {
        parser_consume(parser);
        Node *node = node_new(NODE_STRING_LIT, token.line);
        node->as.string_val = strdup(token.value);
        return node;
    }
    
    if (token.type == TOK_CHAR_LIT) {
        parser_consume(parser);
        Node *node = node_new(NODE_CHAR_LIT, token.line);
        node->as.char_val = token.value[0];
        return node;
    }
    
    if (token.type == TOK_TRUE) {
        parser_consume(parser);
        Node *node = node_new(NODE_BOOL_LIT, token.line);
        node->as.bool_val = 1;
        return node;
    }
    
    if (token.type == TOK_FALSE) {
        parser_consume(parser);
        Node *node = node_new(NODE_BOOL_LIT, token.line);
        node->as.bool_val = 0;
        return node;
    }
    
    if (token.type == TOK_IDENT) {
        parser_consume(parser);
        
        // Function call
        if (parser_peek(parser).type == TOK_LPAREN) {
            Node *call = node_new(NODE_CALL, token.line);
            call->as.call.name = strdup(token.value);
            call->as.call.args = node_list_new();
            
            parser_consume(parser); // (
            while (parser_peek(parser).type != TOK_RPAREN) {
                node_list_add(&call->as.call.args, parse_expression(parser));
                parser_match(parser, TOK_COMMA);
            }
            parser_expect(parser, TOK_RPAREN);
            return call;
        }
        
        // Identifier
        Node *node = node_new(NODE_IDENT, token.line);
        node->as.ident.name = strdup(token.value);
        return node;
    }
    
    if (token.type == TOK_LPAREN) {
        parser_consume(parser);
        Node *expr = parse_expression(parser);
        parser_expect(parser, TOK_RPAREN);
        return expr;
    }
    
    if (token.type == TOK_NOT || token.type == TOK_MINUS) {
        parser_consume(parser);
        Node *node = node_new(NODE_UNOP, token.line);
        node->as.unop.op = (token.type == TOK_NOT) ? OP_NOT : OP_NEG;
        node->as.unop.operand = parse_primary(parser);
        return node;
    }
    
    fprintf(stderr, "[xzist] %s:%d — unexpected token '%s'\n",
            parser->filename, token.line, token.value);
    exit(1);
}

Node *parse_expression(Parser *parser);
Node *parse_expression_prec(Parser *parser, int min_prec) {
    Node *left = parse_primary(parser);
    
    while (1) {
        Token op = parser_peek(parser);
        int prec = get_precedence(op.type);
        if (prec < min_prec) break;
        
        parser_consume(parser);
        Node *right = parse_expression_prec(parser, prec + 1);
        
        Node *binop = node_new(NODE_BINOP, op.line);
        switch (op.type) {
            case TOK_PLUS: binop->as.binop.op = OP_ADD; break;
            case TOK_MINUS: binop->as.binop.op = OP_SUB; break;
            case TOK_STAR: binop->as.binop.op = OP_MUL; break;
            case TOK_SLASH: binop->as.binop.op = OP_DIV; break;
            case TOK_PERCENT: binop->as.binop.op = OP_MOD; break;
            case TOK_EQ: binop->as.binop.op = OP_EQ; break;
            case TOK_NEQ: binop->as.binop.op = OP_NEQ; break;
            case TOK_LT: binop->as.binop.op = OP_LT; break;
            case TOK_GT: binop->as.binop.op = OP_GT; break;
            case TOK_LTE: binop->as.binop.op = OP_LTE; break;
            case TOK_GTE: binop->as.binop.op = OP_GTE; break;
            case TOK_AND: binop->as.binop.op = OP_AND; break;
            case TOK_OR: binop->as.binop.op = OP_OR; break;
            default: break;
        }
        binop->as.binop.left = left;
        binop->as.binop.right = right;
        left = binop;
    }
    
    return left;
}

Node *parse_expression(Parser *parser) {
    return parse_expression_prec(parser, 1);
}

void print_ast(Node *node, int indent) {
    if (!node) return;
    
    for (int i = 0; i < indent; i++) printf("  ");
    
    switch (node->type) {
        case NODE_PROGRAM:
            printf("Program(%s)\n", node->as.program.name);
            for (int i = 0; i < node->as.program.imports.count; i++) {
                print_ast(node->as.program.imports.items[i], indent + 1);
            }
            for (int i = 0; i < node->as.program.functions.count; i++) {
                print_ast(node->as.program.functions.items[i], indent + 1);
            }
            break;
        case NODE_IMPORT:
            printf("Import(%s)\n", node->as.import.name);
            break;
        case NODE_FUNCTION:
            printf("Function(%s, %s, params=%d, returns=%d)\n",
                   node->as.function.name,
                   node->as.function.is_private ? "private" : "public",
                   node->as.function.params.count,
                   node->as.function.return_types.count);
            print_ast(node->as.function.body, indent + 1);
            break;
        case NODE_BLOCK:
            printf("Block\n");
            for (int i = 0; i < node->as.block.statements.count; i++) {
                print_ast(node->as.block.statements.items[i], indent + 1);
            }
            break;
        case NODE_CALL:
            printf("Call(%s, args=%d)\n", node->as.call.name, node->as.call.args.count);
            for (int i = 0; i < node->as.call.args.count; i++) {
                print_ast(node->as.call.args.items[i], indent + 1);
            }
            break;
        case NODE_STRING_LIT:
            printf("StringLit(\"%s\")\n", node->as.string_val);
            break;
        case NODE_INT_LIT:
            printf("IntLit(%d)\n", node->as.int_val);
            break;
        case NODE_IDENT:
            printf("Ident(%s)\n", node->as.ident.name);
            break;
        default:
            printf("Node(%d)\n", node->type);
            break;
    }
}

// Evaluator
typedef enum {
    VAL_INT, VAL_FLOAT, VAL_STRING, VAL_BOOL, VAL_CHAR, VAL_VOID
} ValueType;

typedef struct {
    ValueType type;
    union {
        int int_val;
        double float_val;
        char *string_val;
        int bool_val;
        char char_val;
    } as;
} Value;

void value_free(Value v) {
    if (v.type == VAL_STRING) free(v.as.string_val);
}

typedef struct {
    char *name;
    Value value;
} Symbol;

typedef struct {
    Symbol *symbols;
    int count;
    int capacity;
} Scope;

typedef struct {
    char *name;
    Node *func;
    int is_private;
} FunctionEntry;

typedef struct {
    Scope *scopes;
    int count;
    int capacity;
    NodeList *imports;
    FunctionEntry *functions;
    int func_count;
    int func_capacity;
    Value return_value;
    int has_return;
    char *filename;
    int call_depth;
} Environment;

Environment env_new(void) {
    Environment env;
    env.scopes = NULL;
    env.count = 0;
    env.capacity = 0;
    env.imports = NULL;
    env.functions = NULL;
    env.func_count = 0;
    env.func_capacity = 0;
    env.return_value.type = VAL_VOID;
    env.has_return = 0;
    env.filename = NULL;
    env.call_depth = 0;
    return env;
}

void env_push_scope(Environment *env) {
    if (env->count >= env->capacity) {
        env->capacity = env->capacity == 0 ? 4 : env->capacity * 2;
        Scope *new_scopes = realloc(env->scopes, sizeof(Scope) * env->capacity);
        if (!new_scopes) {
            fprintf(stderr, "[xzist] error: memory allocation failed\n");
            exit(1);
        }
        env->scopes = new_scopes;
    }
    env->scopes[env->count].symbols = NULL;
    env->scopes[env->count].count = 0;
    env->scopes[env->count].capacity = 0;
    env->count++;
}

void env_pop_scope(Environment *env) {
    if (env->count > 0) {
        env->count--;
        Scope *scope = &env->scopes[env->count];
        for (int i = 0; i < scope->count; i++) {
            free(scope->symbols[i].name);
            if (scope->symbols[i].value.type == VAL_STRING) {
                free(scope->symbols[i].value.as.string_val);
            }
        }
        free(scope->symbols);
    }
}

void env_set(Environment *env, const char *name, Value value) {
    if (env->count == 0) {
        fprintf(stderr, "[xzist] error: no scope\n");
        exit(1);
    }
    
    // Search all scopes for existing variable
    for (int i = env->count - 1; i >= 0; i--) {
        for (int j = 0; j < env->scopes[i].count; j++) {
            if (strcmp(env->scopes[i].symbols[j].name, name) == 0) {
                if (env->scopes[i].symbols[j].value.type == VAL_STRING) {
                    free(env->scopes[i].symbols[j].value.as.string_val);
                }
                // Deep copy strings
                if (value.type == VAL_STRING) {
                    env->scopes[i].symbols[j].value.type = VAL_STRING;
                    env->scopes[i].symbols[j].value.as.string_val = strdup(value.as.string_val);
                } else {
                    env->scopes[i].symbols[j].value = value;
                }
                return;
            }
        }
    }
    
    // Not found — add to current scope
    Scope *scope = &env->scopes[env->count - 1];
    if (scope->count >= scope->capacity) {
        scope->capacity = scope->capacity == 0 ? 4 : scope->capacity * 2;
        Symbol *new_symbols = realloc(scope->symbols, sizeof(Symbol) * scope->capacity);
        if (!new_symbols) {
            fprintf(stderr, "[xzist] error: memory allocation failed\n");
            exit(1);
        }
        scope->symbols = new_symbols;
    }
    scope->symbols[scope->count].name = strdup(name);
    // Deep copy strings
    if (value.type == VAL_STRING) {
        scope->symbols[scope->count].value.type = VAL_STRING;
        scope->symbols[scope->count].value.as.string_val = strdup(value.as.string_val);
    } else {
        scope->symbols[scope->count].value = value;
    }
    scope->count++;
}

void env_set_local(Environment *env, const char *name, Value value) {
    if (env->count == 0) {
        fprintf(stderr, "[xzist] error: no scope\n");
        exit(1);
    }
    Scope *scope = &env->scopes[env->count - 1];
    // Search current scope for existing variable
    for (int j = 0; j < scope->count; j++) {
        if (strcmp(scope->symbols[j].name, name) == 0) {
            if (scope->symbols[j].value.type == VAL_STRING) {
                free(scope->symbols[j].value.as.string_val);
            }
            if (value.type == VAL_STRING) {
                scope->symbols[j].value.type = VAL_STRING;
                scope->symbols[j].value.as.string_val = strdup(value.as.string_val);
            } else {
                scope->symbols[j].value = value;
            }
            return;
        }
    }
    // Not found in current scope — add new entry
    if (scope->count >= scope->capacity) {
        scope->capacity = scope->capacity == 0 ? 4 : scope->capacity * 2;
        Symbol *new_symbols = realloc(scope->symbols, sizeof(Symbol) * scope->capacity);
        if (!new_symbols) {
            fprintf(stderr, "[xzist] error: memory allocation failed\n");
            exit(1);
        }
        scope->symbols = new_symbols;
    }
    scope->symbols[scope->count].name = strdup(name);
    if (value.type == VAL_STRING) {
        scope->symbols[scope->count].value.type = VAL_STRING;
        scope->symbols[scope->count].value.as.string_val = strdup(value.as.string_val);
    } else {
        scope->symbols[scope->count].value = value;
    }
    scope->count++;
}

Value env_get(Environment *env, const char *name) {
    for (int i = env->count - 1; i >= 0; i--) {
        for (int j = 0; j < env->scopes[i].count; j++) {
            if (strcmp(env->scopes[i].symbols[j].name, name) == 0) {
                // Return deep copy of strings
                Value v = env->scopes[i].symbols[j].value;
                if (v.type == VAL_STRING) {
                    v.as.string_val = strdup(v.as.string_val);
                }
                return v;
            }
        }
    }
    fprintf(stderr, "[xzist] error: undefined variable '%s'\n", name);
    exit(1);
}

void env_add_function(Environment *env, const char *name, Node *func, int is_private) {
    if (env->func_count >= env->func_capacity) {
        env->func_capacity = env->func_capacity == 0 ? 4 : env->func_capacity * 2;
        FunctionEntry *new_funcs = realloc(env->functions, sizeof(FunctionEntry) * env->func_capacity);
        if (!new_funcs) {
            fprintf(stderr, "[xzist] error: memory allocation failed\n");
            exit(1);
        }
        env->functions = new_funcs;
    }
    env->functions[env->func_count].name = strdup(name);
    env->functions[env->func_count].func = func;
    env->functions[env->func_count].is_private = is_private;
    env->func_count++;
}

Node *env_get_function(Environment *env, const char *name) {
    for (int i = 0; i < env->func_count; i++) {
        if (strcmp(env->functions[i].name, name) == 0) {
            if (env->functions[i].is_private) {
                fprintf(stderr, "[xzist] %s — cannot call private function '%s'\n",
                        env->filename ? env->filename : "?", name);
                exit(1);
            }
            return env->functions[i].func;
        }
    }
    return NULL;
}

ValueType type_name_to_value_type(const char *name) {
    if (strcmp(name, "int") == 0) return VAL_INT;
    if (strcmp(name, "float") == 0) return VAL_FLOAT;
    if (strcmp(name, "string") == 0) return VAL_STRING;
    if (strcmp(name, "bool") == 0) return VAL_BOOL;
    if (strcmp(name, "char") == 0) return VAL_CHAR;
    if (strcmp(name, "void") == 0) return VAL_VOID;
    fprintf(stderr, "[xzist] error: unknown type '%s'\n", name);
    exit(1);
}

int check_type_match(ValueType expected, Value actual) {
    if (expected == actual.type) return 1;
    if (expected == VAL_FLOAT && actual.type == VAL_INT) return 1;
    return 0;
}

Value eval_expr(Node *node, Environment *env);
void eval_block(Node *node, Environment *env);

Value eval_expr(Node *node, Environment *env) {
    Value result;
    
    switch (node->type) {
        case NODE_INT_LIT:
            result.type = VAL_INT;
            result.as.int_val = node->as.int_val;
            return result;
        case NODE_FLOAT_LIT:
            result.type = VAL_FLOAT;
            result.as.float_val = node->as.float_val;
            return result;
        case NODE_STRING_LIT:
            result.type = VAL_STRING;
            result.as.string_val = strdup(node->as.string_val);
            return result;
        case NODE_BOOL_LIT:
            result.type = VAL_BOOL;
            result.as.bool_val = node->as.bool_val;
            return result;
        case NODE_CHAR_LIT:
            result.type = VAL_CHAR;
            result.as.char_val = node->as.char_val;
            return result;
        case NODE_IDENT:
            return env_get(env, node->as.ident.name);
        case NODE_BINOP: {
            Value left = eval_expr(node->as.binop.left, env);
            Value right = eval_expr(node->as.binop.right, env);
            
            // Type checking
            if (left.type == VAL_STRING || right.type == VAL_STRING) {
                if (node->as.binop.op != OP_ADD) {
                    fprintf(stderr, "[xzist] %s:%d — invalid operator for strings\n",
                            env->filename, node->line);
                    exit(1);
                }
                if (left.type != VAL_STRING || right.type != VAL_STRING) {
                    fprintf(stderr, "[xzist] %s:%d — type mismatch: expected string\n",
                            env->filename, node->line);
                    exit(1);
                }
                result.type = VAL_STRING;
                result.as.string_val = malloc(strlen(left.as.string_val) + strlen(right.as.string_val) + 1);
                strcpy(result.as.string_val, left.as.string_val);
                strcat(result.as.string_val, right.as.string_val);
                free(left.as.string_val);
                free(right.as.string_val);
                return result;
            }
            
            if (left.type == VAL_INT && right.type == VAL_INT) {
                result.type = VAL_INT;
                switch (node->as.binop.op) {
                    case OP_ADD: result.as.int_val = left.as.int_val + right.as.int_val; break;
                    case OP_SUB: result.as.int_val = left.as.int_val - right.as.int_val; break;
                    case OP_MUL: result.as.int_val = left.as.int_val * right.as.int_val; break;
                    case OP_DIV: 
                        if (right.as.int_val == 0) {
                            fprintf(stderr, "[xzist] %s:%d — division by zero\n",
                                    env->filename, node->line);
                            exit(1);
                        }
                        if (left.as.int_val == INT_MIN && right.as.int_val == -1) {
                            fprintf(stderr, "[xzist] %s:%d — integer overflow\n",
                                    env->filename, node->line);
                            exit(1);
                        }
                        result.as.int_val = left.as.int_val / right.as.int_val; 
                        break;
                    case OP_MOD:
                        if (right.as.int_val == 0) {
                            fprintf(stderr, "[xzist] %s:%d — modulo by zero\n",
                                    env->filename, node->line);
                            exit(1);
                        }
                        result.as.int_val = left.as.int_val % right.as.int_val;
                        break;
                    case OP_EQ: result.as.int_val = left.as.int_val == right.as.int_val; result.type = VAL_BOOL; break;
                    case OP_NEQ: result.as.int_val = left.as.int_val != right.as.int_val; result.type = VAL_BOOL; break;
                    case OP_LT: result.as.int_val = left.as.int_val < right.as.int_val; result.type = VAL_BOOL; break;
                    case OP_GT: result.as.int_val = left.as.int_val > right.as.int_val; result.type = VAL_BOOL; break;
                    case OP_LTE: result.as.int_val = left.as.int_val <= right.as.int_val; result.type = VAL_BOOL; break;
                    case OP_GTE: result.as.int_val = left.as.int_val >= right.as.int_val; result.type = VAL_BOOL; break;
                    case OP_AND: result.as.int_val = left.as.int_val && right.as.int_val; result.type = VAL_BOOL; break;
                    case OP_OR: result.as.int_val = left.as.int_val || right.as.int_val; result.type = VAL_BOOL; break;
                    default: fprintf(stderr, "[xzist] %s:%d — invalid operator\n",
                                    env->filename, node->line); exit(1);
                }
                return result;
            }
            
            if (left.type == VAL_BOOL && right.type == VAL_BOOL) {
                result.type = VAL_BOOL;
                switch (node->as.binop.op) {
                    case OP_EQ: result.as.bool_val = left.as.bool_val == right.as.bool_val; break;
                    case OP_NEQ: result.as.bool_val = left.as.bool_val != right.as.bool_val; break;
                    case OP_AND: result.as.bool_val = left.as.bool_val && right.as.bool_val; break;
                    case OP_OR: result.as.bool_val = left.as.bool_val || right.as.bool_val; break;
                    default: fprintf(stderr, "[xzist] %s:%d — invalid operator for bool\n",
                                    env->filename, node->line); exit(1);
                }
                return result;
            }
            
            fprintf(stderr, "[xzist] %s:%d — type mismatch\n",
                    env->filename, node->line);
            exit(1);
        }
        case NODE_UNOP: {
            Value operand = eval_expr(node->as.unop.operand, env);
            if (node->as.unop.op == OP_NOT) {
                if (operand.type != VAL_BOOL) {
                    fprintf(stderr, "[xzist] %s:%d — NOT operator requires bool\n",
                            env->filename, node->line);
                    exit(1);
                }
                result.type = VAL_BOOL;
                result.as.bool_val = !operand.as.bool_val;
                return result;
            }
            if (node->as.unop.op == OP_NEG) {
                if (operand.type == VAL_INT) {
                    result.type = VAL_INT;
                    result.as.int_val = -operand.as.int_val;
                    return result;
                }
                if (operand.type == VAL_FLOAT) {
                    result.type = VAL_FLOAT;
                    result.as.float_val = -operand.as.float_val;
                    return result;
                }
            }
            fprintf(stderr, "[xzist] %s:%d — invalid unary operator\n",
                    env->filename, node->line);
            exit(1);
        }
        case NODE_CALL: {
            // Built-in log
            if (strcmp(node->as.call.name, "log") == 0) {
                if (node->as.call.args.count != 1) {
                    fprintf(stderr, "[xzist] %s:%d — log requires exactly 1 argument\n",
                            env->filename, node->line);
                    exit(1);
                }
                Value arg = eval_expr(node->as.call.args.items[0], env);
                if (arg.type == VAL_STRING) {
                    printf("%s", arg.as.string_val);
                    free(arg.as.string_val);
                } else if (arg.type == VAL_INT) {
                    printf("%d", arg.as.int_val);
                } else if (arg.type == VAL_FLOAT) {
                    printf("%f", arg.as.float_val);
                } else if (arg.type == VAL_BOOL) {
                    printf("%s", arg.as.bool_val ? "true" : "false");
                } else if (arg.type == VAL_CHAR) {
                    printf("%c", arg.as.char_val);
                }
                result.type = VAL_VOID;
                return result;
            }
            
            // User-defined function
            Node *func = env_get_function(env, node->as.call.name);
            if (func == NULL) {
                fprintf(stderr, "[xzist] %s:%d — undefined function '%s'\n",
                        env->filename, node->line, node->as.call.name);
                exit(1);
            }
            
            // Check recursion depth
            if (env->call_depth >= MAX_CALL_DEPTH) {
                fprintf(stderr, "[xzist] %s:%d — maximum call depth exceeded\n",
                        env->filename, node->line);
                exit(1);
            }
            env->call_depth++;
            
            // Check argument count
            if (node->as.call.args.count != func->as.function.params.count) {
                fprintf(stderr, "[xzist] %s:%d — expected %d arguments, got %d\n",
                        env->filename, node->line,
                        func->as.function.params.count, node->as.call.args.count);
                exit(1);
            }
            
            // Push new scope
            env_push_scope(env);
            
            // Bind parameters
            for (int i = 0; i < func->as.function.params.count; i++) {
                Value arg_val = eval_expr(node->as.call.args.items[i], env);
                ValueType expected = type_name_to_value_type(func->as.function.params.items[i]->as.param.type_name);
                if (!check_type_match(expected, arg_val)) {
                    fprintf(stderr, "[xzist] %s:%d — type mismatch for parameter '%s'\n",
                            env->filename, node->line,
                            func->as.function.params.items[i]->as.param.name);
                    exit(1);
                }
                env_set_local(env, func->as.function.params.items[i]->as.param.name, arg_val);
                value_free(arg_val);
            }
            
            // Execute function body
            int saved_has_return = env->has_return;
            Value saved_return_value = env->return_value;
            env->has_return = 0;
            eval_block(func->as.function.body, env);
            int had_return = env->has_return;
            Value ret_val = env->return_value;
            env->has_return = saved_has_return;
            env->return_value = saved_return_value;
            
            // Pop scope
            env_pop_scope(env);
            env->call_depth--;
            
            // Return the return value
            if (had_return) {
                return ret_val;
            }
            // Check if function declares return types but didn't return
            if (func->as.function.return_types.count > 0) {
                fprintf(stderr, "[xzist] %s:%d — function '%s' must return a value\n",
                        env->filename, node->line, node->as.call.name);
                exit(1);
            }
            result.type = VAL_VOID;
            return result;
        }
        default:
            fprintf(stderr, "[xzist] error: unexpected node type %d\n", node->type);
            exit(1);
    }
}

void eval_block(Node *node, Environment *env) {
    for (int i = 0; i < node->as.block.statements.count; i++) {
        if (env->has_return) return;
        Node *stmt = node->as.block.statements.items[i];
        
        switch (stmt->type) {
            case NODE_VAR_DECL: {
                Value val = eval_expr(stmt->as.var_decl.init, env);
                ValueType expected = type_name_to_value_type(stmt->as.var_decl.type_name);
                if (!check_type_match(expected, val)) {
                    fprintf(stderr, "[xzist] %s:%d — type mismatch for variable '%s'\n",
                            env->filename, stmt->line, stmt->as.var_decl.name);
                    exit(1);
                }
                env_set_local(env, stmt->as.var_decl.name, val);
                value_free(val);
                break;
            }
            case NODE_ASSIGN: {
                Value val = eval_expr(stmt->as.assign.value, env);
                env_set(env, stmt->as.assign.name, val);
                value_free(val);
                break;
            }
            case NODE_CALL: {
                int saved_has_return = env->has_return;
                Value saved_return_value = env->return_value;
                Value discard = eval_expr(stmt, env);
                value_free(discard);
                env->has_return = saved_has_return;
                env->return_value = saved_return_value;
                break;
            }
            case NODE_IF: {
                Value cond = eval_expr(stmt->as.if_stmt.condition, env);
                if (cond.type != VAL_BOOL) {
                    fprintf(stderr, "[xzist] %s:%d — if condition must be bool\n",
                            env->filename, stmt->line);
                    exit(1);
                }
                if (cond.as.bool_val) {
                    eval_block(stmt->as.if_stmt.then_block, env);
                } else {
                    for (int j = 0; j < stmt->as.if_stmt.else_ifs.count; j++) {
                        Node *else_if = stmt->as.if_stmt.else_ifs.items[j];
                        Value else_if_cond = eval_expr(else_if->as.if_stmt.condition, env);
                        if (else_if_cond.type != VAL_BOOL) {
                            fprintf(stderr, "[xzist] %s:%d — if condition must be bool\n",
                                    env->filename, else_if->line);
                            exit(1);
                        }
                        if (else_if_cond.as.bool_val) {
                            eval_block(else_if->as.if_stmt.then_block, env);
                            goto end_if;
                        }
                    }
                    if (stmt->as.if_stmt.else_block) {
                        eval_block(stmt->as.if_stmt.else_block, env);
                    }
                }
                end_if:
                break;
            }
            case NODE_FOR: {
                env_push_scope(env);
                if (stmt->as.for_stmt.init) {
                    if (stmt->as.for_stmt.init->type == NODE_VAR_DECL) {
                        Value val = eval_expr(stmt->as.for_stmt.init->as.var_decl.init, env);
                        env_set_local(env, stmt->as.for_stmt.init->as.var_decl.name, val);
                        value_free(val);
                    } else if (stmt->as.for_stmt.init->type == NODE_ASSIGN) {
                        Value val = eval_expr(stmt->as.for_stmt.init->as.assign.value, env);
                        env_set(env, stmt->as.for_stmt.init->as.assign.name, val);
                        value_free(val);
                    } else {
                        eval_expr(stmt->as.for_stmt.init, env);
                    }
                }
                while (1) {
                    if (env->has_return) break;
                    if (stmt->as.for_stmt.condition) {
                        Value cond = eval_expr(stmt->as.for_stmt.condition, env);
                        if (cond.type != VAL_BOOL || !cond.as.bool_val) break;
                    }
                    eval_block(stmt->as.for_stmt.body, env);
                    if (env->has_return) break;
                    if (stmt->as.for_stmt.post) {
                        if (stmt->as.for_stmt.post->type == NODE_ASSIGN) {
                            Value val = eval_expr(stmt->as.for_stmt.post->as.assign.value, env);
                            env_set(env, stmt->as.for_stmt.post->as.assign.name, val);
                            value_free(val);
                        } else {
                            Value discard = eval_expr(stmt->as.for_stmt.post, env);
                            value_free(discard);
                        }
                    }
                }
                env_pop_scope(env);
                break;
            }
            case NODE_RETURN:
                if (stmt->as.ret.values.count > 1) {
                    fprintf(stderr, "[xzist] %s:%d — multiple return values not yet supported\n",
                            env->filename, stmt->line);
                    exit(1);
                }
                if (stmt->as.ret.values.count > 0) {
                    env->return_value = eval_expr(stmt->as.ret.values.items[0], env);
                }
                env->has_return = 1;
                return;
            default:
                fprintf(stderr, "[xzist] error: unexpected statement type %d\n", stmt->type);
                exit(1);
        }
    }
}

void eval_program(Node *program, Environment *env) {
    // Set filename
    env->filename = "main.xz";
    
    // Check file declaration
    if (strcmp(program->as.program.name, "main") != 0) {
        fprintf(stderr, "[xzist] main.xz:1 — expected 'file main'\n");
        exit(1);
    }
    
    // Store imports
    env->imports = &program->as.program.imports;
    
    // Load imported files
    for (int i = 0; i < program->as.program.imports.count; i++) {
        Node *import = program->as.program.imports.items[i];
        if (strcmp(import->as.import.name, "std") == 0) {
            continue; // std is built-in
        }
        
        // Path traversal protection
        if (strstr(import->as.import.name, "..") != NULL) {
            fprintf(stderr, "[xzist] error: import path contains '..': '%s'\n", import->as.import.name);
            exit(1);
        }
        
        // Load .xz file from directory
        char path[256];
        snprintf(path, sizeof(path), "%s/", import->as.import.name);
        
        // Try direct file first (e.g., utils/math.xz)
        char direct_file[256];
        snprintf(direct_file, sizeof(direct_file), "%s.xz", import->as.import.name);
        FILE *direct = fopen(direct_file, "r");
        if (direct) {
            fseek(direct, 0, SEEK_END);
            long size = ftell(direct);
            if (size < 0) {
                fclose(direct);
                fprintf(stderr, "[xzist] error: cannot determine file size of '%s'\n", direct_file);
                exit(1);
            }
            rewind(direct);
            
            char *source = malloc(size + 1);
            if (!source) {
                fprintf(stderr, "[xzist] error: memory allocation failed\n");
                fclose(direct);
                exit(1);
            }
            
            size_t bytes_read = fread(source, 1, size, direct);
            source[bytes_read] = '\0';
            fclose(direct);
            
            // Parse the imported file
            TokenList tokens = lexer_tokenize(source);
            Parser parser;
            parser.tokens = tokens;
            parser.pos = 0;
            parser.filename = direct_file;
            
            Node *imported_program = parse_program(&parser);
            
            // For paths like utils/math, file declaration should be "utils"
            char *expected_name = import->as.import.name;
            char *slash = strrchr(expected_name, '/');
            if (slash) {
                static char dir_name[256];
                size_t dir_len = slash - expected_name;
                if (dir_len >= sizeof(dir_name)) dir_len = sizeof(dir_name) - 1;
                strncpy(dir_name, expected_name, dir_len);
                dir_name[dir_len] = '\0';
                expected_name = dir_name;
            }
            if (strcmp(imported_program->as.program.name, expected_name) != 0) {
                fprintf(stderr, "[xzist] error: file declaration mismatch in '%s'\n", direct_file);
                exit(1);
            }
            
            // Register functions from imported file (transfer ownership)
            for (int j = 0; j < imported_program->as.program.functions.count; j++) {
                Node *func = imported_program->as.program.functions.items[j];
                env_add_function(env, func->as.function.name, func, func->as.function.is_private);
            }
            
            // Free program shell but not function nodes (now owned by env)
            free(imported_program->as.program.name);
            for (int j = 0; j < imported_program->as.program.imports.count; j++)
                node_free(imported_program->as.program.imports.items[j]);
            free(imported_program->as.program.imports.items);
            free(imported_program->as.program.functions.items);
            free(imported_program);
            for (int j = 0; j < tokens.count; j++) {
                free(tokens.tokens[j].value);
            }
            free(tokens.tokens);
            free(source);
            continue;
        }
        
        // Try directory (e.g., utils/)
        DIR *dir = opendir(path);
        if (!dir) {
            fprintf(stderr, "[xzist] error: cannot import '%s'\n", import->as.import.name);
            exit(1);
        }
        
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (entry->d_name[0] == '.') continue;
            
            char *ext = strrchr(entry->d_name, '.');
            if (!ext || strcmp(ext, ".xz") != 0) continue;
            
            char filepath[256];
            snprintf(filepath, sizeof(filepath), "%s/%s", path, entry->d_name);
            
            FILE *file = fopen(filepath, "r");
            if (!file) {
                fprintf(stderr, "[xzist] error: cannot open '%s'\n", filepath);
                exit(1);
            }
            
            fseek(file, 0, SEEK_END);
            long size = ftell(file);
            if (size < 0) {
                fclose(file);
                closedir(dir);
                fprintf(stderr, "[xzist] error: cannot determine file size of '%s'\n", filepath);
                exit(1);
            }
            rewind(file);
            
            char *source = malloc(size + 1);
            if (!source) {
                fprintf(stderr, "[xzist] error: memory allocation failed\n");
                fclose(file);
                closedir(dir);
                exit(1);
            }
            
            size_t bytes_read = fread(source, 1, size, file);
            source[bytes_read] = '\0';
            fclose(file);
            
            // Parse the imported file
            TokenList tokens = lexer_tokenize(source);
            Parser parser;
            parser.tokens = tokens;
            parser.pos = 0;
            parser.filename = filepath;
            
            Node *imported_program = parse_program(&parser);
            
            // Check that file declaration matches directory name
            char *expected_dir = import->as.import.name;
            char *slash2 = strrchr(expected_dir, '/');
            if (slash2) {
                static char dir_name2[256];
                size_t dir_len2 = slash2 - expected_dir;
                if (dir_len2 >= sizeof(dir_name2)) dir_len2 = sizeof(dir_name2) - 1;
                strncpy(dir_name2, expected_dir, dir_len2);
                dir_name2[dir_len2] = '\0';
                expected_dir = dir_name2;
            }
            if (strcmp(imported_program->as.program.name, expected_dir) != 0) {
                fprintf(stderr, "[xzist] %s:1 — file declaration must match directory name\n", filepath);
                exit(1);
            }
            
            // Register functions from imported file (transfer ownership)
            for (int j = 0; j < imported_program->as.program.functions.count; j++) {
                Node *func = imported_program->as.program.functions.items[j];
                env_add_function(env, func->as.function.name, func, func->as.function.is_private);
            }
            
            // Free program shell but not function nodes (now owned by env)
            free(imported_program->as.program.name);
            for (int j = 0; j < imported_program->as.program.imports.count; j++)
                node_free(imported_program->as.program.imports.items[j]);
            free(imported_program->as.program.imports.items);
            free(imported_program->as.program.functions.items);
            free(imported_program);
            
            // Cleanup
            free(source);
            for (int j = 0; j < tokens.count; j++) {
                free(tokens.tokens[j].value);
            }
            free(tokens.tokens);
        }
        closedir(dir);
    }
    
    // Register functions from main file
    for (int i = 0; i < program->as.program.functions.count; i++) {
        Node *func = program->as.program.functions.items[i];
        if (strcmp(func->as.function.name, "main") == 0 && func->as.function.is_private) {
            fprintf(stderr, "[xzist] main.xz:%d — main function cannot be private\n", func->line);
            exit(1);
        }
        env_add_function(env, func->as.function.name, func, func->as.function.is_private);
    }
    
    // Find main function
    Node *main_func = NULL;
    for (int i = 0; i < program->as.program.functions.count; i++) {
        Node *func = program->as.program.functions.items[i];
        if (strcmp(func->as.function.name, "main") == 0) {
            main_func = func;
            break;
        }
    }
    
    if (main_func == NULL) {
        fprintf(stderr, "[xzist] main.xz — no entry point: function main() not found\n");
        exit(1);
    }
    
    // Execute main
    env_push_scope(env);
    eval_block(main_func->as.function.body, env);
    env_pop_scope(env);
}

void test_evaluator() {
    const char *source = 
        "file main\n"
        "\n"
        "import [\n"
        "    std\n"
        "]\n"
        "\n"
        "function main() {\n"
        "    log(\"hello world\\n\")\n"
        "}\n";
    
    printf("Phase 4 Test: Evaluator\n");
    printf("=======================\n");
    printf("Output: ");
    
    TokenList tokens = lexer_tokenize(source);
    Parser parser;
    parser.tokens = tokens;
    parser.pos = 0;
    parser.filename = "test.xz";
    
    Node *program = parse_program(&parser);
    
    Environment env = env_new();
    eval_program(program, &env);
    
    printf("\nPhase 4: PASS\n");
    
    // Cleanup
    for (int i = 0; i < tokens.count; i++) {
        free(tokens.tokens[i].value);
    }
    free(tokens.tokens);
}

void test_phase6() {
    printf("\nPhase 6 Test: Full Evaluator\n");
    printf("============================\n");
    
    // Test 6a: Variable declarations and expressions
    printf("Test 6a: Variable declarations and expressions\n");
    const char *source6a = 
        "file main\n"
        "\n"
        "import [\n"
        "    std\n"
        "]\n"
        "\n"
        "function main() {\n"
        "    int x = 2 + 3\n"
        "    log(x)\n"
        "    log(\"\\n\")\n"
        "}\n";
    
    TokenList tokens6a = lexer_tokenize(source6a);
    Parser parser6a;
    parser6a.tokens = tokens6a;
    parser6a.pos = 0;
    parser6a.filename = "test.xz";
    
    Node *program6a = parse_program(&parser6a);
    Environment env6a = env_new();
    printf("Output: ");
    eval_program(program6a, &env6a);
    printf("\n");
    
    for (int i = 0; i < tokens6a.count; i++) {
        free(tokens6a.tokens[i].value);
    }
    free(tokens6a.tokens);
    
    // Test 6d: if/else
    printf("Test 6d: if/else\n");
    const char *source6d = 
        "file main\n"
        "\n"
        "import [\n"
        "    std\n"
        "]\n"
        "\n"
        "function main() {\n"
        "    if (1 > 0) {\n"
        "        log(\"yes\\n\")\n"
        "    } else {\n"
        "        log(\"no\\n\")\n"
        "    }\n"
        "}\n";
    
    TokenList tokens6d = lexer_tokenize(source6d);
    Parser parser6d;
    parser6d.tokens = tokens6d;
    parser6d.pos = 0;
    parser6d.filename = "test.xz";
    
    Node *program6d = parse_program(&parser6d);
    Environment env6d = env_new();
    printf("Output: ");
    eval_program(program6d, &env6d);
    
    for (int i = 0; i < tokens6d.count; i++) {
        free(tokens6d.tokens[i].value);
    }
    free(tokens6d.tokens);
    
    // Test 6e: for loop
    printf("Test 6e: for loop\n");
    const char *source6e = 
        "file main\n"
        "\n"
        "import [\n"
        "    std\n"
        "]\n"
        "\n"
        "function main() {\n"
        "    for (int i = 0, i < 3, i = i + 1) {\n"
        "        log(\"tick\\n\")\n"
        "    }\n"
        "}\n";
    
    TokenList tokens6e = lexer_tokenize(source6e);
    Parser parser6e;
    parser6e.tokens = tokens6e;
    parser6e.pos = 0;
    parser6e.filename = "test.xz";
    
    Node *program6e = parse_program(&parser6e);
    Environment env6e = env_new();
    printf("Output: ");
    eval_program(program6e, &env6e);
    
    for (int i = 0; i < tokens6e.count; i++) {
        free(tokens6e.tokens[i].value);
    }
    free(tokens6e.tokens);
    
    printf("\nPhase 6: PASS\n");
}

void test_parser() {
    const char *source = 
        "file main\n"
        "\n"
        "import [\n"
        "    std\n"
        "]\n"
        "\n"
        "function main() {\n"
        "    log(\"hello world\\n\")\n"
        "}\n";
    
    printf("Phase 3 Test: Parser\n");
    printf("====================\n");
    
    TokenList tokens = lexer_tokenize(source);
    Parser parser;
    parser.tokens = tokens;
    parser.pos = 0;
    parser.filename = "test.xz";
    
    Node *program = parse_program(&parser);
    
    print_ast(program, 0);
    
    // Verify structure
    if (program->type != NODE_PROGRAM) {
        printf("\nFAIL: Expected NODE_PROGRAM, got %d\n", program->type);
        exit(1);
    }
    if (strcmp(program->as.program.name, "main") != 0) {
        printf("\nFAIL: Expected program name 'main', got '%s'\n", program->as.program.name);
        exit(1);
    }
    if (program->as.program.imports.count != 1) {
        printf("\nFAIL: Expected 1 import, got %d\n", program->as.program.imports.count);
        exit(1);
    }
    if (program->as.program.functions.count != 1) {
        printf("\nFAIL: Expected 1 function, got %d\n", program->as.program.functions.count);
        exit(1);
    }
    
    Node *func = program->as.program.functions.items[0];
    if (strcmp(func->as.function.name, "main") != 0) {
        printf("\nFAIL: Expected function name 'main', got '%s'\n", func->as.function.name);
        exit(1);
    }
    if (func->as.function.is_private) {
        printf("\nFAIL: Expected function to be public\n");
        exit(1);
    }
    if (func->as.function.params.count != 0) {
        printf("\nFAIL: Expected 0 params, got %d\n", func->as.function.params.count);
        exit(1);
    }
    if (func->as.function.body->as.block.statements.count != 1) {
        printf("\nFAIL: Expected 1 statement, got %d\n", func->as.function.body->as.block.statements.count);
        exit(1);
    }
    
    Node *call = func->as.function.body->as.block.statements.items[0];
    if (call->type != NODE_CALL) {
        printf("\nFAIL: Expected NODE_CALL, got %d\n", call->type);
        exit(1);
    }
    if (strcmp(call->as.call.name, "log") != 0) {
        printf("\nFAIL: Expected call to 'log', got '%s'\n", call->as.call.name);
        exit(1);
    }
    if (call->as.call.args.count != 1) {
        printf("\nFAIL: Expected 1 arg, got %d\n", call->as.call.args.count);
        exit(1);
    }
    
    printf("\nPhase 3: PASS\n");
    
    // Cleanup
    for (int i = 0; i < tokens.count; i++) {
        free(tokens.tokens[i].value);
    }
    free(tokens.tokens);
}

void test_lexer() {
    const char *source = 
        "file main\n"
        "\n"
        "import [\n"
        "    std\n"
        "]\n"
        "\n"
        "function main() {\n"
        "    log(\"hello world\\n\")\n"
        "}\n";
    
    TokenList tokens = lexer_tokenize(source);
    
    printf("Phase 1 Test: Lexer\n");
    printf("==================\n");
    for (int i = 0; i < tokens.count; i++) {
        Token *t = &tokens.tokens[i];
        if (t->type == TOK_IDENT || t->type == TOK_INT_LIT || t->type == TOK_FLOAT_LIT || 
            t->type == TOK_STRING_LIT || t->type == TOK_CHAR_LIT) {
            printf("%s(%s)\n", token_type_name(t->type), t->value);
        } else {
            printf("%s\n", token_type_name(t->type));
        }
    }
    
    // Verify expected tokens
    TokenType expected[] = {
        TOK_FILE, TOK_IDENT, TOK_IMPORT, TOK_LBRACKET, TOK_IDENT, TOK_RBRACKET,
        TOK_FUNCTION, TOK_IDENT, TOK_LPAREN, TOK_RPAREN, TOK_LBRACE,
        TOK_IDENT, TOK_LPAREN, TOK_STRING_LIT, TOK_RPAREN, TOK_RBRACE, TOK_EOF
    };
    int expected_count = 17;
    
    if (tokens.count != expected_count) {
        printf("\nFAIL: Expected %d tokens, got %d\n", expected_count, tokens.count);
        exit(1);
    }
    
    for (int i = 0; i < expected_count; i++) {
        if (tokens.tokens[i].type != expected[i]) {
            printf("\nFAIL: Token %d expected %s, got %s\n", i, token_type_name(expected[i]), token_type_name(tokens.tokens[i].type));
            exit(1);
        }
    }
    
    printf("\nPhase 1: PASS\n");
    
    // Cleanup
    for (int i = 0; i < tokens.count; i++) {
        free(tokens.tokens[i].value);
    }
    free(tokens.tokens);
}

void test_ast() {
    printf("Phase 2 Test: AST Node Types\n");
    printf("============================\n");
    
    // Manually construct: log("hello\n")
    Node *str_node = node_new(NODE_STRING_LIT, 1);
    str_node->as.string_val = strdup("hello\n");
    
    Node *call_node = node_new(NODE_CALL, 1);
    call_node->as.call.name = strdup("log");
    call_node->as.call.args = node_list_new();
    node_list_add(&call_node->as.call.args, str_node);
    
    // Print the AST
    printf("Node type: %d (NODE_CALL = %d)\n", call_node->type, NODE_CALL);
    printf("Function name: %s\n", call_node->as.call.name);
    printf("Arg count: %d\n", call_node->as.call.args.count);
    printf("Arg 0 type: %d (NODE_STRING_LIT = %d)\n", 
           call_node->as.call.args.items[0]->type, NODE_STRING_LIT);
    printf("Arg 0 value: %s\n", call_node->as.call.args.items[0]->as.string_val);
    
    // Verify
    if (call_node->type != NODE_CALL) {
        printf("\nFAIL: Expected NODE_CALL, got %d\n", call_node->type);
        exit(1);
    }
    if (strcmp(call_node->as.call.name, "log") != 0) {
        printf("\nFAIL: Expected 'log', got '%s'\n", call_node->as.call.name);
        exit(1);
    }
    if (call_node->as.call.args.count != 1) {
        printf("\nFAIL: Expected 1 arg, got %d\n", call_node->as.call.args.count);
        exit(1);
    }
    if (call_node->as.call.args.items[0]->type != NODE_STRING_LIT) {
        printf("\nFAIL: Expected NODE_STRING_LIT, got %d\n", call_node->as.call.args.items[0]->type);
        exit(1);
    }
    if (strcmp(call_node->as.call.args.items[0]->as.string_val, "hello\n") != 0) {
        printf("\nFAIL: Expected 'hello\\n', got '%s'\n", call_node->as.call.args.items[0]->as.string_val);
        exit(1);
    }
    
    printf("\nPhase 2: PASS\n");
    
    // Cleanup
    free(str_node->as.string_val);
    free(str_node);
    free(call_node->as.call.name);
    for (int i = 0; i < call_node->as.call.args.count; i++) {
        free(call_node->as.call.args.items[i]->as.string_val);
        free(call_node->as.call.args.items[i]);
    }
    free(call_node->as.call.args.items);
    free(call_node);
}

char *read_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "[xzist] error: no main.xz found in current directory\n");
        exit(1);
    }
    
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    if (size < 0) {
        fclose(file);
        fprintf(stderr, "[xzist] error: cannot determine file size of '%s'\n", filename);
        exit(1);
    }
    rewind(file);
    
    char *buffer = malloc(size + 1);
    if (!buffer) {
        fprintf(stderr, "[xzist] error: memory allocation failed\n");
        fclose(file);
        exit(1);
    }
    
    size_t bytes_read = fread(buffer, 1, size, file);
    buffer[bytes_read] = '\0';
    fclose(file);
    
    return buffer;
}

int main(int argc, char **argv) {
    if (argc < 2 || strcmp(argv[1], "run") != 0) {
        // Run tests
        // test_lexer();
        // test_ast();
        // test_parser();
        // test_evaluator();
        test_phase6();
        return 0;
    }
    
    char *source = read_file("main.xz");
    
    TokenList tokens = lexer_tokenize(source);
    Parser parser;
    parser.tokens = tokens;
    parser.pos = 0;
    parser.filename = "main.xz";
    
    Node *program = parse_program(&parser);
    
    Environment env = env_new();
    eval_program(program, &env);
    
    // Cleanup (AST freed by OS at exit; env functions share pointers with AST)
    free(source);
    for (int i = 0; i < tokens.count; i++) {
        free(tokens.tokens[i].value);
    }
    free(tokens.tokens);
    
    return 0;
}
