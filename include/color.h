// color.h - colours for the terminal output (ANSI escape codes)
// An ANSI escape code is special text like "\033[36m" that the terminal does not print;
// it changes the colour of the text after it. "\033" is the Escape character (ESC),
// "[36m" means "cyan", and "\033[0m" (RESET) goes back to the normal colour.
//
// Each source file has its own colour for its [TAG], so you can see where a line comes from.
// Results use the same colours everywhere: green = OK, yellow = warning, red = rejected/error.
// Run "./planner --no-color" to switch colours off (e.g. when saving the output to a file).
#ifndef COLOR_H
#define COLOR_H

#include <string>

inline bool useColor = true;                     // set to false by --no-color (C++17 inline variable)

// ---- one colour per source file ----
const char* const C_LOADER  = "\033[36m";        // cyan            loader.cpp   [LOAD] [SCENARIO]
const char* const C_GRAPH   = "\033[94m";        // bright blue     graph.cpp + traversal.cpp  [DIJKSTRA] [BFS] [DFS] [UPDATE]
const char* const C_AVL     = "\033[35m";        // magenta         avl.cpp      [AVL]
const char* const C_HEAP    = "\033[95m";        // bright magenta  heap.cpp     [HEAP]
const char* const C_PLANNER = "\033[96m";        // bright cyan     planner.cpp  [ALLOCATE] [REROUTE] [INFO]
const char* const C_REPORTS = "\033[1;97m";      // bold white      reports.cpp  report titles
const char* const C_STACK   = "\033[38;5;208m";  // orange          undo (stack.h)  [UNDO]
const char* const C_LOG     = "\033[90m";        // grey            eventlog.cpp
const char* const C_MENU    = "\033[1;33m";      // bold yellow     main.cpp menu
const char* const C_PROMPT  = "\033[1m";         // bold            questions to the user

// ---- one colour per result ----
const char* const C_OK    = "\033[32m";          // green      [OK], assigned, BEST, FREE
const char* const C_WARN  = "\033[33m";          // yellow     [WARNING] [WAIT] [UNSAFE], SKIPPED, FULL, BUSY
const char* const C_BAD   = "\033[1;31m";        // bold red   [REJECTED] [ERROR], NOT SERVED, CUT OFF
const char* const C_RESET = "\033[0m";           // back to normal

// Returns text wrapped in a colour (or the plain text when colours are off).
inline std::string paint(const std::string& text, const char* colour) {
    if (!useColor) return text;
    return colour + text + C_RESET;
}

#endif
