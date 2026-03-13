#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <iostream>
#include <cstdint>
#include <vector>

#define K_MIN 2
#define K_MAX 256
#define N_MIN 2
#define N_MAX 10
#define KN_LIMIT (1 << 24)
#define CODEBREAKER 0
#define CODEMAKER 1

using namespace std;

void error(void) {
    cerr << "ERROR\n";
    exit(1);
}

// Parsuje napis, aby to napewno była liczba (bez ogonu itd).
bool parseIntStrict(const char *arg, int32_t &value) {
    if (arg == nullptr) return false;

    stringstream ss(arg);
    ss >> value;

    if (ss.fail())
        return false;

    char leftover;
    if (ss >> leftover)
        return false;

    return true;
}

// Sprawdza, czy k^n > KN_LIMIT.
bool powerLimit(int32_t k, int32_t n) {
    uint64_t result = 1;
    for (size_t i = 0; i < static_cast<size_t>(n); ++i) {
        result *= k;
        if (result > KN_LIMIT)
            return true;
    }

    return false;
}

// Bierze parametry programu i sprawdza, czy są one poprawne.
// Zwraca też tryb działania programu (w zależności od liczby podanych parametrów).
int getAndCheckProgramParameters(int argc, char **argv, uint16_t &k, uint8_t &n, vector<uint8_t> &secret) {
    if (argc < 3) {
        error();
    }
    // Tryb CODEBREAKER: program jest graczem zgadującym,
    // a użytkownik jest graczem wybierającym.
    else if (argc == 3) {
        int32_t k_tmp, n_tmp;

        if (!parseIntStrict(argv[1], k_tmp) || !parseIntStrict(argv[2], n_tmp)) {
            error();
        }

        if (k_tmp < K_MIN || k_tmp > K_MAX || n_tmp < N_MIN || n_tmp > N_MAX || powerLimit(k_tmp, n_tmp)) {
            error();
        }

        k = static_cast<uint16_t>(k_tmp);
        n = static_cast<uint8_t>(n_tmp);

        return CODEBREAKER;
    }
    // Tryb CODEMAKER: program jest graczem wybierającym,
    // a użytkownik jest graczem zgadującym.
    else if (argc - 2 <= N_MAX){
        int32_t k_tmp, n_tmp = argc - 2;

        if (!parseIntStrict(argv[1], k_tmp) || k_tmp < K_MIN || k_tmp > K_MAX) {
            error();
        }

        k = static_cast<uint16_t>(k_tmp);
        n = static_cast<uint8_t>(n_tmp);

        secret.resize(n_tmp);
        for (size_t i = 0; i < static_cast<size_t>(n_tmp); ++i) {
            int32_t val;
            if (!parseIntStrict(argv[i + 2], val) || val < 0 || val > k_tmp - 1)
                error();

            secret[i] = static_cast<uint8_t>(val);
        }

        return CODEMAKER;
    }

    error();
    return -1;
}

// Oblicza odpowiedź: b (czarne) i w (białe).
pair<uint8_t, uint8_t> scoreGuess(const vector<uint8_t> &secret, const vector<uint8_t> &guess, uint16_t k) {
    uint8_t n = secret.size();
    vector<int> countS(k, 0), countG(k, 0);
    uint8_t b = 0, w = 0;

    for (uint8_t i = 0; i < n; ++i) {
        if (guess[i] == secret[i]) {
            ++b;
        } 
        else {
            ++countS[secret[i]];
            ++countG[guess[i]];
        }
    }

    for (uint16_t c = 0; c < k; ++c)
        w += min(countS[c], countG[c]);

    return {b, w};
}

// Generuje wszystkie możliwe sekwencje.
void generateAllSequences(uint16_t k, uint8_t n, vector<vector<uint8_t>> &all_sequences) {
    // Obliczamy rozmiar sekwencji.
    vector<uint8_t> seq(n, 0);
    uint64_t total = 1;
    for (uint8_t i = 0; i < n; ++i) total *= k;
    all_sequences.reserve(total);

    // Generujemy sekwencji.
    for (uint64_t idx = 0; idx < total; ++idx) {
        uint64_t x = idx;
        for (uint8_t i = n; i > 0; --i) {
            seq[i - 1] = x % k;
            x /= k;
        }

        all_sequences.push_back(seq);
    }
}

// Rozdziela string po JEDNEJ spacji. Jeżeli spacji więcej - daje error().
vector<string> stringToVector(string line) {
    vector<string> string_vector;
    string current;
    size_t len = line.size();

    for (size_t i = 0; i < len; ++i) {
        if (line[i] == ' ') {
            if (i + 1 >= len || line[i + 1] == ' ' || current.empty())
                error();

            // Dokładnie jedna spacja - kończymy słowo.
            string_vector.push_back(current);
            current.clear();
        } 
        else {
            current.push_back(line[i]);

            // Jeżeli to jest koniec, dodaj słowo.
            if (i + 1 == len) {
                string_vector.push_back(current);
            }
        }
    }

    return string_vector;
}

// Tryb CODEBREAKER - program zgaduje, użytkownik odpowiada.
void codebreakerMode(uint16_t k, uint8_t n) {
    vector<vector<uint8_t>> sequences;
    generateAllSequences(k, n, sequences);

    vector<uint8_t> guess = sequences[0];
    while (true) {
        // Wypisz pytanie.
        for (uint8_t i = 0; i < n; ++i)
            cout << (int)guess[i] << (i + 1 == n ? '\n' : ' ');
        cout.flush();

        // Wczytaj i sprawdź odpowiedź.
        string input;
        if (!getline(cin, input)) return; // EOF.
        vector<string> input_vector = stringToVector(input);
        if (input_vector.size() != 2) error();
        int32_t b_tmp, w_tmp;

        if (!parseIntStrict(input_vector[0].c_str(), b_tmp) || !parseIntStrict(input_vector[1].c_str(), w_tmp))
            error();

        if (b_tmp < 0 || b_tmp > N_MAX || w_tmp < 0 || w_tmp > N_MAX)
            error();

        if (b_tmp == n && w_tmp == 0)
            return;

        uint8_t b = static_cast<uint8_t>(b_tmp);
        uint8_t w = static_cast<uint8_t>(w_tmp);

        // Zostają tylko sekwencje zgodne z odpowiedzią (b, w).
        vector<vector<uint8_t>> new_sequences;
        for (uint64_t i = 0; i < sequences.size(); ++i) {
            pair<uint8_t, uint8_t> b_w_tmp = scoreGuess(sequences[i], guess, k);

            if (b_w_tmp.first == b && b_w_tmp.second == w)
                new_sequences.push_back(sequences[i]);
        }

        sequences.swap(new_sequences);
        if (sequences.empty() == true) error();

        guess = sequences[0];
    }
}

// Tryb CODEMAKER - program odpowiada, użytkownik zgaduje.
void codemakerMode(uint16_t k, uint8_t n, vector<uint8_t> &secret) {
    vector<uint8_t> user_guess(n);
    string input;

    while (getline(cin, input)) {
        // Wczytaj i sprawdź pytanie gracza.
        vector<string> input_vector = stringToVector(input);
        if (input_vector.size() != n) error();

        for (uint8_t i = 0; i < n; ++i) {
            int32_t val;
            if (!parseIntStrict(input_vector[i].c_str(), val)) error();
            if (val < 0 || val > k - 1) error();

            user_guess[i] = static_cast<uint8_t>(val);
        }

        // Oblicz i daj odpowiedź.
        pair<uint8_t, uint8_t> answer = scoreGuess(secret, user_guess, k);
        cout << static_cast<int>(answer.first) << " " << static_cast<int>(answer.second) << "\n";

        if (answer.first == n && answer.second == 0)
            return;
    }
}

int main(int argc, char **argv) {
    uint16_t k = 0;
    uint8_t n = 0;
    vector<uint8_t> secret;

    int mode = getAndCheckProgramParameters(argc, argv, k, n, secret);

    if (mode == CODEBREAKER) {
        codebreakerMode(k, n);
    } 
    else if (mode == CODEMAKER) {
        codemakerMode(k, n, secret);
    } 
    else {
        error();
    }

    return 0;
}