/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, ii, kk;
    int a, c0, c1, c2, c3, c4, c5, c6, c7;

    if (N % 8 != 0 || M % 8 != 0) {
        /* Fallback for dimensions that are not a multiple of the block size. */
        for (i = 0; i < N; i++) {
            for (j = 0; j < N; j++) {
                c0 = 0;
                for (k = 0; k < M; k++)
                    c0 += A[i][k] * B[k][j];
                C[i][j] = c0;
            }
        }
        return;
    }

    /* 8x8x8 register blocking: one row of the C block is accumulated in
     * eight registers, so each element of the B block is reused eight times
     * while it is still in cache, and C is read and written only once per
     * k-block instead of once per k. */
    for (i = 0; i < N; i += 8) {
        for (j = 0; j < N; j += 8) {
            for (k = 0; k < M; k += 8) {
                for (ii = 0; ii < 8; ii++) {
                    if (k == 0) {
                        c0 = c1 = c2 = c3 = c4 = c5 = c6 = c7 = 0;
                    } else {
                        c0 = C[i + ii][j];
                        c1 = C[i + ii][j + 1];
                        c2 = C[i + ii][j + 2];
                        c3 = C[i + ii][j + 3];
                        c4 = C[i + ii][j + 4];
                        c5 = C[i + ii][j + 5];
                        c6 = C[i + ii][j + 6];
                        c7 = C[i + ii][j + 7];
                    }
                    for (kk = 0; kk < 8; kk++) {
                        a = A[i + ii][k + kk];
                        c0 += a * B[k + kk][j];
                        c1 += a * B[k + kk][j + 1];
                        c2 += a * B[k + kk][j + 2];
                        c3 += a * B[k + kk][j + 3];
                        c4 += a * B[k + kk][j + 4];
                        c5 += a * B[k + kk][j + 5];
                        c6 += a * B[k + kk][j + 6];
                        c7 += a * B[k + kk][j + 7];
                    }
                    C[i + ii][j] = c0;
                    C[i + ii][j + 1] = c1;
                    C[i + ii][j + 2] = c2;
                    C[i + ii][j + 3] = c3;
                    C[i + ii][j + 4] = c4;
                    C[i + ii][j + 5] = c5;
                    C[i + ii][j + 6] = c6;
                    C[i + ii][j + 7] = c7;
                }
            }
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
