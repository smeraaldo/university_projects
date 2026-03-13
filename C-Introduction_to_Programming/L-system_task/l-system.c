/*

    The program implements an L-system (Lindenmayer system) for string rewriting. 
    It reads the number of iterations, an initial string (axiom), and a set of substitution rules from the input. 
    Starting from the axiom, it repeatedly applies these rules for n iterations, 
    replacing characters according to the defined transformations to generate a new string. 
    After that, the program prints a prolog text, applies a second set of substitution rules once 
    to the generated string while outputting the result, and finally prints an epilog text. 
    The rules are stored in a `Rule` structure, and the string transformations 
    are performed dynamically using allocated memory.

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

// Assume that the longest input line has no more than 100 characters
#define MAX_LINE_LENGTH 100

// Structure representing a substitution rule
typedef struct {
    char predecessor;
    char successor[CHAR_MAX];
} Rule;

// Function that applies substitution rules to a line
void applyRules(char *input, Rule *rules, int ruleCount, int secondIteration) {
    size_t len = strlen(input);
    char *temp = malloc(CHAR_MAX * len); 

    // Start with an empty line
    temp[0] = '\0'; 

    for (int i = 0; i < (int)len; i++) {
        // Flag indicating whether a rule was applied to the current symbol
        int ruleApplied = 0; 
        for (int j = 0; j < ruleCount; j++) {
            if (input[i] == rules[j].predecessor) {
                strcat(temp, rules[j].successor);
                ruleApplied = 1;
                if (secondIteration == 1) {
                    printf("%s", rules[j].successor);
                }
                // Once a match is found, move to the next character in the input line
                break; 
            }
        }
        // If there is no substitution rule for the current character, simply add it to the line
        if (!ruleApplied && secondIteration == 0) {
            strncat(temp, &input[i], 1);
        }
    }
    strcpy(input, temp);
    free(temp);
}

// Function performing n iterations of the L-system
char* runLSystem(int n, char *axiom, Rule *rules, int ruleCount, int secIter) {
    // Use CHAR_MAX to determine the expected maximum length of the string after all iterations
    char *currentString = malloc(strlen(axiom) * CHAR_MAX); 
    strcpy(currentString, axiom);

    for (int i = 0; i < n; i++) {
        applyRules(currentString, rules, ruleCount, secIter);
    }

    // Return a pointer to the last iteration
    return currentString;
}

// Convert rules entered by the user into the Rule type
Rule* parseRules(char*** array, int arraySize, int *ruleCount) {
    Rule *rules = malloc((size_t)arraySize * sizeof(Rule));
    *ruleCount = arraySize;

    for (int i = 0; i < arraySize; i++) {
        if (strlen((*array)[i]) >= 1) {
            rules[i].predecessor = (*array)[i][0];

            if (strlen((*array)[i]) >= 2) {
                strncpy(rules[i].successor, &(*array)[i][1], sizeof(rules[i].successor) - 1);
            } else {
                // If the rule line is too short, add an empty replacement
                rules[i].successor[0] = '\0';
            }
            // Make sure the string ends with a null character
            rules[i].successor[sizeof(rules[i].successor) - 1] = '\0';
        }
    }

    return rules;
}

// Read data from the keyboard and store it in the given array
void inputData(char*** array, int* size) {
    char buffer[MAX_LINE_LENGTH];
    do {
        // Use fgets to read a line
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            // In case of an error, terminate the program displaying an error code
            exit(1); 
        }

        // Check if only Enter was pressed
        if (buffer[0] != '\n') {
            // Increase the size of the array
            (*size)++;
            *array = (char**)realloc(*array, (size_t)*size * sizeof(char*));

            if (*array == NULL) {
                exit(1);
            }

            // Allocate memory for the line and copy the data
            (*array)[*size - 1] = strdup(buffer);

            if ((*array)[*size - 1] == NULL) {
                exit(1); 
            }
        }

    } while (buffer[0] != '\n');
}

// Function displaying data from the array
void printArray(char** array, int size) {
    for (int i = 0; i < size; i++) {
        printf("%s", array[i]);
    }
}

int main() {
    // Set the length of the L-system output
    int n;
    scanf("%d", &n);

    // Set the L-system axiom
    char axiom[CHAR_MAX];
    scanf("%s", axiom);

    // Special variable disabling scanf
    int c;
    while ((c = getchar()) != EOF && c != '\n');

    // Read the first lines of substitution rules 
    char** inputArray = NULL;
    int inputArraySize = 0;
    inputData(&inputArray, &inputArraySize);

    // Read the prolog
    char** firstAdditionalTextArray = NULL;
    int firstAdditionalTextArraySize = 0;
    inputData(&firstAdditionalTextArray, &firstAdditionalTextArraySize);

    int ruleCount = 0;
    Rule *rules = parseRules(&inputArray, inputArraySize, &ruleCount);

    // Run the L-system
    char *result = runLSystem(n, axiom, rules, ruleCount, 0);

    // Read the second lines of substitution rules 
    char** newRulesInput = NULL;
    int newRulesSize = 0;
    inputData(&newRulesInput, &newRulesSize);

    // Read the epilog
    char** secondAdditionalTextArray = NULL; 
    int secondAdditionalTextArraySize = 0;
    inputData(&secondAdditionalTextArray, &secondAdditionalTextArraySize);

    //Result
    printArray(firstAdditionalTextArray, firstAdditionalTextArraySize);

    int newRulesCount = 0;
    Rule *newRules = parseRules(&newRulesInput, newRulesSize, &newRulesCount);
    char *newResult = runLSystem(1, result, newRules, newRulesCount, 1);

    printArray(secondAdditionalTextArray, secondAdditionalTextArraySize);

    // Memory cleanup
    free(result);
    free(newResult);

    return 0;
}