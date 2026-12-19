/* minimal readline() for the built-in debugger on Windows */
#pragma once
char *lxa_w32_readline(const char *prompt);
#define readline lxa_w32_readline
