// color.h - colours for the terminal output (ANSI escape codes)
// An ANSI escape code is special text like "\033[36m" that the terminal does not print;
// it changes the colour of the text after it. "\033" is the Escape character (ESC),
// "[36m" means "cyan", "[38;5;211m" means colour number 211 of 256 (pink),
// and "\033[0m" (RESET) goes back to the normal colour.
//
// 1) Every line is printed in the colour of the FILE that the output belongs to
//    (campus map = loader colour, routes = graph colour, reports = reports colour ...).
// 2) Results inside a line use the same colours everywhere:
//    green = OK, yellow = warning, red = rejected / error.
// Run "./planner --no-color" to switch colours off (e.g. when saving the output to a file).
#ifndef COLOR_H
#define COLOR_H

#include <iostream>
#include <string>

// "inline" on a variable (C++17): every .cpp file that includes this header shares ONE copy of it.
inline bool useColor = true;                     // set to false by --no-color (C++17 inline variable)

// ---- one colour per source file ----
const char* const C_LOADER  = "\033[36m";        // cyan        loader.cpp  (campus file, scenario file)
const char* const C_GRAPH   = "\033[94m";        // blue        graph.cpp + traversal.cpp (roads, Dijkstra, BFS, DFS)
const char* const C_AVL     = "\033[35m";        // purple      avl.cpp
const char* const C_HEAP    = "\033[38;5;211m";  // pink        heap.cpp    (incident queue)
const char* const C_PLANNER = "\033[38;5;180m";  // tan         planner.cpp (evacuees, shelters, teams)
const char* const C_REPORTS = "\033[38;5;189m";  // lavender    reports.cpp
const char* const C_STACK   = "\033[38;5;208m";  // orange      stack.h     (undo)
const char* const C_LOG     = "\033[38;5;246m";  // grey        eventlog.cpp
const char* const C_MENU    = "\033[1;33m";      // bold yellow main.cpp menu
const char* const C_TITLE   = "\033[1;97m";      // bold white  titles
const char* const C_PROMPT  = "\033[1m";         // bold        questions to the user

// ---- one colour per result ----
const char* const C_OK    = "\033[32m";          // green      [OK], assigned, BEST, FREE
const char* const C_WARN  = "\033[33m";          // yellow     [WARNING] [WAIT] [UNSAFE], SKIPPED, FULL, BUSY
const char* const C_BAD   = "\033[1;31m";        // bold red   [REJECTED] [ERROR], NOT SERVED, CUT OFF
const char* const C_RESET = "\033[0m";           // back to normal

inline const char* textColour = "";              // colour of plain text right now ("" = normal)

// Returns text in a colour; after it, the current text colour continues.
// Example: inside planner output, paint("[OK]", C_OK) gives  green "[OK]" + reset + tan again.
inline std::string paint(const std::string& text, const char* colour) {
    if (!useColor) return text;                  // colours off: plain text only
    return colour + text + C_RESET + textColour;
}

// TextColour: while it exists, plain text is printed in its colour.
// Put "TextColour tc(C_PLANNER);" at the top of a function: when the function ends,
// tc is destroyed and the colour from before comes back (RAII = the object cleans up itself).
// This works even when the function leaves early with "return", so a colour can never "leak".
struct TextColour {
    const char* before;                          // the colour that was active before this one
    explicit TextColour(const char* colour) : before(textColour) { set(colour); }   // constructor: switch colour
    ~TextColour() { set(before); }                                                  // destructor: switch back
    TextColour(const TextColour&) = delete;              // no copies
    TextColour& operator=(const TextColour&) = delete;

    static void set(const char* colour) {
        if (!useColor) return;
        textColour = colour;
        std::cout << C_RESET << colour;          // reset first, so bold etc. from before is cleared
    }
};

#endif
