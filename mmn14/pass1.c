/*
 * File: pass1.c
 *
 * This file contains the implementation of the first pass of a two-pass assembler.
 * The primary purpose of this pass is to scan the assembly code, build a symbol table,
 * and calculate the memory requirements for both the instruction and data segments.
 *
 * During this pass, the assembler identifies all labels and assigns them a memory address
 * based on their location in the code or data image. It also performs basic syntax validation
 * and identifies external and entry symbols. The machine code is partially encoded, but
 * the final addresses for symbols are not resolved until the second pass.
 *
 * This component is part of a larger assembler project, as described in Maman 14 of
 * the "System Programming Laboratory" course.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include "structures.h"
#include "pass1.h"

#define MAX_LINE_LEN 256
#define MAX_LABEL_LEN 31
#define MAX_DATA_IMG 2048
#define MAX_CODE_IMG 2048
#define IC_INIT 100
#define MAX_CODE_RECORDS 1024

/**
 * @brief An array of constant strings representing the machine instructions.
 *
 * Used for instruction lookup and validation.
 */
static const char* instructions[] = 
{
    "mov","cmp","add","sub","not","clr","lea","inc","dec",
    "jmp","bne","red","prn","jsr","rts","stop", NULL
};

/**
 * @brief An array of constant strings representing the assembler directives.
 *
 * Used for directive lookup and validation.
 */
static const char* directives[] = 
{
    ".data",".string",".mat",".extern",".entry", NULL
};
/**
 * @brief An array that stores the number of operands required for each instruction.
 *
 * The index corresponds to the instruction's opcode.
 */
static const int instruction_operand_counts[] = 
{
 2,   2,   2,   2,   1,   1,   2,   1,   1,   1,   1,   1,   1,   1,   0,   0
};
/*
 * @struct AddressingModeValidation
 * @brief Stores information about valid addressing modes for an instruction.
 *
 * @var valid_src_modes A string containing valid source addressing mode numbers.
 * @var valid_dst_modes A string containing valid destination addressing mode numbers.
 */
typedef struct {
    const char* valid_src_modes;
    const char* valid_dst_modes;
} AddressingModeValidation;

 /**
 * @brief A table containing the valid addressing modes for each instruction.
 *
 * The index corresponds to the instruction's opcode.
 */
static const AddressingModeValidation valid_modes[] = 
{
            
    {"0123", "123"},
    {"0123", "0123"},
    {"0123", "123"},
    {"0123", "123"},
    {"", "123"},      
    {"", "123"},       
    {"12", "123"},       
    {"", "123"},      
    {"", "123"},       
    {"", "123"},       
    {"", "123"},       
    {"", "123"},      
    {"", "0123"},     
    {"", "1"},        
    {"", ""},       
    {"", ""}          
};

/*
 * @var codeRecords
 * @brief An array to store records of instructions for the second pass.
 */
CodeRecord codeRecords[MAX_CODE_RECORDS];

/*
 * @var recCount
 * @brief The number of records in the `codeRecords` array.
 */
size_t recCount = 0;
/*
 * @var symTableHead
 * @brief The head of the linked list representing the symbol table.
 */
SymbolNode* symTableHead = NULL;

/*
 * @var codeImg
 * @brief An array representing the machine code image.
 */
unsigned int codeImg[MAX_CODE_IMG];
/*
 * @var codeLen
 * @brief The current length of the code image.
 */
size_t codeLen = 0;
/*
 * @var dataImg
 * @brief An array representing the data image.
 */
unsigned int dataImg[MAX_DATA_IMG];

/*
 * @var dataLen
 * @brief The current length of the data image.
 */
size_t dataLen = 0;

static int is_mode_valid(int mode, const char* valid_list);
static int is_valid_label(const char* label);
void error(int lineNo, const char* fmt, ...);
void trim(char* s);
static int is_reserved(const char* token);
static int add_symbol(const char* name, int value, SymbolType type, int lineNo);
Symbol* find_symbol(const char* name);
static DirectiveType get_directive_type(const char* token);
static int parse_number(const char* token, long* out);
static char* parse_index_from_mat(char* operands, long* n);
static void process_data_directive(char* operands, int lineNo);
static void process_string_directive(char* operands, int lineNo);
static void process_mat_directive(char* operands, int lineNo);
static int process_extern_directive(char* operands, int lineNo);
static int process_entry_directive(char* operands, int lineNo);
static int is_valid_mat_addressing(const char* operand);
int addressing_mode(const char* operand);
static size_t encode_instruction(char* line, int lineNo);


/**
 * @brief Checks if an addressing mode is valid for a given instruction by checking if the mode is in a list of valid modes.
 * @param mode The mode to check.
 * @param valid_list A string of valid modes (e.g., "0123").
 * @return 1 if the mode is valid, 0 otherwise.
 */
static int is_mode_valid(int mode, const char* valid_list) 
{
    char mode_char;
    if (mode == -1) 
    { 
        return strlen(valid_list) == 0;
    }
    mode_char = mode + '0';
    return strchr(valid_list, mode_char) != NULL;
}
/**
 * @brief Validates an assembly label. A valid label must be no longer than 31 characters, start with an alphabetic character, and contain only alphanumeric characters. It cannot be a reserved word.
 * @param label The label string to check.
 * @return 1 if the label is valid, 0 otherwise.
 */
static int is_valid_label(const char* label)
{
    int i;
    if (strlen(label) > MAX_LABEL_LEN) 
    {
        return 0; 
    }
    if (!isalpha((unsigned char)label[0])) 
    {
        return 0; 
    }
    for (i = 1; label[i] != '\0'; i++) 
    {
        if (!isalnum((unsigned char)label[i])) 
	{
            return 0; 
        }
    }
    if (is_reserved(label)) 
    {
        return 0; 
    }
    return 1;
}
/**
 * @brief Prints a formatted error message to the standard error stream, including the line number.
 * @param lineNo The line number where the error occurred.
 * @param fmt The format string.
 * @param ... The arguments for the format string.
 */
void error(int lineNo, const char* fmt, ...) 
{
    va_list ap;
    fprintf(stderr, "line %d: ", lineNo);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
     
}
/**
 * @brief Removes leading and trailing whitespace from a string in-place.
 * @param s The string to trim.
 */
void trim(char* s)
{
    char* p = s;
    size_t len;
    while (*p && isspace((unsigned char)*p)) ++p;
    if (p != s) memmove(s, p, strlen(p) + 1);
    len = strlen(s);
    while (len && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
}
/**
 * @brief Checks if a given token is a reserved word (instruction or directive).
 * @param token The token to check.
 * @return 1 if the token is a reserved word, 0 otherwise.
 */
static int is_reserved(const char* token) 
{
    const char** p;
    for (p = instructions; *p; ++p) if (strcmp(token, *p) == 0) 
	return 1;
    for (p = directives; *p; ++p) if (strcmp(token, *p) == 0) 
	return 1;
    return 0;
}
/**
 * @brief Adds a new symbol to the symbol table (a linked list).
 * @param name The name of the symbol.
 * @param value The initial value (address) of the symbol.
 * @param type The type of the symbol.
 * @param lineNo The line number of the symbol's definition.
 * @return 1 on success, 0 on failure (e.g., duplicate symbol name or memory allocation error).
 */
static int add_symbol(const char* name, int value, SymbolType type, int lineNo)
{
    SymbolNode* node;
    if (find_symbol(name)) 
	{
        error(lineNo, "duplicate symbol %s", name);
        return 0;
	}
    node = (SymbolNode*)malloc(sizeof(SymbolNode));
    if (!node) 
	{
        error(lineNo, "memory allocation failed");
        return 0;
	}
    strncpy(node->symbol.name, name, MAX_LABEL_LEN);
    node->symbol.value = value;
    node->symbol.type = type;
    node->next = symTableHead;
    symTableHead = node;
    return 1;
}

/**
 * @brief Searches for a symbol by its name in the symbol table.
 * @param name The name of the symbol to find.
 * @return A pointer to the symbol's data if found, NULL otherwise.
 */
Symbol* find_symbol(const char* name) 
{
    SymbolNode* node = symTableHead;
    while (node) 
    {
        if (strcmp(node->symbol.name, name) == 0)
            return &node->symbol;
        node = node->next;
    }
    return NULL;
}
/**
 * @brief Identifies the type of a directive based on its string token.
 * @param token The string token of the directive.
 * @return The corresponding DirectiveType enum value. Returns DIR_UNKNOWN if no match is found.
 */
static DirectiveType get_directive_type(const char* token) 
{
    if (strcmp(token, ".data") == 0) return DIR_DATA;
    if (strcmp(token, ".string") == 0) return DIR_STRING;
    if (strcmp(token, ".mat") == 0) return DIR_MAT;
    if (strcmp(token, ".extern") == 0) return DIR_EXTERN;
    if (strcmp(token, ".entry") == 0) return DIR_ENTRY;
    return DIR_UNKNOWN;
}

/**
 * @brief Processes the .entry directive. In the first pass, it adds the symbol to the symbol table if it doesn't exist. The actual marking as an entry symbol is done in the second pass.
 * @param operands The operand string containing the label.
 * @param lineNo The line number of the directive.
 * @return 1 on success, 0 on failure (e.g., missing or invalid label).
 */
static int process_entry_directive(char* operands, int lineNo)
{
    SymbolNode* n;
    char temp_label[MAX_LABEL_LEN + 1];
    char* end_of_label;

    trim(operands);
    if (!*operands)
    {
        error(lineNo, "Missing label for .entry directive");
        return 0;
    }

    if (sscanf(operands, "%s", temp_label) != 1)
    {
        error(lineNo, "Invalid format for .entry directive");
        return 0;
    }
  
    end_of_label = operands + strlen(temp_label);
    
    trim(end_of_label);
    if (*end_of_label != '\0') 
    {
        error(lineNo, "Extraneous text after label in .entry directive");
        return 0;
    }

    
    n = symTableHead;
    while (n)
    {
        if (strcmp(n->symbol.name, temp_label) == 0)
        {
            n->symbol.type = SYM_ENTRY;
            return 1;
        }
        n = n->next;
    }
   
    add_symbol(temp_label, 0, SYM_ENTRY, lineNo);
    return 1;
}
/**
 * @brief Processes the .data directive. It parses a comma-separated list of numbers and stores them in the data image.
 * @param operands The operand string.
 * @param lineNo The line number.
 */
static void process_data_directive(char* operands, int lineNo)
{
    char* current = operands;
    char* end_of_number;
    long num;
    int expecting_comma = 0;

    trim(current);

    if (*current == '\0') 
    {
        error(lineNo, "Missing data");
        return;
    }

    while (*current)
    {
        if (expecting_comma) 
	{
            if (*current != ',') 
	    {
                error(lineNo, "Missing comma between operands");
                return;
            }
            current++;
            expecting_comma = 0;
        }

        
        while (isspace((unsigned char)*current)) 
	{
            current++;
        }

        if (*current == '\0' && expecting_comma) 
	{
            error(lineNo, "Trailing comma after end of command");
            return;
        }

       
        if (*current == ',') 
 	{
            error(lineNo, "Multiple consecutive commas");
            return;
        }

       
        num = strtol(current, &end_of_number, 10);
        
        
        if (end_of_number == current) 
	{
            error(lineNo, "Trailing comma");
            return;
        }

       
        while (isspace((unsigned char)*end_of_number)) 
	{
            end_of_number++;
        }
        if (*end_of_number != '\0' && *end_of_number != ',') 
	{
            error(lineNo, "Invalid number format");
            return;
        }
        current = end_of_number;

        
        if (dataLen >= MAX_DATA_IMG) 
	{
            error(lineNo, "data image overflow");
            return;
        }
        
        dataImg[dataLen++] = (unsigned int)num & 0xFFFF;
        expecting_comma = 1;
    }
}
/**
 * @brief Processes the .string directive. It parses a string literal and stores its ASCII values in the data image, followed by a null terminator.
 * @param operands The operand string containing the string literal.
 * @param lineNo The line number.
 */
static void process_string_directive(char* operands, int lineNo) 
{
    size_t len;
    char* p;

    trim(operands);
    len = strlen(operands);

   
    if (len == 0) 
    {
        error(lineNo, "Empty string directive");
        return;
    }

  
    if (operands[0] != '"') 
    {
        error(lineNo, "Missing quotes");
        return;
    }

    if (operands[len - 1] != '"')
    {
        error(lineNo, "Unclosed string");
        return;
    }

    
    operands[len - 1] = '\0';
    p = operands + 1;

    
    while (*p) 
    {
        if (*p == '\\') 
	{
            error(lineNo, "Invalid escape sequence");
            return;
        }
        if (dataLen >= MAX_DATA_IMG) 
	{
            error(lineNo, "data image overflow");
            return;
        }
        dataImg[dataLen++] = (unsigned int)(*p++);
    }
    dataImg[dataLen++] = 0;
}
/**
 * @brief Parses a number from a token string.
 * @param token The string to parse.
 * @param out Pointer to a long to store the parsed number.
 * @return 1 on success, 0 on failure.
 */
static int parse_number(const char* token, long* out) 
{
    char* endptr;
    const char* p = token;
    long val;
    while (*p && isspace((unsigned char)*p)) 
    {
        p++;
    }

    if (!*p)
    { 
        return 0;
    }
    val = strtol(token, &endptr, 10);
    if (*endptr != '\0') 
	return 0;
	*out = val;
	return 1;
}
/**
 * @brief Parses a matrix index from an operand string, extracting the number within brackets.
 * @param operands The operand string (e.g., "[2]").
 * @param n Pointer to a long to store the parsed number.
 * @return A pointer to the character after the closing bracket, or NULL on error.
 */
static char* parse_index_from_mat(char* operands, long* n) 
{
	int i, j, len;
	char number_string[20];
	len = (int)strlen(operands);
	if (len < 3) 
		return NULL;
	if (operands[0] != '[') 
		return NULL;
	i = 1;
	j = 0;
	while ((operands[i] != ']') && (operands[i] != '\0')) 
	{
		number_string[j] = operands[i];
		j++;
		i++;
	}
	if (operands[i] != ']') 
		return NULL;
	number_string[j] = '\0';
	if (!parse_number(number_string, n)) 
		return NULL;	
	return &(operands[i + 1]);
}
/**
 * @brief Processes the .mat directive, parsing the dimensions and optional initial values, and storing them in the data image.
 * @param operands The operand string for the matrix.
 * @param lineNo The line number.
 */
static void process_mat_directive(char* operands, int lineNo) 
{
	long rows;
	long cols;
	long num;
	int expected;
	int i;
	char* tok;
	trim(operands);
	operands = parse_index_from_mat(operands, &rows);
	if (operands == NULL)
	{
		error(lineNo, ".mat format");
		return;
	}

	operands = parse_index_from_mat(operands, &cols);
	if (operands == NULL) 
	{
		error(lineNo, ".mat format");
		return;
	}

	trim(operands);
	tok = strtok(operands, ",");
	expected = (int)(rows * cols);
	
	for (i = 0; i < expected; ++i) 
	{
		if (!tok) 
		{
			while (i < expected)
			{
				if (dataLen >= MAX_DATA_IMG) 
				{
					error(lineNo, "data image overflow"); 
					return; 
				}
				dataImg[dataLen++] = 0;
				i++;
			}
			return;
		}
		
		trim(tok);
		if (!parse_number(tok, &num)) 
		{ 
			error(lineNo, ".mat non-numeric"); 
			return; 
		}
		if (dataLen >= MAX_DATA_IMG) 
		{
			error(lineNo, "data image overflow"); 
			return; 
		}
		dataImg[dataLen++] = (unsigned int)num & 0xFFFF;
		tok = strtok(NULL, ",");
	}
}

/**
 * @brief Processes the .extern directive. It adds a symbol to the symbol table with the type SYM_EXTERN and a value of 0.
 * @param operands The operand string containing the label.
 * @param lineNo The line number.
 * @return 1 on success, 0 on failure.
 */
static int process_extern_directive(char* operands, int lineNo)
{
    char temp_label[MAX_LABEL_LEN + 1];
    char* end_of_label;
    trim(operands);
    if (!*operands)
    {
        error(lineNo, "Missing label for .extern directive");
        return 0;
    }

    if (sscanf(operands, "%s", temp_label) != 1)
    {
        error(lineNo, "Invalid format for .extern directive");
        return 0;
    }

    if (!is_valid_label(temp_label))
    {
        error(lineNo, "Invalid label name '%s' for .extern", temp_label);
        return 0;
    }
    
    
    end_of_label = operands + strlen(temp_label);
    trim(end_of_label);
    if (*end_of_label != '\0') {
        error(lineNo, "Extraneous text after label in .extern directive");
        return 0;
    }
    
    add_symbol(temp_label, 0, SYM_EXTERN, lineNo);
    return 1;
}
/**
 * @brief Checks if an operand string has valid matrix addressing syntax.
 * @param operand The operand string.
 * @return 1 if valid, 0 otherwise.
 */
static int is_valid_mat_addressing(const char* operand)
{
    const char* p = operand;
    const char* bracket1_open;
    const char* bracket1_close;
    const char* bracket2_open;
    const char* bracket2_close;
    long reg_num1, reg_num2;
    char reg_str1[5], reg_str2[5];

    
    bracket1_open = strchr(p, '[');
    if (!bracket1_open) return 0;
    
   
    bracket1_close = strchr(bracket1_open, ']');
    if (!bracket1_close) return 0;

  
    if (bracket1_close - bracket1_open - 1 >= sizeof(reg_str1)) return 0;
    strncpy(reg_str1, bracket1_open + 1, bracket1_close - bracket1_open - 1);
    reg_str1[bracket1_close - bracket1_open - 1] = '\0';
    
    
    if (sscanf(reg_str1, "r%ld", &reg_num1) != 1 || reg_num1 < 0 || reg_num1 > 7) return 0;

    
    p = bracket1_close + 1;
    
   
    bracket2_open = strchr(p, '[');
    if (!bracket2_open) return 0;

  
    bracket2_close = strchr(bracket2_open, ']');
    if (!bracket2_close) return 0;

   
    if (bracket2_close - bracket2_open - 1 >= sizeof(reg_str2)) return 0;
    strncpy(reg_str2, bracket2_open + 1, bracket2_close - bracket2_open - 1);
    reg_str2[bracket2_close - bracket2_open - 1] = '\0';

   
    if (sscanf(reg_str2, "r%ld", &reg_num2) != 1 || reg_num2 < 0 || reg_num2 > 7) return 0;
    
    
    p = bracket2_close + 1;
    while (*p && isspace(*p)) p++;
    if (*p != '\0') return 0;
    
    return 1;
}
/**
 * @brief Determines the addressing mode of a given operand.
 * @param operand The operand string.
 * @return The addressing mode number (0 for immediate, 1 for direct, 2 for matrix, 3 for register direct). Returns a negative value for different types of errors.
 */
int addressing_mode(const char* operand)
{
    long reg_num;
    long num;
    char* endptr;

    if (!operand || !*operand)
        return -1;
    if (operand[0] == '#')
    {
       if (parse_number(operand + 1, &num)) 
	{
            return 0;
	} 
	else
	{
            return -2; 
	}
    }
       if (strchr(operand, '['))
       {
	if (is_valid_mat_addressing(operand)) 
	{
            return 2;
	} 
	else 
	{ 
            return -3; 
        }
       }

    if (operand[0] == 'r') 
    {
        if (strlen(operand) == 2 && isdigit((unsigned char)operand[1])) 
	{
            reg_num = strtol(operand + 1, &endptr, 10);
            if (*endptr == '\0' && reg_num >= 0 && reg_num <= 7) 
	    {
                return 3;
            }
        }
    }
    if (strchr(operand, '['))
        return 2;
    if (is_valid_label(operand))
        return 1;
    return -1;
}
/**
 * @brief Encodes an instruction into the code image. This function performs syntax validation and calculates the length of the encoded instruction.
 * @param line The full line of the instruction.
 * @param lineNo The line number.
 * @return The number of words the instruction occupies in memory, or 0 on error.
 */
static size_t encode_instruction(char* line, int lineNo) 
{
	char op[MAX_LABEL_LEN + 1];
	char label[MAX_LABEL_LEN + 1];
	char operand1[MAX_LINE_LEN];
	char operand2[MAX_LINE_LEN];
	int opIndex;
	char* rest_of_line;
	int srcMode, dstMode;
	size_t L;
	char* p;
	char* colon_ptr;
	size_t label_len;
	int idx;
	int src_reg, dst_reg;
	unsigned int first_word;
        int required_operands; 
        char* comma;
	size_t len1;

	operand1[0] = '\0';
	operand2[0] = '\0';
	p = line;
	trim(p);

	label[0] = '\0';
	colon_ptr = strchr(p, ':');
	if (colon_ptr) 
	{
		label_len = colon_ptr - p;
		if (label_len > MAX_LABEL_LEN) 
		{
			error(lineNo, "label is too long");
			return 0;
		}
		strncpy(label, p, label_len);
		label[label_len] = '\0';
		p = colon_ptr + 1;
		trim(p);
	}
	if (sscanf(p, "%31s", op) != 1) 
	{
		if (label[0] != '\0') 
			error(lineNo, "empty instruction after label");
			return 0;
	}
	
	opIndex = -1;
	for (idx = 0; instructions[idx]; ++idx) 
	{
		if (strcmp(op, instructions[idx]) == 0) 
		{
			opIndex = idx;
			break;
		}
	}
	if (opIndex == -1) 
	{
		error(lineNo, "unknown opcode: %s", op);
		return 0;
	}
	
	rest_of_line = p + strlen(op);
	trim(rest_of_line);
	
    required_operands = instruction_operand_counts[opIndex];
    comma = strchr(rest_of_line, ',');

    if (required_operands == 2) 
    {
        if (!*rest_of_line) 
	{
            
            error(lineNo, "Missing operands for instruction '%s'");
            return 0; 
        }
        if (!comma) 
	{
          
            error( lineNo, "Missing comma between operands");
            return 0;
        }
        
      
        if (strchr(comma + 1, ',')) 
	{
            error( lineNo, "Extra comma at the end");
            return 0;
        }

       
        len1 = comma - rest_of_line;
        strncpy(operand1, rest_of_line, len1);
        operand1[len1] = '\0';
        strcpy(operand2, comma + 1);
        
        trim(operand1);
        trim(operand2);
	
	if (*operand1) {
        if (operand1[0] == 'r' && strlen(operand1) > 2) 
	{
      	  if (!isdigit(operand1[2])) 
	  {
            error(lineNo, "Invalid register format: '%s'", operand1);
            return 0;
	  }
	}
    srcMode = addressing_mode(operand1);
    
    if (srcMode == -1 && operand1[0] == 'r') 
    {
        error(lineNo, "Invalid register number: '%s'", operand1);
        return 0;
    }
} 
else 
{
    srcMode = -1;
}

if (*operand2) 
{
    if (operand2[0] == 'r' && strlen(operand2) > 2) 
    {
        if (!isdigit(operand2[2])) {
            error(lineNo, "Invalid register format: '%s'", operand2);
            return 0;
        }
    }
    dstMode = addressing_mode(operand2);
    if (dstMode == -1 && operand2[0] == 'r') {
        error(lineNo, "Invalid register number: '%s'", operand2);
        return 0;
    }
}
    else
 {
    dstMode = -1;
}

        if (!*operand1 || !*operand2) 
{
            error(lineNo, "Missing an operand");
            return 0;
        }

    } 
	else if (required_operands == 1) 
{
        if (!*rest_of_line) {
            error(lineNo, "Missing operand for instruction '%s'");
            return 0;
        }
        if (comma) 
{
            error( lineNo, "Illegal comma for one-operand instruction");
            return 0;
        }
        strcpy(operand2, rest_of_line); 
        trim(operand2);

    } else { 
        if (*rest_of_line) {
            error( lineNo, "Too many operands for zero-operand instruction '%s'");
            return 0;
        }
       
    }

	
	srcMode = (*operand1) ? addressing_mode(operand1) : -1;
	if (srcMode == -2) {
    error(lineNo, "Invalid immediate format: '%s'", operand1);
    return 0;
}
if (srcMode == -3) {
        error(lineNo, "Invalid matrix addressing format for source operand");
        return 0;
    }
	dstMode = (*operand2) ? addressing_mode(operand2) : -1;
         if (dstMode == -3) {
        error(lineNo, "Invalid matrix addressing format for destination operand");
        return 0;
    }

	if (required_operands == 2)
	{
        if (!is_mode_valid(srcMode, valid_modes[opIndex].valid_src_modes)) 
	{
        error(lineNo, "Invalid source addressing mode for instruction '%s'", op);
        return 0; 
        }
         if (!is_mode_valid(dstMode, valid_modes[opIndex].valid_dst_modes)) 
	{
        error(lineNo, "Invalid destination addressing mode for instruction '%s'", op);
        return 0;
        }
	} else if (required_operands == 1) 
	{
    
        if (!is_mode_valid(dstMode, valid_modes[opIndex].valid_dst_modes)) 
	{
        error(lineNo, "Invalid addressing mode for instruction '%s'", op);
        return 0;
        }
        }

	if ((srcMode == -1 && dstMode == -1) && strcmp(op, "rts") != 0 && strcmp(op, "stop") != 0) 
	{
		error(lineNo, "missing operands");
		return 0;
	}

	L = 1;
        if (srcMode != -1) 
	{
	if (srcMode == 3)      
		L += 1; 
        else if (srcMode == 2) 
		L += 2; 
        else                   
		L += 1; 
        }

       if (dstMode != -1) 
	{
       if (dstMode == 3)      
		L += 1;
       else if (dstMode == 2) 
		L += 2;
       else
		L += 1;
       }

       if (srcMode == 3 && dstMode == 3) 
		L -= 1;

	if (codeLen + L >= MAX_CODE_IMG) 
	{
		error(lineNo, "code image overflow");
		return L;
	}

	first_word = 0;
	first_word |= (opIndex << 6);
	first_word |= ((srcMode == -1) ? 0 : srcMode) << 4;
	first_word |= ((dstMode == -1) ? 0 : dstMode) << 2;
	codeImg[codeLen++] = first_word;
	if (srcMode == 0) 
	{
		long num;
		parse_number(operand1 + 1, &num);
		codeImg[codeLen++] = (unsigned int)num << 2 | 0;
	}

	if (srcMode == 3 && dstMode == 3) 
	{
		src_reg = operand1[1] - '0';
		dst_reg = operand2[1] - '0';
		codeImg[codeLen++] = (src_reg << 6) | (dst_reg << 2) | 0;
	}
	else
 	{
		if (srcMode == 3) 
		{
			src_reg = operand1[1] - '0';
			codeImg[codeLen++] = (src_reg << 6) | 0;
		}
		if (dstMode == 3) 
		{
			dst_reg = operand2[1] - '0';
			codeImg[codeLen++] = (dst_reg << 2) | 0;
		}
	}

	codeRecords[recCount].ic = codeLen - L + IC_INIT;
	codeRecords[recCount].L = L;
	recCount++;
	codeLen = (codeRecords[recCount-1].ic - IC_INIT) + L;

	
	return L;
}
/**
 * @brief The main function for the first pass of the assembler.
 *
 * This function reads the preprocessed `.am` file line by line. It identifies labels, directives, and instructions,
 * and populates the symbol table and data/code images. It performs initial syntax and validation checks.
 * After the first pass, it updates the addresses of data symbols to account for the code image size.
 *
 * @param basename The base name of the input file (without extension).
 * @return 1 if any errors were found during the pass, 0 otherwise.
 */
int pass1(const char* basename) 
{
    char amName[256];
    FILE* fp;
    size_t IC = IC_INIT, DC = 0;
    char line[MAX_LINE_LEN];
    int lineNo = 0, errors = 0;
    SymbolNode* node;
    char* ptr;
    char label[MAX_LABEL_LEN + 2];
    char word[MAX_LABEL_LEN + 1];
    DirectiveType dirType;
    size_t L;
    char* colon_ptr;
    sprintf(amName, "%s.am", basename);
    fp = fopen(amName, "r");
    if (!fp)
 	{
        perror(amName);
        return 1;
	}

    while (fgets(line, sizeof(line), fp)) 
	{
        ++lineNo;
        trim(line);
        if (*line == '\0' || *line == ';') 
		continue;

        ptr = line;
        label[0] = '\0';
	if (sscanf(ptr, "%s", label) == 1 && (colon_ptr = strchr(label, ':'))) 
	{
    *colon_ptr = '\0'; 
    if (!is_valid_label(label)) 
    {
        error(lineNo, "invalid label name '%s'", label);
        errors = 1;
        continue;
    }
    ptr = strchr(ptr, ':') + 1;
    trim(ptr);
    } 
    else 
    {
    label[0] = '\0';
    }
        word[0] = '\0';
        sscanf(ptr, "%31s", word);
        dirType = get_directive_type(word);
        if (dirType != DIR_UNKNOWN)
	{
	    if (*label && (dirType == DIR_EXTERN || dirType == DIR_ENTRY)) 
	    {
            error(lineNo, "Label on a .extern or .entry directive is meaningless and will be ignored");
       
            }
            ptr += strlen(word);
            trim(ptr);
            switch (dirType)
		 {
                case DIR_DATA:   if (*label) add_symbol(label, (int)DC, SYM_DATA, lineNo); process_data_directive(ptr, lineNo); 
			break;
                case DIR_STRING: if (*label) add_symbol(label, (int)DC, SYM_DATA, lineNo); process_string_directive(ptr, lineNo); 
			break;
                case DIR_MAT:    if (*label) add_symbol(label, (int)DC, SYM_DATA, lineNo); process_mat_directive(ptr, lineNo); 
			break;
                case DIR_EXTERN:
                    if (!process_extern_directive(ptr, lineNo))
                        errors = 1;
			break;
                default:
			break;
	         }
            DC = dataLen;
            continue;
        }

        if (*label) {
        if (!add_symbol(label, (int)IC, SYM_CODE, lineNo)) 
	{
        errors = 1;
        
        continue; 
	}
}

	L = encode_instruction(ptr, lineNo);
	if (L == 0) 
	{ 
        errors = 1;
        continue; 
	}
	IC += L;

}
	for (node = symTableHead; node; node = node->next)

	if (node->symbol.type == SYM_DATA)
		node->symbol.value += (int)IC;
		codeLen = (size_t)(IC - IC_INIT);
		dataLen = DC;
		rewind(fp);
		lineNo = 0;
		while (fgets(line, sizeof(line), fp))
		{
			++lineNo;
			trim(line);
			if (*line == '\0' || *line == ';') 
				continue;

			ptr = line;
			label[0] = '\0';

			if (sscanf(ptr, "%s", label) == 1 && strchr(label, ':')) 
			{
				label[strlen(label) - 1] = '\0';
				ptr = strchr(ptr, ':') + 1;
				trim(ptr);
				if (is_reserved(label)) 
				{
					continue;
				}
			}
			else 
			{
				label[0] = '\0';
			}

			word[0] = '\0';
			sscanf(ptr, "%31s", word);
			dirType = get_directive_type(word);

			if (dirType != DIR_UNKNOWN)
			 {
				ptr += strlen(word);
				trim(ptr);
				switch (dirType)
				 {
				case DIR_ENTRY:
                    if (!process_entry_directive(ptr, lineNo))
                        errors = 1;
                    break;
				default: break;
				}
				continue;
			}
		}
		fclose(fp);
		return errors;
}

