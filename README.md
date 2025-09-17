#  Two-Pass Assembler Project

This project is a full implementation of a **two-pass assembler** in C.  
It was developed as part of the *System Programming Laboratory* course and demonstrates how low-level tools like assemblers work under the hood.

The assembler receives a source program written in a simplified assembly language and translates it into machine code, while handling **macros, labels, symbols, and directives**.  
The result is a set of output files (`.ob`, `.ent`, `.ext`) that contain the final code and symbol information.

---

##  What is an Assembler?

An **assembler** is a system tool that converts human-readable assembly instructions into binary code that the computer can execute.  
Because assembly language uses symbolic names (labels, macros, data declarations), the assembler must process the code in several steps:

1. **Preprocessing** – Expand macros into actual code.  
2. **Pass 1** – Build the symbol table, track memory addresses, and check syntax.  
3. **Pass 2** – Replace symbolic references with real addresses and generate output files.

This project mimics the design of a real assembler in a simplified environment, allowing better understanding of how programming languages map down to machine instructions.

---

##  Features

- **Macro Expansion (Preprocessor)**  
  - Detects user-defined macros (`mcro ... mcroend`).  
  - Expands macro calls directly in the code before assembly begins.  
  - Validates illegal macro names (reserved words).

- **Pass 1 – Symbol Table Construction & Validation**  
  - Scans the program line by line.  
  - Builds the **symbol table** (labels marked as code, data, entry, or extern).  
  - Validates label names and syntax rules.  
  - Handles assembler directives:
    - `.data` – numeric values.  
    - `.string` – string literals.  
    - `.mat` – matrix data structures.  
    - `.extern` – external symbols.  
    - `.entry` – entry points.  
  - Produces a **partially encoded code image** and a **data image**.

- **Pass 2 – Code Generation & Output**  
  - Resolves all symbol references (labels, externals).  
  - Completes machine code encoding based on addressing modes:
    - Immediate (`#5`)  
    - Direct (`LABEL`)  
    - Matrix (`M1[r2][r5]`)  
    - Register (`r3`)  
  - Generates three output files:
    - **.ob** – Object file: final code & data in a special base-4 format.  
    - **.ent** – Entry file: symbols declared as `.entry` with addresses.  
    - **.ext** – Extern file: all external symbols and where they are used.

---

##  Project Structure

- `preprocessor.c/h` – Handles macro detection and expansion.  
- `pass1.c/h` – First pass: builds symbol table and validates code.  
- `pass2.c/h` – Second pass: resolves addresses and generates output files.  
- `structures.h` – Shared data structures (symbols, externs, code/data images).  
- `main.c` – Coordinates preprocessing, Pass 1, and Pass 2.  
- `makefile` – Automates the build process.

---

##  How to Run

1. Compile the project:  
   ```bash
   make
