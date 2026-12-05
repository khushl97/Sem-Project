# Zakaat Calculator (C++ / Qt Widgets)

A beginner-friendly desktop GUI project based on the supplied Zakaat Calculator proposal.

## Features
- Cream and light-green dashboard layout (sidebar, input cards, highlighted result panel)
- Result updates live as you type; no Calculate button needed
- Personal name and currency selection
- Cash, bank balance, gold grams, silver grams, business inventory, investments, receivables and other eligible wealth
- Editable gold and silver prices per gram
- Gold-based Nisab (87.48 g) or silver-based Nisab (612.36 g)
- Short-term liabilities deduction
- One-lunar-year confirmation
- 2.5% calculation when the selected conditions are met
- Input validation through number boxes (non-negative, ranged, comma-grouped)
- Detailed text report, save-to-file and calculation history (History page)

## Build with Qt Creator
1. Install Qt with the **Qt Widgets** component and a compatible compiler.
2. Open `CMakeLists.txt` in Qt Creator.
3. Select a Desktop kit (MinGW or MSVC on Windows).
4. Configure the project, then Build and Run.

## Build with VS Code
1. Install Qt (including Qt Widgets), CMake and a C++ compiler.
2. Install the VS Code extensions **C/C++** and **CMake Tools**.
3. Open this folder in VS Code.
4. Configure CMake Tools and select a compiler/kit.
5. Build, then run the generated `ZakaatCalculator` executable.

If CMake cannot find Qt, set `CMAKE_PREFIX_PATH` to your Qt installation's compiler-specific folder. For example, use the folder containing `Qt6Config.cmake` under your Qt installation.

## Course-outline concepts demonstrated
- Variables, data types and arithmetic
- Input/output through Qt widgets
- If/else conditions and validation
- Loops for reading asset fields
- Functions and function parameters/return values
- Arrays and recursive array summation
- `struct` for the calculation result
- Pointers and dynamic memory (`new[]` / `delete[]`)
- File handling using `fstream`
- GUI event handling with Qt signal/slot connections (lambda callbacks)

## Important academic / calculation note
The proposal lists gold and silver Nisab quantities and a 2.5% rate. This starter implementation uses those stated values. The treatment of particular assets, income, receivables and deductible debts can differ by scholarly ruling and circumstances. The calculator is an educational implementation, not a religious ruling. Have the project's Shariah assumptions reviewed by your instructor or a qualified scholar before presenting it as authoritative.

The program treats gold and silver entries as grams and multiplies them by the entered price per gram. Other asset fields are entered directly in the selected currency. Enter only wealth not already included elsewhere in the form to avoid double-counting.
