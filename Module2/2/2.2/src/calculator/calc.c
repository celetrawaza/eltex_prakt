#include "calc.h"
#include "functions/common.h"

#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "utils/loader.h"
#include "utils/stringop.h"

double Calc__evaluate(char *token) {
    static const char * const DOUBLE_FORMAT = "%lf";
    double operand;
    if (!token) {
        return NAN;
    }
    if (sscanf(token, DOUBLE_FORMAT, &operand) < 0) {
        return NAN;
    }
    if (sscanf(token, DOUBLE_FORMAT, &operand) == 0) {
        // evaluate as function

        char * newToken;
        newToken = tokenize(NULL);
        double operand1 = Calc__evaluate(newToken);
        newToken = tokenize(NULL);
        double operand2 = Calc__evaluate(newToken);

        calc_module_binary_t func = (calc_module_binary_t) getsym(token);
        if (func == NULL) {
            return NAN;
        }
        double out = func(operand1, operand2);
        closelib();
        return out;
    }
    return operand;
}
