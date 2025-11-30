#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

// Token structure (matches your lexer output)
typedef struct {
    char type[26];        
    char lexeme[100];
    int line;
} Token;

// Global token array and current position
Token* tokens = NULL;
int tokenCount = 0;
int currentIndex = 0;

/**
 * Read tokens from SymbolTable.txt
 * Returns: number of tokens loaded, or -1 on error
 */
int loadSymbolTable(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file '%s'\n", filename);
        return -1;
    }

    // Skip header lines
    char line[256];
    fgets(line, sizeof(line), file); // TOKEN TABLE
    fgets(line, sizeof(line), file); // ===========
    fgets(line, sizeof(line), file); // (blank)
    fgets(line, sizeof(line), file); // Column headers
    fgets(line, sizeof(line), file); // Separator line

    // Count tokens
    long startPos = ftell(file);
    tokenCount = 0;
    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "Total", 5) == 0) break;
        tokenCount++;
    }

    // Allocate memory
    tokens = (Token*)malloc(tokenCount * sizeof(Token));
    if (!tokens) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        fclose(file);
        return -1;
    }

    // Read tokens
    fseek(file, startPos, SEEK_SET);
    int index = 0;
    int lineNumber = 1;

    while (fgets(line, sizeof(line), file) && index < tokenCount) {
        if (strncmp(line, "Total", 5) == 0) break;
        
        // Parse format: "No. | Type | Lexeme"
        char* firstPipe = strchr(line, '|');
        char* secondPipe = firstPipe ? strchr(firstPipe + 1, '|') : NULL;
        
        if (firstPipe && secondPipe) {
            // Extract type (between first and second pipe)
            int typeStart = (firstPipe - line) + 1;
            int typeEnd = (secondPipe - line) - 1;
            int typeLen = 0;
            
            // Trim spaces and copy type
            for (int i = typeStart; i < typeEnd && typeLen < 25; i++) {
                if (line[i] != ' ' || (typeLen > 0 && tokens[index].type[typeLen-1] != ' ')) {
                    tokens[index].type[typeLen++] = line[i];
                }
            }
            // Trim trailing spaces
            while (typeLen > 0 && tokens[index].type[typeLen-1] == ' ') typeLen--;
            tokens[index].type[typeLen] = '\0';
            
            // Extract lexeme (after second pipe)
            int lexemeStart = (secondPipe - line) + 1;
            int lexemeLen = 0;
            
            // Trim spaces and copy lexeme
            int startCopying = 0;
            for (int i = lexemeStart; line[i] != '\0' && line[i] != '\n' && lexemeLen < 99; i++) {
                if (line[i] != ' ') startCopying = 1;
                if (startCopying) {
                    tokens[index].lexeme[lexemeLen++] = line[i];
                }
            }
            // Trim trailing spaces
            while (lexemeLen > 0 && tokens[index].lexeme[lexemeLen-1] == ' ') lexemeLen--;
            tokens[index].lexeme[lexemeLen] = '\0';
            
            tokens[index].line = lineNumber;
            
            if (strcmp(tokens[index].type, "NEWLINE") == 0) {
                lineNumber++;
            }
            
            index++;
        }
    }

    tokenCount = index;
    fclose(file);
    
    // Initialize current position
    currentIndex = 0;
    
    return tokenCount;
}

/**
 * Get current token
 */
Token getCurrentToken() {
    if (currentIndex >= 0 && currentIndex < tokenCount) {
        return tokens[currentIndex];
    }
    Token eof = {"EOF", "", -1};
    return eof;
}

/**
 * Get token at specific index
 */
Token getTokenAt(int index) {
    if (index >= 0 && index < tokenCount) {
        return tokens[index];
    }
    Token eof = {"EOF", "", -1};
    return eof;
}

/**
 * Move to next token
 */
void advance() {
    if (currentIndex < tokenCount - 1) {
        currentIndex++;
    } else {
        currentIndex = tokenCount;
    }
}

/**
 * Check if current token matches type (without consuming)
 */
bool check(const char* type) {
    if (currentIndex >= tokenCount) return false;
    return strcmp(tokens[currentIndex].type, type) == 0;
}

/**
 * Match token type and advance if matches
 */
bool match(const char* type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

/**
 * Check if at end of tokens
 */
bool isAtEnd() {
    return currentIndex >= tokenCount;
}

/**
 * Reset to beginning
 */
void reset() {
    currentIndex = 0;
}

/**
 * Free allocated memory
 */
void cleanup() {
    if (tokens) {
        free(tokens);
        tokens = NULL;
    }
    tokenCount = 0;
    currentIndex = 0;
}

/**
 * Export tokens to a file for parser consumption
 */
void exportForParser(const char* outputFile) {
    FILE* file = fopen(outputFile, "w");
    if (!file) {
        fprintf(stderr, "Error: Cannot create output file '%s'\n", outputFile);
        return;
    }
    
    fprintf(file, "=== TOKEN STREAM FOR PARSER ===\n");
    fprintf(file, "Total Tokens: %d\n\n", tokenCount);
    
    for (int i = 0; i < tokenCount; i++) {
        fprintf(file, "%d|%s|%s|%d\n", 
                i, 
                tokens[i].type, 
                tokens[i].lexeme, 
                tokens[i].line);
    }
    
    fclose(file);
    printf("Token stream exported to: %s\n", outputFile);
}

/**
 * Print token statistics
 */
void printStatistics() {
    int commentCount = 0;
    int keywordCount = 0;
    int identifierCount = 0;
    int literalCount = 0;
    int operatorCount = 0;
    
    for (int i = 0; i < tokenCount; i++) {
        if (strstr(tokens[i].type, "COMMENT")) {
            commentCount++;
        } else if (strstr(tokens[i].type, "KEYWORD")) {
            keywordCount++;
        } else if (strcmp(tokens[i].type, "IDENTIFIER") == 0) {
            identifierCount++;
        } else if (strcmp(tokens[i].type, "INTEGER") == 0 || 
                   strcmp(tokens[i].type, "FLOAT") == 0 ||
                   strcmp(tokens[i].type, "STRING") == 0 ||
                   strcmp(tokens[i].type, "CHAR") == 0) {
            literalCount++;
        } else if (strstr(tokens[i].type, "ARITHMETIC") ||
                   strstr(tokens[i].type, "RELATIONAL") ||
                   strstr(tokens[i].type, "LOGICAL") ||
                   strstr(tokens[i].type, "ASSIGNMENT")) {
            operatorCount++;
        }
    }
    
    printf("\n=== TOKEN STATISTICS ===\n");
    printf("Total Tokens:  %d\n", tokenCount);
    printf("Comments:      %d\n", commentCount);
    printf("Keywords:      %d\n", keywordCount);
    printf("Identifiers:   %d\n", identifierCount);
    printf("Literals:      %d\n", literalCount);
    printf("Operators:     %d\n", operatorCount);
    printf("========================\n\n");
}

// ==================== MAIN ====================

int main() {
    printf("=== Symbol Table Reader for Parser ===\n\n");
    
    // Try to load symbol table from multiple locations
    int count = loadSymbolTable("SymbolTable.txt");
    if (count < 0) {
        count = loadSymbolTable("Lexical-Analyzer/SymbolTable.txt");
        if (count < 0) {
            count = loadSymbolTable("../SymbolTable.txt");
            if (count < 0) {
                printf("ERROR: Could not load SymbolTable.txt\n");
                printf("Tried locations:\n");
                printf("  - ./SymbolTable.txt\n");
                printf("  - ./Lexical-Analyzer/SymbolTable.txt\n");
                printf("  - ../SymbolTable.txt\n");
                return 1;
            }
        }
    }
    
    printf("✓ Loaded %d tokens successfully\n\n", count);
    
    // Print statistics
    printStatistics();
    
    // Export tokens for parser
    exportForParser("ParserInput.txt");
    
    // Display sample tokens
    printf("=== Sample Token Stream (First 30) ===\n");
    printf("%-4s | %-25s | %-30s | Line\n", "Idx", "Type", "Lexeme");
    printf("-----+---------------------------+--------------------------------+------\n");
    
    for (int i = 0; i < 30 && i < tokenCount; i++) {
        printf("%-4d | %-25s | %-30s | %d\n", 
               i, 
               tokens[i].type, 
               tokens[i].lexeme, 
               tokens[i].line);
    }
    
    if (tokenCount > 30) {
        printf("... (%d more tokens)\n", tokenCount - 30);
    }
    
    printf("\n=== Token Stream Ready for Parser ===\n");
    printf("Tokens loaded in memory: %d\n", tokenCount);
    printf("Current position: %d\n", currentIndex);
    printf("Parser can now use: getCurrentToken(), advance(), check(), match()\n");
    
    // Example: Show how parser would consume tokens
    printf("\n=== Example: Token Consumption ===\n");
    reset();
    
    int consumed = 0;
    while (!isAtEnd() && consumed < 5) {
        Token t = getCurrentToken();
        
        // Skip comments and newlines for demo
        if (check("COMMENT") || check("COMMENT_MULTI") || check("NEWLINE")) {
            printf("Skipping: [%s]\n", t.type);
            advance();
            continue;
        }
        
        printf("Consumed: [%-25s] '%s'\n", t.type, t.lexeme);
        advance();
        consumed++;
    }
    
    printf("\n=== Ready for Parser Integration ===\n");
    printf("Next step: Include this reader in your parser.c\n");
    
    // Cleanup
    cleanup();
    
    return 0;
}