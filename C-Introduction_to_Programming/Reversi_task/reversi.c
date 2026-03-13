/*

    This program implements a console version of the Reversi (Othello) board game. 
    It maintains an 8×8 board, tracks the current player, and calculates all legal moves according to the rules of the game. 
    When a player places a piece, the program flips the opponent’s pieces that are captured 
    in any of the eight possible directions. The game also keeps track of player scores, supports passing a move, 
    detects invalid moves, and ends when the user enters =. 
    Legal moves are displayed using chess-like coordinates such as a1, d3, etc.

*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WHITE 0
#define BLACK 1
#define EMPTY 2
#define PLAYABLE 3

#define FALSE 0
#define TRUE 1

#define BOARD_SIZE 8

// Game board
char board[BOARD_SIZE][BOARD_SIZE];

// Directions where capturing is possible
int playableDirection[BOARD_SIZE][BOARD_SIZE][8];

// Current player
int currentPlayer;

// Game flags
int gameOver = FALSE;
int passMove = FALSE;
int invalidMove = FALSE;

// Score for players
int score[2];

// 8 directions used in Reversi
int directions[8][2] = {
    {-1,-1},{-1,0},{-1,1},
    {0,-1},{0,1},
    {1,-1},{1,0},{1,1}
};

/*
Initialize the board with the standard
Reversi starting configuration.
*/
void initGame()
{
    memset(board, EMPTY, sizeof(board));

    board[3][3] = WHITE;
    board[4][4] = WHITE;
    board[3][4] = BLACK;
    board[4][3] = BLACK;

    score[WHITE] = 2;
    score[BLACK] = 2;

    currentPlayer = BLACK;
}

/*
Check if coordinates are inside the board.
*/
int validPosition(int r, int c)
{
    return (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE);
}

/*
Check whether placing a piece at (r,c)
is a legal move.
*/
int isPlayable(int r, int c)
{
    if (!validPosition(r,c) || board[r][c] != EMPTY)
        return FALSE;

    int opponent = (currentPlayer + 1) % 2;
    int playable = FALSE;

    memset(playableDirection[r][c],0,8);

    for(int d=0; d<8; d++)
    {
        int dr = directions[d][0];
        int dc = directions[d][1];

        int i = r + dr;
        int j = c + dc;

        int foundOpponent = FALSE;

        while(validPosition(i,j) && board[i][j] == opponent)
        {
            i += dr;
            j += dc;
            foundOpponent = TRUE;
        }

        if(foundOpponent && validPosition(i,j) && board[i][j] == currentPlayer)
        {
            playableDirection[r][c][d] = TRUE;
            playable = TRUE;
        }
    }

    return playable;
}

/*
Mark all playable positions and print them.
*/
void markPlayablePositions()
{
    for(int r=0;r<BOARD_SIZE;r++)
    {
        for(int c=0;c<BOARD_SIZE;c++)
        {
            if(board[r][c] == PLAYABLE)
                board[r][c] = EMPTY;

            if(isPlayable(r,c))
            {
                board[r][c] = PLAYABLE;
                printf("%c%d ", 'a'+c, r+1);
            }
        }
    }

    printf("\n");
}

/*
Switch player.
*/
void switchPlayer()
{
    currentPlayer = (currentPlayer + 1) % 2;
}

/*
Flip captured pieces in all valid directions.
*/
void capturePieces(int r, int c)
{
    int opponent = (currentPlayer + 1) % 2;

    for(int d=0; d<8; d++)
    {
        if(!playableDirection[r][c][d]) continue;

        int dr = directions[d][0];
        int dc = directions[d][1];

        int i = r + dr;
        int j = c + dc;

        while(board[i][j] == opponent)
        {
            board[i][j] = currentPlayer;
            score[currentPlayer]++;
            score[opponent]--;

            i += dr;
            j += dc;
        }
    }
}

/*
Execute the next move.
*/
void makeMove()
{
    int row,col;

    char move[3];
    scanf("%s",move);

    if(strcmp(move,"=")==0)
    {
        gameOver = TRUE;
        return;
    }

    if(strcmp(move,"-")==0)
    {
        passMove = TRUE;
        switchPlayer();
        return;
    }

    col = move[0]-'a';
    row = move[1]-'1';

    if(validPosition(row,col) && board[row][col]==PLAYABLE)
    {
        board[row][col] = currentPlayer;
        score[currentPlayer]++;

        capturePieces(row,col);

        switchPlayer();
    }
    else
    {
        invalidMove = TRUE;
    }
}

/*
Print current player indicator.
*/
void printCurrentPlayer()
{
    if(currentPlayer == WHITE)
        printf("B ");
    else
        printf("C ");
}

int main()
{
    initGame();

    while(!gameOver)
    {
        printCurrentPlayer();

        if(!invalidMove)
            markPlayablePositions();

        passMove = FALSE;

        makeMove();
    }

    return 0;
}