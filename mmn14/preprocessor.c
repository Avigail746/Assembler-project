/*
 * File: preprocessor.c
 *
 * This program serves as a pre-assembler, handling macro expansion for an assembly language.
 * It performs a single pass over the input assembly file, identifies macro definitions and calls,
 * and generates an output file where macro calls are replaced with their corresponding code.
 * The program manages a table of macros, detects duplicate or illegal macro names, and handles
 * the process of adding lines to a macro definition.
 *
 * The program is designed to be part of a larger assembler project, as described in Maman 14
 * of the "System Programming Laboratory" course. It reads an input file with a ".as"
 * extension and creates an output file with a ".am" extension.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define LINE_MAX 256
#define MCRO_NAME_MAX 32

/*
 * @enum LineType
 * @brief Represents the different types of lines encountered during preprocessing.
 *
 * LINE_ANY: A regular line of code that is not part of a macro definition or a macro call.
 * LINE_MCR_DEF: A line that starts a macro definition ("mcro").
 * LINE_MCR_END: A line that ends a macro definition ("mcroend").
 * LINE_MCR_CALL: A line that calls a previously defined macro.
 */
typedef enum 
{
	LINE_ANY, LINE_MCR_DEF, LINE_MCR_END, LINE_MCR_CALL 
} 
LineType;
/*
 * @struct Mcro
 * @brief Represents a macro definition.
 *
 * @var name The name of the macro.
 * @var lines A dynamic array of strings, where each string is a line of code within the macro.
 * @var count The current number of lines stored in the macro.
 * @var cap The allocated capacity for the lines array.
 * @var next A pointer to the next macro in the linked list.
 */
typedef struct Mcro 
{
    char name[MCRO_NAME_MAX];
    char **lines;
    size_t count;
    size_t cap;
    struct Mcro *next;
} 
Mcro;
/**
 * @brief An array of constant strings representing the machine instructions.
 *
 * This array is used to check for illegal macro names.
 */

static const char *instructions[] = 
{
    "mov","cmp","add","sub","not","clr","lea","inc","dec",
    "jmp","bne","red","prn","jsr","rts","stop", NULL
};
/**
 * @brief An array of constant strings representing the assembler directives.
 *
 * This array is used to check for illegal macro names.
 */
static const char *directives[] = 
{
    ".data",".string",".extern",".entry"
};
/**
 * @brief Checks if a given string is a reserved word (instruction or directive).
 *
 * @param name The string to check.
 * @return 1 if the name is a reserved word, 0 otherwise.
 */
static int is_reserved_word(const char *name) 
{
    size_t i;
    for (i = 0; instructions[i] != NULL; ++i)
        if (strcmp(name, instructions[i]) == 0) 
		return 1;
    for (i = 0; i < sizeof(directives)/
	sizeof(directives[0]); ++i)
        if (strcmp(name, directives[i]) == 0) 
		return 1;
    return 0;
}
/**
 * @brief Reports a formatted error message to standard error.
 *
 * @param file The name of the file where the error occurred.
 * @param line_no The line number where the error was detected.
 * @param fmt The format string for the error message.
 * @param ... The arguments for the format string.
 */
static void report_error(const char *file, size_t line_no, const char *fmt, ...) 
{
    va_list ap;
    fprintf(stderr, "%s:%lu: ", file, (unsigned long)line_no);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}
/**
 * @brief Duplicates a string safely, allocating memory and handling failure.
 *
 * @param s The string to duplicate.
 * @return A pointer to the newly allocated duplicate string, or NULL on failure.
 */
static char *strdup_safe(const char *s) 
{
    size_t len = strlen(s) + 1;
    char *dup = malloc(len);
    if (dup) memcpy(dup, s, len);
    return dup;
}
/**
 * @brief Trims leading and trailing whitespace from a string.
 *
 * @param s The string to modify.
 */
static void white_space(char *s) 
{
    char *p = s;
    size_t len;
    while (*p == ' ' || *p == '\t') ++p;
    if (p != s) memmove(s, p, strlen(p) + 1);
    len = strlen(s);
    while (len && (s[len - 1] == '\n' || s[len - 1] == '\r' ||
                   s[len - 1] == ' '  || s[len - 1] == '\t'))
        s[--len] = '\0';
}
/**
 * @brief Searches for a macro in the macro table.
 *
 * @param h The head of the macro table (a linked list).
 * @param name The name of the macro to find.
 * @return A pointer to the found Mcro struct, or NULL if not found.
 */
static Mcro *find_mcro(Mcro *h, const char *name) 
{
    while (h) 
    {
        if (strcmp(h->name, name) == 0) 
		return h;
        h = h->next;
    }
    return NULL;
}
/**
 * @brief Adds a new macro to the macro table.
 *
 * @param head A pointer to the head of the macro table.
 * @param name The name of the new macro.
 * @return A pointer to the newly created Mcro struct, or NULL on failure.
 */
static Mcro *add_mcro(Mcro **head, const char *name) 
{
    Mcro *m = (Mcro *)calloc(1, sizeof(Mcro));
    if (!m) 
	return NULL;
    strncpy(m->name, name, MCRO_NAME_MAX - 1);
    m->cap = 8;
    m->next = *head;
    *head = m;
    return m;
}
/**
 * @brief Adds a line of code to a macro's definition.
 *
 * @param m A pointer to the Mcro struct.
 * @param line The line of code to add.
 */
static void add_line_to_mcro(Mcro *m, const char *line) 
{
    char **tmp = (char **)realloc(m->lines, (m->count + 1) * sizeof(char *));
    if (!tmp) 
	return; 
    m->lines = tmp;
    m->lines[m->count++] = strdup_safe(line);
}
/**
 * @brief Frees all memory allocated for the macro table.
 *
 * @param m The head of the macro table.
 */
static void free_mcro_table(Mcro *m) 
{
    Mcro *next;
    size_t i;
    while (m) 
	{
        for (i = 0; i < m->count; ++i) free(m->lines[i]);
        free(m->lines);
        next = m->next;
        free(m);
        m = next;
	}
}
/**
 * @brief Determines the type of a given line of code.
 *
 * @param line The line to analyze.
 * @param mcro_ptr A pointer to the current macro being defined (NULL if not in a definition).
 * @param table The head of the macro table.
 * @return The LineType of the line.
 */
static LineType determine_line_type(char *line, Mcro **mcro_ptr, Mcro *table) 
{
    char tmp[LINE_MAX];
    char first[MCRO_NAME_MAX];
    
    strcpy(tmp, line);
    white_space(tmp);

    if (strncmp(tmp, "mcro", 4) == 0 && *mcro_ptr == NULL)
        return LINE_MCR_DEF;
    if (strcmp(tmp, "mcroend") == 0)
        return LINE_MCR_END;

    if (*mcro_ptr == NULL) {
        if (sscanf(tmp, "%31s", first) == 1) 
	{
            if (find_mcro(table, first)) return LINE_MCR_CALL;
        }
    }
    return LINE_ANY;
}
/**
 * @brief The main pre-assembly function.
 *
 * This function handles the entire preprocessing phase for a single assembly file.
 * It reads from a ".as" file, processes macros, and writes the expanded code to a ".am" file.
 *
 * @param basename The base name of the input file (without the extension).
 * @return 1 if errors occurred during preprocessing, 0 otherwise.
 */
int preprocess(const char *basename) 
{
    char as_name[256], am_name[256];
    FILE *in, *out;
    Mcro *table = NULL, *mcro_ptr = NULL;
    char line[LINE_MAX];
    size_t line_no = 0;
    int errors = 0;
    LineType t;
    char name[MCRO_NAME_MAX];
    char call[MCRO_NAME_MAX];
    Mcro *m;
    size_t i;

    sprintf(as_name, "%s.as", basename);
    sprintf(am_name, "%s.am", basename);

    in = fopen(as_name, "r");
    if (!in) 
	{
        fprintf(stderr, "cannot open %s\n", as_name);
        return 1;
	}
    out = fopen(am_name, "w");
    if (!out) {
        fclose(in);
        fprintf(stderr, "cannot create %s\n", am_name);
        return 1;
    }

    while (fgets(line, sizeof(line), in)) 
	{
        ++line_no;
        t = determine_line_type(line, &mcro_ptr, table);
        switch (t) 
	{
            case LINE_MCR_DEF:
                if (sscanf(line + 4, "%31s", name) != 1) 
		{
                    report_error(basename, line_no, "missing mcro name");
                    errors = 1;
                    break;
                }
                if (is_reserved_word(name)) 
		{
                    report_error(basename, line_no, "illegal mcro name %s", name);
                    errors = 1;
                    mcro_ptr = NULL;
                    break;
                }
                if (find_mcro(table, name)) 
		{
                    report_error(basename, line_no, "duplicate mcro %s", name);
                    errors = 1;
                    mcro_ptr = NULL;
                    break;
                }
                mcro_ptr = add_mcro(&table, name);
                break;
            case LINE_MCR_END:
                mcro_ptr = NULL;
                break;
            case LINE_MCR_CALL:
                sscanf(line, "%31s", call);
                m = find_mcro(table, call);
                if (!m) 
		{
                    report_error(basename, line_no, "undefined mcro %s", call);
                    errors = 1;
                } 
		else 
		{
                    for (i = 0; i < m->count; ++i) fputs(m->lines[i], out);
                }
                break;
            case LINE_ANY:
            default:
                if (mcro_ptr)
                    add_line_to_mcro(mcro_ptr, line);
                else
                    fputs(line, out);
                break;
        }
    }

    free_mcro_table(table);
    fclose(in);
    fclose(out);
    return errors;
}

int pass1(const char* basename);
