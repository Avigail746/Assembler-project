/*
 * File: preprocessor.h
 *
 * This header file provides the interface for the pre-assembler. The pre-assembler handles
 * the expansion of macros in the assembly source code. It defines the data structures and
 * function prototypes required for managing macros and processing the source file before
 * the main assembly passes.
 */
#ifndef PREPROCESSOR_H
#define PREPROCESSOR_H

#include <stddef.h>

#define LINE_MAX 256
#define MCRO_NAME_MAX 32
/*
 * @enum LineType
 * @brief Represents the type of a line in the source code.
 *
 * LINE_ANY: A regular line of code.
 * LINE_MCR_DEF: A line that defines a macro.
 * LINE_MCR_END: A line that ends a macro definition.
 * LINE_MCR_CALL: A line that calls a macro.
 */
typedef enum { LINE_ANY, LINE_MCR_DEF, LINE_MCR_END, LINE_MCR_CALL } LineType;
/*
 * @struct Mcro
 * @brief Represents a macro, storing its name and the lines of code it contains.
 *
 * @var name The name of the macro.
 * @var lines An array of strings representing the lines of code in the macro body.
 * @var count The current number of lines in the macro.
 * @var cap The allocated capacity for the lines array.
 * @var next A pointer to the next macro in a linked list.
 */
typedef struct Mcro {
    char name[MCRO_NAME_MAX];
    char **lines;
    size_t count;
    size_t cap;
    struct Mcro *next;
} Mcro;

/*
 * @fn int is_reserved_word(const char *name)
 * @brief Checks if a name is a reserved word (instruction or directive).
 * @param name The string to check.
 * @return 1 if the name is reserved, 0 otherwise.
 */
int is_reserved_word(const char *name);
/*
 * @fn void report_error(const char *file, size_t line_no, const char *fmt, ...)
 * @brief Reports a formatted error message.
 * @param file The name of the source file.
 * @param line_no The line number where the error occurred.
 * @param fmt The format string for the error message.
 * @param ... The arguments for the format string.
 */
void report_error(const char *file, size_t line_no, const char *fmt, ...);
/*
 * @fn char *strdup_safe(const char *s)
 * @brief Safely duplicates a string, allocating memory.
 * @param s The string to duplicate.
 * @return A pointer to the new string, or NULL on failure.
 */
char *strdup_safe(const char *s);
/*
 * @fn void white_space(char *s)
 * @brief Removes leading and trailing whitespace from a string.
 * @param s The string to trim.
 */
void white_space(char *s);
/*
 * @fn Mcro *find_mcro(Mcro *h, const char *name)
 * @brief Searches for a macro in the macro table.
 * @param h The head of the macro table linked list.
 * @param name The name of the macro to find.
 * @return A pointer to the Mcro struct if found, or NULL otherwise.
 */
Mcro *find_mcro(Mcro *h, const char *name);
/*
 * @fn Mcro *add_mcro(Mcro **head, const char *name)
 * @brief Adds a new macro to the macro table.
 * @param head A pointer to the head of the macro table.
 * @param name The name of the new macro.
 * @return A pointer to the newly created Mcro struct, or NULL on failure.
 */
Mcro *add_mcro(Mcro **head, const char *name);
/*
 * @fn void add_line_to_mcro(Mcro *m, const char *line)
 * @brief Adds a line of code to an existing macro definition.
 * @param m The macro to which the line will be added.
 * @param line The line of code to add.
 */
void add_line_to_mcro(Mcro *m, const char *line);
/*
 * @fn void free_mcro_table(Mcro *m)
 * @brief Frees all memory allocated for the macro table.
 * @param m The head of the macro table to free.
 */
void free_mcro_table(Mcro *m);

/*
 * @fn LineType determine_line_type(char *line, Mcro **mcro_ptr, Mcro *table)
 * @brief Determines the type of a line of code.
 * @param line The line to analyze.
 * @param mcro_ptr A pointer to the current macro being defined (NULL otherwise).
 * @param table The head of the macro table.
 * @return The determined LineType.
 */
LineType determine_line_type(char *line, Mcro **mcro_ptr, Mcro *table);

/*
 * @fn int preprocess(const char *basename)
 * @brief The main function for the pre-assembly process.
 * @param basename The base name of the input file.
 * @return 0 on success, or a non-zero value if errors are found.
 */
/*
 * @fn int preprocess(const char *basename)
 * @brief The main function for the pre-assembly process.
 * @param basename The base name of the input file.
 * @return 0 on success, or a non-zero value if errors are found.
 */
int preprocess(const char *basename);

#endif 
