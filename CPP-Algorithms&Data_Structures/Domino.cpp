/*

    This C++ program implements a dynamic programming solution for placing 1×2 dominoes (vertical or horizontal) 
    on a k × n grid of integers to maximize the sum of covered cells, with constraints:

    - Vertical domino covers two cells in the same column.
    - Horizontal domino covers two cells in the same row.
    - Masks track which positions are occupied using binary and ternary encoding:
        - Binary masks for columns (occupied/unoccupied).
        - Ternary masks to manage previous and current placements.

    Workflow:
    - Read a k × n table of integers.
    - Precompute all valid mask splits (splitMask).
    - Use dynamic programming (dp) to calculate the maximum sum column by column:
        - countVertical evaluates placing vertical dominoes.
        - countHorizontal evaluates horizontal dominoes.

    - Combine vertical and horizontal placements to find the maximum achievable sum.

*/

#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>

const int MIN_VALUE = -1000001; // Minimum value for comparison.

void splitMask(int fullMask, int k, std::vector<int>& splitedMasks) {
    int prevRem = -1;
    int i = 0;

    while (i < k) {
        // Shift bits to the left to add a new bit.
        splitedMasks[0] <<= 1;
        splitedMasks[1] <<= 1;

        int remainder = fullMask % 3;

        if (remainder == 1) {
            splitedMasks[1] += 1;

            if (prevRem == 1) break; // Two consecutive ones, stop the loop.
            prevRem = 1;
        } 
        else if (remainder == 2) {
            splitedMasks[0] += 1;

            if (prevRem == 2) break; // Two consecutive twos, stop the loop.
            prevRem = 2;
        } 
        else {
            prevRem = 0; // Neither 1 nor 2 – reset.
        }

        fullMask /= 3;
        ++i;
    }

    // If the loop ended prematurely, the mask is invalid.
    if (i != k) {
        splitedMasks[0] = -1;
        splitedMasks[1] = -1;
    }
}

long long countVertical(int mask, std::vector<std::vector<int>>& table, int col, int k) {
    long long dp_next = 0;
    long long dp_curr = 0;

    for (int i = k - 2; i >= 0; --i) {
        long long dp_now = dp_curr; // Initial value is skipping this position.

        // Check if we can place a vertical block in the current position.
        if ((mask & (0b11 << i)) == 0) {
            // If the sum of table values at these positions > 0, compute potential sum.
            if (table[i][col] + table[i + 1][col] > 0) {
                dp_now = std::max(dp_now, dp_next + table[i][col] + table[i + 1][col]);
            }
        }

        dp_next = dp_curr;
        dp_curr = dp_now;
    }

    // Return the maximum value starting from position 0.
    return dp_curr;
}

long long countHorizontal(int mask, std::vector<std::vector<int>>& table, int col, int k) {
    long long result = 0;
    
    for (int i = 0; i < k; ++i) {
        // Check if the bitmask has 1 at this position.
        if (mask & (1 << i)) {
            // If table values <= 0, this variant makes no sense – return minimal value.
            if (table[i][col] + table[i][col + 1] <= 0) {
                return MIN_VALUE;
            } 

            result += table[i][col] + table[i][col + 1];
        }
    }

    return result;
}

int main() {
    std::ios_base::sync_with_stdio(false);
    std::cin.tie(NULL);

    int n = 0, k = 0;
    std::cin >> n >> k;

    // Reading the table.
    std::vector<std::vector<int>> table(k, std::vector<int>(n, 0));
    for (int i = 0; i < k; ++i) {
        for (int j = 0; j < n; ++j) {
            std::cin >> table[i][j];
        }
    }

    int k2 = std::pow(2, k); // Number of all possible binary masks.
    int k3 = std::pow(3, k); // Number of all full masks (ternary representation).
    std::vector<std::vector<int>> SplitedMasks(k3, std::vector<int>(2, 0));

    // Preparing mask splits.
    for (int i = 0; i < k3; ++i) {
        splitMask(i, k, SplitedMasks[i]);
    }

    // DP initialization.
    std::vector<std::vector<long long>> dp(n, std::vector<long long>(k2, 0));

    // Computing for the first column.
    for (int mask = 0; mask < k2; ++mask) {
        dp[0][mask] = std::max(0LL, countVertical(mask, table, 0, k) + countHorizontal(mask, table, 0, k));
    }

    // Main loop for columns from 0 to n-1.
    for (int i = 1; i < n - 1; ++i) {
        for (int j = 0; j < k3; ++j) {
            if (SplitedMasks[j][0] != -1 && SplitedMasks[j][1] != -1) { // If it makes sense to consider this mask.
                long long sum = countVertical(SplitedMasks[j][0] | SplitedMasks[j][1], table, i, k);
                sum += countHorizontal(SplitedMasks[j][1], table, i, k);

                dp[i][SplitedMasks[j][1]] = std::max(dp[i][SplitedMasks[j][1]], dp[i - 1][SplitedMasks[j][0]] + sum);
            }
        }
    }

    // Compute for the last column + final result.
    long long result = 0;
    for (int i = 0; i < k2; ++i) {
        long long sum = countVertical(i, table, n - 1, k);

        if (n - 2 > -1) {
            result = std::max(result, dp[n - 2][i] + sum);
        } else {
            result = std::max(result, sum);
        }
    }

    std::cout << result << "\n";
    return 0;
}