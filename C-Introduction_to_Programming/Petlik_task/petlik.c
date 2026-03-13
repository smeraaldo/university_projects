/*

    This program implements an interpreter for a simple esoteric programming language called Pętlik,
    using a custom BigInt implementation to handle arbitrarily large integers. 
    It maintains 26 variables corresponding to the letters a–z, each stored as a BigInt. 
    The interpreter reads commands line by line, where letters increment their corresponding variables 
    and parenthesized expressions define loops or operations that manipulate variable values. 
    The program supports optimized and standard loop execution and allows printing the value of a variable 
    using the =x command. Big integers are stored as arrays of base-10⁹ chunks, 
    enabling arithmetic operations such as addition, subtraction, comparison, and printing of very large numbers.

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>

// Number of digits in each BigInt segment
#define DEGREE 9
// Number used for modulo division
#define MODULO 1000000000

// BigInt structure to store variable values
typedef struct BigInt {
	// BigInt number (array divided into chunks)
	uint32_t *number;
	// Number of chunks currently used
	size_t cnt;
	// Total number of chunks allocated
	size_t size;
} BigInt;

// Swap an array
void swap(uint8_t *array, size_t size) {
	uint8_t temp = 0;
	for (size_t i = 0, j = size - 1; i < size / 2; ++i, --j) {
		temp = array[i];
		array[i] = array[j];
		array[j] = temp;
	}
}

// Increase BigInt count by 1
void incCount(BigInt *x) {
	x->cnt += 1;
	if (x->cnt == x->size) {
		x->size <<= 1;
		x->number = (uint32_t*)realloc(x->number, x->size * sizeof(uint32_t));
		memset(x->number + x->cnt, 0, (x->size - x->cnt) * sizeof(uint32_t));
	}
}

// Set BigInt count
void setCount(BigInt *x, BigInt *y) {
	if (x->size < y->size) {
		x->size = y->size;
		x->number = (uint32_t*)realloc(x->number, x->size * sizeof(uint32_t));
		memset(x->number + x->cnt, 0, (x->size - x->cnt) * sizeof(uint32_t));
	}
	if (y->size < x->size) {
		y->size = x->size;
		y->number = (uint32_t*)realloc(y->number, y->size * sizeof(uint32_t));
		memset(y->number + y->cnt, 0, (y->size - y->cnt) * sizeof(uint32_t));
	}
	if (x->cnt < y->cnt) {
		x->cnt = y->cnt;
	}
}

// Clear BigInt count
void clearCount(BigInt *x) {
	if (x->cnt == 0) {
		return;
	}
	size_t i = x->cnt - 1;
	while (i > 0) {
		if (x->number[i] != 0) {
			break;
		}
		--i;
	}
	x->cnt = i + 1;
}

// Swap two BigInts
void exchangeBigInts(BigInt *x, BigInt *y) {
	BigInt temp = *x;
	*x = *y;
	*y = temp;
}

// Compare two BigInts
int8_t compareBigInts(BigInt *x, BigInt *y) {
	setCount(x, y);
	for (size_t i = x->cnt - 1; i != (size_t)-1; --i) {
		if (x->number[i] < y->number[i]) {
			return -1;
		}
		if (x->number[i] > y->number[i]) {
			return 1;
		}
	}
	return 0;
}

// Print BigInt
void printBigInt(BigInt *x) {
	if (x->cnt == 0) {
		return;
	}
	size_t i = x->cnt - 1;
	while (i > 0) {
		if (x->number[i] != 0) {
			break;
		}
		--i;
	}
	printf("%u", x->number[i]);
	for (--i; i != (size_t)-1; --i) {
		printf("%.9u", x->number[i]);
	}
	putchar('\n');
}

// Addition of two BigInts (ADD)
void addBigInt(BigInt *x, BigInt *y) {
	setCount(x, y);
	uint8_t carry = 0;
	
	for (size_t i = 0; i < x->cnt; ++i) {
		uint64_t temp = carry + x->number[i] + y->number[i];
		x->number[i] = (uint32_t)(temp % MODULO);
		carry = (uint8_t)(temp / MODULO);
	}
	if (carry) {
		x->number[x->cnt] = carry;
		incCount(x);
	}
	clearCount(x);
}

// Subtraction of two BigInts
void subBigInt(BigInt *x, BigInt *y) {
	if (compareBigInts(x, y) == -1) {
		exchangeBigInts(x, y);
		subBigInt(x, y);
		return;
	}
	setCount(x, y);
	uint8_t carry = 0;
	for (size_t i = 0; i < x->cnt; ++i) {
		uint64_t temp = (MODULO + x->number[i]) - (carry + y->number[i]);
		x->number[i] = (uint32_t)(temp % MODULO);
		carry = (temp >= MODULO) ? 0 : 1;
	}
	clearCount(x);
}

// Initialize BigInt
BigInt *newBigInt(uint8_t *str) {
	BigInt *bigint = (BigInt*)malloc(sizeof(BigInt));
	bigint->size = (INT_MAX / DEGREE) + 1;
	bigint->cnt = 0;
	bigint->number = 1;

	uint8_t chunk[DEGREE + 1];
	memset(chunk, 0, (DEGREE + 1) * sizeof(uint8_t));

	size_t next = 0;
	size_t index = 0;
	size_t length = strlen((char*)str);

	for (size_t i = length - 1; i != (size_t) - 1; --i) {
		chunk[index++] = str[i];
		if (index == DEGREE) {
			index = 0;
			swap(chunk, DEGREE);
			bigint->number[next++] = (uint32_t)atoi((char*)chunk);
			incCount(bigint);	
		}
	}
	if (index != 0) {
		chunk[index] = '\0';
		swap(chunk, index);
		bigint->number[next++] = (uint32_t)atoi((char*)chunk);
		incCount(bigint);
	}
	return bigint;
}

// Free memory allocated for BigInt
void freeBigInt(BigInt *x) {
	free(x->number);
	free(x);
}

// Get pointer to array element for Alphabet
int hashFunc(char c) {
    return c - 'a';
}

// Generate optimized code
void genOptimiziedCode(char word[], BigInt *Alphabet[], int *i) {
	int hash_a = hashFunc(word[(*i) + 1]);
    ++(*i);
    while (word[(*i) + 1] != ')') {
		int hash = hashFunc(word[(*i) + 1]);
		addBigInt(Alphabet[hash], Alphabet[hash_a]);
        ++(*i);
    }
	subBigInt(Alphabet[hash_a], Alphabet[hash_a]);
}

void genCode(char word[], BigInt *Alphabet[], int i, int length);

// Generate common (non-optimized) code
void genCommonCode(char word[], BigInt *Alphabet[], int *i, int check) {
    int b = hashFunc(word[(*i) + 1]);
	BigInt *x = newBigInt((uint8_t*)"1");	
	BigInt *zero = newBigInt((uint8_t*)"0");

    while ((compareBigInts(Alphabet[b], zero)) == 1) {
        subBigInt(Alphabet[b], x);
        genCode(word, Alphabet, (*i) + 2, check);
    }

	freeBigInt(zero);
	freeBigInt(x);
}

// Execute program in the Pętlik language (interpreter/compiler)
void genCode(char word[], BigInt *Alphabet[], int i, int length) {    
    size_t countOfLetters = strlen(word);
	// Start the command reading loop
    while (i < (int)countOfLetters && i < length) {
        if (word[i] == '(') {
            int check = i + 1;
            int leftbrackets = 1;
            int rightbrackets = 0;
            bool can = true;

            while (leftbrackets != rightbrackets) {
                if (word[check] == '(') {
                    ++leftbrackets;
                    can = false;
                } else if (word[check] == ')') {
                    ++rightbrackets;
                }
                ++check;
            }
            // Check if it is simply (a)
            if (check - i == 2) {
				int hash = hashFunc(word[i + 1]);
                subBigInt(Alphabet[hash], Alphabet[hash]);
                i += 2;
            // Run optimized code
            } else if (can == true) {
                genOptimiziedCode(word, Alphabet, &i);
            // Run common code
            } else {
                genCommonCode(word, Alphabet, &i, check);
                i = check - 1;               
            }
		// Case when just a letter is written — increment it
        } else if (word[i] != ')') {
			BigInt *x = newBigInt((uint8_t*)"1");
			int hash_a = hashFunc(word[i]);
            addBigInt(Alphabet[hash_a], x);
			freeBigInt(x);
        }
    ++i;
    }
}

// Get command string
char *getString(int *len) {
    *len = 0;
    size_t capacity = 1; 
    char *s = (char*) malloc(sizeof(char));

    int c = getchar();
	
    // Read characters until newline or end of file
    while (c != '\n' && c != EOF) {
        s[(*len)++] = (char)c;

        // If actual size exceeds capacity, increase it
        if ((size_t)(*len) >= capacity) {
            capacity *= 2;
            s = (char*) realloc(s, capacity * sizeof(char)); 
        }

        c = getchar();        
    }

    s[*len] = '\0';

    return s;
}

int main(void) {
	// Initialize Alphabet consisting of BigInts
    BigInt *Alphabet[26];
    for (int id = 0; id < 26; ++id) {
		// Initially all letters have value 0
		BigInt *x = newBigInt((uint8_t*)"0");    
		Alphabet[id] = x;
	}
	// Read and execute commands
	int len = 1;
    while (len > 0) {
        char *word = getString(&len);
        if (word[0] == '=') {
			BigInt *currentBigInt = Alphabet[hashFunc(word[1])];
            printBigInt(currentBigInt);
        } else {
            genCode(word, Alphabet, 0, INT_MAX);
        }
        
        free(word);
    }

	// Free allocated memory
	for (int id = 0; id < 26; ++id) {
		freeBigInt(Alphabet[id]);
	}

    return 0;
}