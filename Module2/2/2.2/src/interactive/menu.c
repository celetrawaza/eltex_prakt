#include "menu.h"

#include <stdlib.h>
#include <string.h>

#include "calculator/calc.h"
#include "utils/stringop.h"

void Menu__start(FILE *output, FILE *input) {
    static const char * const GREETING =
        "\tCalculator\n"
        "Type the expression in prefix form\n"
    ;
    static const char * const PROMPT = "> ";

    fprintf(output, "%s", GREETING);
    char *expresion = NULL;
    size_t size;
    char *token;
    do {
        fprintf(output, "%s", PROMPT);
        getline(&expresion, &size, input);

        token = tokenize(expresion);
        if (token == NULL) {
            break;
        }
        double out = Calc__evaluate(token);
        fprintf(output, "%lf\n", out);

        free(expresion);
        expresion = NULL;
    } while (1);
    if (expresion) free(expresion);
    expresion = NULL;
}
