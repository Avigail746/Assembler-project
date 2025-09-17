/*
 * File: pass2.c
 *
 * This file implements the second pass of the assembler. The purpose of this pass is to
 * complete the machine code generation by resolving the addresses of symbols that were
 * identified and stored in the symbol table during the first pass. It also generates the
 * output files: .ob for the object code, .ent for entry points, and .ext for external symbols.
 *
 * This component is a critical part of the assembler project for the "System Programming
 * Laboratory" course, ensuring that all symbolic references are correctly
 * translated into absolute or relocatable addresses.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "structures.h"

#define MAX_LINE_LEN 256
#define MAX_LABEL_LEN 31
#define IC_INIT 100
#define MAX_DATA_IMG 2048

/*
 * @var instructions
 * @brief An array of constant strings representing the machine instructions.
 *
 * Used for instruction lookup and validation.
 */
static const char* instructions[] = 
{
    "mov","cmp","add","sub","not","clr","lea","inc","dec",
    "jmp","bne","red","prn","jsr","rts","stop", NULL
};
/*
 * @var externListHead
 * @brief The head of the linked list containing external symbol usages.
 */
ExternUsageNode* externListHead = NULL;
/*
 * @fn Symbol* find_symbol(const char* name)
 * @brief Finds a symbol in the symbol table.
 * @param name The name of the symbol to find.
 * @return A pointer to the Symbol struct if found, otherwise NULL.
 */
Symbol* find_symbol(const char* name);
/*
 * @var codeImg
 * @brief An array representing the machine code image.
 *
 * This is an external variable, populated in the first pass.
 */
extern unsigned int codeImg[];

/*
 * @var dataImg
 * @brief An array representing the data image.
 *
 * This is an external variable, populated in the first pass.
 */
extern unsigned int dataImg[];

/*
 * @var symTableHead
 * @brief The head of the symbol table linked list.
 *
 * This is an external variable, populated in the first pass.
 */
extern SymbolNode* symTableHead;

/*
 * @var externListHead
 * @brief The head of the external symbol usage list.
 *
 * This is an external variable, populated in the second pass.
 */
extern ExternUsageNode* externListHead;
/*
 * @var instructions
 * @brief An array of constant strings representing the machine instructions.
 *
 * This is an external variable.
 */
extern const char* instructions[];
/*
 * @fn int addressing_mode(const char* operand)
 * @brief Determines the addressing mode of a given operand.
 *
 * This is an external function from `pass1.c`.
 */
extern int addressing_mode(const char* operand);

/*
 * @fn int parse_number(const char* token, long* out)
 * @brief Parses a number from a string.
 *
 * This is an external function from `pass1.c`.
 */
extern int parse_number(const char* token, long* out);

/**
 * @brief Removes leading and trailing whitespace from a string.
 * @param s The string to trim.
 */
static void trim(char* s) 
{
    char* p = s;
    size_t len;
    while (*p && isspace((unsigned char)*p)) 
    {
	  ++p;
    }

    if (p != s) memmove(s, p, strlen(p) + 1);
    len = strlen(s);
    while (len && isspace((unsigned char)s[len - 1])) 
    {
	   s[--len] = '\0';
    }

}
/**
 * @brief Parses a number from a string.
 * @param token The string containing the number.
 * @param out A pointer to store the parsed number.
 * @return 1 on success, 0 on failure.
 */
int parse_number(const char* token, long* out)
{
    char* endptr;
    long val = strtol(token, &endptr, 10);
    if (*endptr != '\0') return 0;
    *out = val;
    return 1;
}
/**
 * @brief Converts an unsigned integer to a special base-4 representation with a fixed number of digits.
 * @param val The unsigned integer to convert.
 * @param digits The number of digits in the output string.
 * @param out The buffer to store the result.
 */
static void to_base4_special_n(unsigned int val, int digits, char* out)
{
    static const char map[4] = { 'a','b','c','d' };
    int i;
    for (i = digits - 1; i >= 0; --i) 
    {
	out[digits - 1 - i] = map[(val >> (i * 2)) & 0x3];
    }
    out[digits] = '\0';
}
/**
 * @brief Converts a 10-bit unsigned integer to a 5-digit special base-4 representation.
 * @param val The unsigned integer to convert.
 * @param out The buffer to store the result.
 */
static void to_base4_special(unsigned int val, char* out) 
{
    to_base4_special_n(val & 0x3FF, 5, out);
}
/**
 * @brief Writes a single machine word to the object file in the specified format.
 * @param fp The file pointer for the object file.
 * @param address The memory address of the word.
 * @param base4 The base-4 string representation of the word.
 */
static void write_ob_word(FILE* fp, size_t address, const char* base4) 
{
    char addrStr[4 + 1];
    to_base4_special_n((unsigned int)address, 4, addrStr);
    fprintf(fp, "%s %s\n", addrStr, base4);
}
/**
 * @brief Adds a new entry to the list of external symbol usages.
 * @param name The name of the external symbol.
 * @param address The memory address where the symbol is used.
 */
static void add_extern_usage(const char* name, int address) 
{
    ExternUsageNode* node = (ExternUsageNode*)malloc(sizeof(ExternUsageNode));
    if (!node) return;
    strncpy(node->name, name, MAX_LABEL_LEN);
    node->address = address;
    node->next = externListHead;
    externListHead = node;
}
/**
 * @brief Parses a matrix addressing operand to extract the label and register numbers.
 * @param op The operand string (e.g., "M1[r2][r7]").
 * @param labelOut Buffer to store the label.
 * @param r1 Pointer to store the first register number.
 * @param r2 Pointer to store the second register number.
 * @return 1 on success, 0 on failure.
 */
static int parse_index_operand(const char* op, char* labelOut, int* r1, int* r2) 
{
    const char* p = op;
    char* lb = labelOut;
    int len = 0;

    while (*p && *p != '[' && len < MAX_LABEL_LEN) 
    {
    *lb++ = *p++;
    len++;
    }

    *lb = '\0';
    if (*p != '[') 
	return 0;
    p++;
    if (p[0] != 'r' || !isdigit((unsigned char)p[1])) 
	return 0;
    *r1 = p[1] - '0';
    while (*p && *p != ']') p++;
    if (*p != ']') 
	return 0;
    p++;
    if (*p != '[') 
	return 0;
    p++;
    if (p[0] != 'r' || !isdigit((unsigned char)p[1])) 
	return 0;
    *r2 = p[1] - '0';
    while (*p && *p != ']') p++;
    if (*p != ']') 
	return 0;
    return 1;
}
/**
 * @brief Builds the first word of a machine instruction based on its opcode, addressing modes, and ARE field.
 * @param opcode The instruction's opcode.
 * @param srcMode The source operand's addressing mode.
 * @param dstMode The destination operand's addressing mode.
 * @param ARE The ARE value.
 * @param outWord Pointer to store the resulting word.
 */
static void build_first_word(int opcode, int srcMode, int dstMode, int ARE, unsigned int* outWord) 
{
    *outWord = 0;
    *outWord |= (opcode << 6);
    *outWord |= ((srcMode >= 0 ? srcMode : 0) << 4);
    *outWord |= ((dstMode >= 0 ? dstMode : 0) << 2);
    *outWord |= ARE;
}
/**
 * @brief Analyzes a line of assembly code to extract the opcode, addressing modes, and ARE field.
 * @param line The line of code to analyze.
 * @param opcode Pointer to store the opcode.
 * @param srcMode Pointer to store the source addressing mode.
 * @param dstMode Pointer to store the destination addressing mode.
 * @param ARE Pointer to store the ARE value.
 */
static void analyze_operands(const char* line, int* opcode, int* srcMode, int* dstMode, int* ARE) 
{
    char op[MAX_LABEL_LEN + 1];
    char operand1[MAX_LINE_LEN], operand2[MAX_LINE_LEN];
    int i, len;
    char* comma;
    char* ptr;

    operand1[0] = '\0';
    operand2[0] = '\0';

    sscanf(line, "%s", op);
    if ((strlen(op) > 0) && (op[strlen(op) - 1] == ':')) 
    {
	len = (int)strlen(op);
        sscanf(&(line[strlen(op) + 1]), "%s", op);
        line += strlen(op) + len;
    }
    else 
    {
        line += strlen(op);
    }
    *opcode = -1;
    for (i = 0; instructions[i]; ++i)
        if (strcmp(op, instructions[i]) == 0)
        {
		*opcode = i;
		break;
        }

    ptr = strchr(line, ' ');
    if (ptr)
    {
        ptr++;
        trim(ptr);
        comma = strchr(ptr, ',');
        if (comma) 
	{
            size_t len1 = comma - ptr;
            strncpy(operand1, ptr, len1);
            operand1[len1] = '\0';
            strcpy(operand2, comma + 1);
            trim(operand1);
            trim(operand2);
        } 
        else
        {
            strcpy(operand2, ptr);
            trim(operand2);
        }
    }

    *srcMode = *operand1 ? addressing_mode(operand1) : -1;
    *dstMode = *operand2 ? addressing_mode(operand2) : -1;
    *ARE = 0;
}
/**
 * @brief Generates the `.ent` file containing a list of entry points and their addresses.
 * @param basename The base name of the file.
 */
static void generate_ent_file(const char* basename)
{
    SymbolNode *curr, *scan;
    FILE* fp;
    char filename[256];
    char valStr[6];
    int has_entry;    
    has_entry = 0;
    curr = symTableHead;
    while (curr) 
    {
        if (curr->symbol.type == SYM_ENTRY) 
        {
            has_entry = 1;
            break;
        } 
        curr = curr->next;
    }
	if (!has_entry)
	{
        return; 
	}

    sprintf(filename, "%s.ent", basename);
    fp = fopen(filename, "w");
    if (!fp) 
    {
        return; 
    }
   
    curr = symTableHead;
    while (curr) 
    {
        if (curr->symbol.type == SYM_ENTRY) 
        {
            Symbol *realSym;
            realSym = NULL;
            scan = symTableHead;
            while (scan) 
            {
                if (strcmp(scan->symbol.name, curr->symbol.name) == 0 &&
                    scan->symbol.type != SYM_ENTRY) 
                {
                    realSym = &scan->symbol;
                    break;
                }
                scan = scan->next;
            }

            if (!realSym)
            {
                realSym = &curr->symbol;
            }
            to_base4_special_n((unsigned int)realSym->value, 4, valStr);
            fprintf(fp, "%s %s\n", curr->symbol.name, valStr);
        }
        curr = curr->next;
    }

    fclose(fp);
}
/**
 * @brief Builds the extra words of an instruction that depend on symbol addresses.
 * @param line The line of code.
 * @param srcMode The source addressing mode.
 * @param dstMode The destination addressing mode.
 * @param fp The file pointer for the object file.
 * @param codeLen Pointer to the current code counter.
 */
static void build_extra_words(const char* line, int srcMode, int dstMode, FILE* fp, size_t* codeLen)
{
    char operand1[MAX_LINE_LEN], operand2[MAX_LINE_LEN];
    char* ptr;
    char* comma;
    unsigned int word;
    char base4[6];
    long val;
    Symbol* sym;
    operand1[0] = '\0';
    operand2[0] = '\0';
    ptr = strchr(line, ':');
    if (ptr == NULL) 
    { 
        ptr = strchr(line, ' ');
        if (!ptr) return;
        ptr++;
        trim(ptr);
    }
    else 
    {
        ptr++;
        while ((*ptr == ' ') || (*ptr == '\t')) 
        {
            ptr++;
        }
        ptr = strchr(ptr, ' ');
        if (!ptr) return;
        ptr++;
        trim(ptr);
    }
    comma = strchr(ptr, ',');
    if (comma)
    {
        size_t len1 = (size_t)(comma - ptr);
        strncpy(operand1, ptr, len1);
        operand1[len1] = '\0';
        strcpy(operand2, comma + 1);
        trim(operand1);
        trim(operand2);
    }
    else 
    {
        strcpy(operand2, ptr);
        trim(operand2);
    }

    if (srcMode == 0) 
    {
        parse_number(operand1 + 1, &val);
        word = ((unsigned int)val << 2) | 0;
        to_base4_special(word, base4);
        write_ob_word(fp, *codeLen + IC_INIT, base4);
        (*codeLen)++;
    }

    if (srcMode == 1) 
    {
        sym = find_symbol(operand1);
        if (sym) 
        {
            if (sym->type == SYM_EXTERN)
            {
                add_extern_usage(sym->name, (int)(*codeLen + IC_INIT));
            }
            word = ((unsigned int)sym->value << 2) |
                   ((sym->type == SYM_EXTERN) ? 1 : 2);
            to_base4_special(word, base4);
            write_ob_word(fp, *codeLen + IC_INIT, base4);
            (*codeLen)++;
        }
    }
if (srcMode == 2) 
{
    char lbl[MAX_LABEL_LEN + 1];
    int rA, rB;
    if (parse_index_operand(operand1, lbl, &rA, &rB))
    {
        Symbol* s = find_symbol(lbl);
        if (s) 
        {
            unsigned int w;
            char base4[6];
            if (s->type == SYM_EXTERN)
            {
                add_extern_usage(s->name, (int)(*codeLen + IC_INIT));
                w = ((unsigned int)0 << 2) | 1;         
            } 
            else 
            {
                w = ((unsigned int)s->value << 2) | 2;  
            }
            to_base4_special_n(w & 0x3FF, 5, base4);
            write_ob_word(fp, *codeLen + IC_INIT, base4);
            (*codeLen)++;
            w = ((unsigned int)rA << 6) | ((unsigned int)rB << 2) | 0;
            to_base4_special_n(w & 0x3FF, 5, base4);
            write_ob_word(fp, *codeLen + IC_INIT, base4);
            (*codeLen)++;
        }
    }
}

    if (srcMode == 3 && dstMode == 3) 
    {
        int sr = operand1[1] - '0';
        int dr = operand2[1] - '0';
        word = (sr << 6) | (dr << 2) | 0;
        to_base4_special(word, base4);
        write_ob_word(fp, *codeLen + IC_INIT, base4);
        (*codeLen)++;
    } 
    else 
    {
        if (srcMode == 3) 
        {
            int sr = operand1[1] - '0';
            word = (sr << 6) | 0;
            to_base4_special(word, base4);
            write_ob_word(fp, *codeLen + IC_INIT, base4);
            (*codeLen)++;
        }
        if (dstMode == 0) 
        {
            parse_number(operand2 + 1, &val);
            word = ((unsigned int)val << 2) | 0;
            to_base4_special(word, base4);
            write_ob_word(fp, *codeLen + IC_INIT, base4);
            (*codeLen)++;
        }
        if (dstMode == 1) 
        {
            sym = find_symbol(operand2);
            if (sym) 
            {
                if (sym->type == SYM_EXTERN) 
                {
                    add_extern_usage(sym->name, (int)(*codeLen + IC_INIT));
                }
                word = ((unsigned int)sym->value << 2) |
                       ((sym->type == SYM_EXTERN) ? 1 : 2);
                to_base4_special(word, base4);
                write_ob_word(fp, *codeLen + IC_INIT, base4);
                (*codeLen)++;
            }
        }
        
     if (dstMode == 2) 
     {
      char lbl[MAX_LABEL_LEN + 1];
      int rA, rB;
      if (parse_index_operand(operand2, lbl, &rA, &rB))
       {
         Symbol* s = find_symbol(lbl);
         if (s)
         {
            unsigned int w;
            char base4[6];
            if (s->type == SYM_EXTERN) 
            {
                add_extern_usage(s->name, (int)(*codeLen + IC_INIT));
                w = ((unsigned int)0 << 2) | 1;        
            } 
            else 
            {
                w = ((unsigned int)s->value << 2) | 2;   
            }
            to_base4_special_n(w & 0x3FF, 5, base4);
            write_ob_word(fp, *codeLen + IC_INIT, base4);
            (*codeLen)++;
            w = ((unsigned int)rA << 6) | ((unsigned int)rB << 2) | 0;
            to_base4_special_n(w & 0x3FF, 5, base4);
            write_ob_word(fp, *codeLen + IC_INIT, base4);
            (*codeLen)++;
        }
      }
    } 
        if (dstMode == 3) 
        {
            int dr = operand2[1] - '0';
            word = (dr << 2) | 0;
            to_base4_special(word, base4);
            write_ob_word(fp, *codeLen + IC_INIT, base4);
            (*codeLen)++;
        }
    }
}
/**
 * @brief Generates the `.ext` file containing a list of external symbols and the addresses where they are used.
 * @param basename The base name of the file.
 */
static void generate_ext_file(const char* basename) 
{
    char filename[256];
    FILE* fp;
    ExternUsageNode* curr;
    char addrStr[6];
    if (!externListHead) 
    return;
    sprintf(filename, "%s.ext", basename);
    fp = fopen(filename, "w");
    if (!fp) 
    return;
    curr = externListHead;
    while (curr)
   {
        to_base4_special_n((unsigned int)curr->address, 4, addrStr);
        fprintf(fp, "%s %s\n", curr->name, addrStr);
        curr = curr->next;
    }
    fclose(fp);
}
/**
 * @brief Frees all memory allocated for the symbol table.
 */
static void free_symbol_table(void) 
{
    SymbolNode* curr = symTableHead;
    SymbolNode* temp;
    while (curr) 
    {
        temp = curr;
        curr = curr->next;
        free(temp);
    }
    symTableHead = NULL;
}
/**
 * @brief Frees all memory allocated for the external usage list.
 */
static void free_extern_usage_list(void) 
{
    ExternUsageNode* curr = externListHead;
    ExternUsageNode* temp;
    while (curr)
    {
        temp = curr;
        curr = curr->next;
        free(temp);
    }
    externListHead = NULL;
}
/**
 * @brief Calculates the number of digits needed for a base-4 representation of a number, ensuring an even number of digits.
 * @param n The number.
 * @return The number of digits.
 */
int get_digits_even(unsigned int n) 
{
    int digits = 0;
    while (n > 0) 
    {
        digits++;
        n /= 2;
    }
    if (digits % 2 == 1) 
    {
        digits++;
    }
    return digits;
}

/**
 * @brief Performs the second pass of the assembler.
 *
 * This function reads the preprocessed `.am` file and generates the final output files. It
 * resolves symbolic addresses, completes the machine code encoding, and writes the
 * object file, entry file, and external file.
 *
 * @param basename The base name of the input file.
 * @param codeLenArg The final length of the code segment.
 * @param dataLenArg The final length of the data segment.
 * @return 0 on success, 1 on failure (e.g., file open error).
 */
int pass2(const char* basename, size_t codeLenArg, size_t dataLenArg) 
{
    char amName[256], obName[256];
    FILE *fpIn, *fpOb;
    char line[MAX_LINE_LEN];
    int lineNo = 0;
    int errors = 0;
    size_t i, codeCounter = 0;
    sprintf(amName, "%s.am", basename);
    sprintf(obName, "%s.ob", basename);
    fpIn = fopen(amName, "r");
    if (!fpIn)
    {
        perror(amName);
        return 1;
    }

    fpOb = fopen(obName, "w");
    if (!fpOb) 
    {
        perror(obName);
        fclose(fpIn);
        return 1;
    }

{
    char icStr[6], dcStr[6];
    to_base4_special_n((unsigned int)codeLenArg, get_digits_even((unsigned int)codeLenArg) / 2, icStr);
    to_base4_special_n((unsigned int)dataLenArg, get_digits_even((unsigned int)dataLenArg) / 2, dcStr);
    fprintf(fpOb, "%s %s\n", icStr, dcStr);
}


    while (fgets(line, sizeof(line), fpIn)) 
    {
        lineNo++;
        trim(line);
        if (*line == '\0' || *line == ';') 
        continue;
        if (strchr(line, '.')) 
	continue;
	{
            int opcode, srcMode, dstMode, ARE;
            unsigned int firstWord;
            char binStr[6];
            analyze_operands(line, &opcode, &srcMode, &dstMode, &ARE);
            build_first_word(opcode, srcMode, dstMode, ARE, &firstWord);
            to_base4_special(firstWord, binStr);
            write_ob_word(fpOb, codeCounter + IC_INIT, binStr);
            codeCounter++;
            build_extra_words(line, srcMode, dstMode, fpOb, &codeCounter);
        }
    }

    for (i = 0; i < dataLenArg; ++i) 
    {
        char base4[6];
        to_base4_special(dataImg[i], base4);
        write_ob_word(fpOb, IC_INIT + codeLenArg + i, base4);
    }
    fclose(fpOb);
    fclose(fpIn);
    generate_ent_file(basename);
    generate_ext_file(basename);
    free_symbol_table();
    free_extern_usage_list();

    return errors;
}
