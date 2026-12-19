#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <mysql.h>

// Node for singly linked list
struct Node {
    int guess;
    char hint[30];
    struct Node *next;
};

// Structure for game score record
struct Score {
    char player_name[50];
    char difficulty[20];
    int max_range;
    int secret_number;
    int attempts;
    char status[10];
};

struct Node *head = NULL;
struct Score scores[50];
int total_scores = 0;
MYSQL *conn = NULL;

void loadScores() {
    MYSQL_RES *res;
    MYSQL_ROW row;
    if (conn == NULL) return;

    if (mysql_query(conn, "SELECT player_name, difficulty, max_range, secret_number, attempts, status FROM game_scores") != 0)
        return;

    res = mysql_store_result(conn);
    if (res == NULL) return;

    total_scores = 0;
    while ((row = mysql_fetch_row(res)) != NULL && total_scores < 50) {
        strcpy(scores[total_scores].player_name, row[0]);
        strcpy(scores[total_scores].difficulty, row[1]);
        scores[total_scores].max_range = atoi(row[2]);
        scores[total_scores].secret_number = atoi(row[3]);
        scores[total_scores].attempts = atoi(row[4]);
        strcpy(scores[total_scores].status, row[5]);
        total_scores++;
    }
    mysql_free_result(res);
}

void connectDB() {
    conn = mysql_init(NULL);
    if (conn == NULL) {
        printf("MySQL initialization failed!\n");
        return;
    }

    if (mysql_real_connect(conn, "localhost", "root", "Sam@1891", "number_guessing_db", 3306, NULL, 0) == NULL) {
        printf("Connection failed: %s\n", mysql_error(conn));
        printf("Continuing without database...\n");
        mysql_close(conn);
        conn = NULL;
        return;
    }

    printf("Database connected successfully!\n");
    loadScores();
}

void saveScore(char name[], char level[], int max_r, int secret, int att, char status[]) {
    char query[300];

    if (conn != NULL) {
        sprintf(query,
                "INSERT INTO game_scores (player_name, difficulty, max_range, secret_number, attempts, status) VALUES ('%s', '%s', %d, %d, %d, '%s')",
                name, level, max_r, secret, att, status);
        if (mysql_query(conn, query) == 0) {
            printf("Score saved successfully!\n");
            loadScores();
        } else {
            printf("Query failed: %s\n", mysql_error(conn));
        }
    } else if (total_scores < 50) {
        strcpy(scores[total_scores].player_name, name);
        strcpy(scores[total_scores].difficulty, level);
        scores[total_scores].max_range = max_r;
        scores[total_scores].secret_number = secret;
        scores[total_scores].attempts = att;
        strcpy(scores[total_scores].status, status);
        total_scores++;
    }
}

void freeGuesses() {
    struct Node *temp;
    while (head != NULL) {
        temp = head;
        head = head->next;
        free(temp);
    }
}

void addGuess(int guess, char hint[]) {
    struct Node *newnode, *temp;
    newnode = (struct Node *)malloc(sizeof(struct Node));
    if (newnode == NULL) {
        printf("Memory allocation failed!\n");
        return;
    }

    newnode->guess = guess;
    strcpy(newnode->hint, hint);
    newnode->next = NULL;

    if (head == NULL) {
        head = newnode;
    } else {
        temp = head;
        while (temp->next != NULL) {
            temp = temp->next;
        }
        temp->next = newnode;
    }
}

// Linear search to check duplicate guesses
int searchGuess(int key) {
    struct Node *temp = head;
    while (temp != NULL) {
        if (temp->guess == key) {
            return 1;
        }
        temp = temp->next;
    }
    return 0;
}

void displayGuesses() {
    struct Node *temp = head;
    int i = 1;

    if (head == NULL) {
        printf("\nNo guesses available!\n");
        return;
    }

    printf("\n===== GUESS HISTORY =====\n");
    while (temp != NULL) {
        printf("Attempt %d: %d - %s\n", i, temp->guess, temp->hint);
        i++;
        temp = temp->next;
    }
}

// Bubble sort leaderboard for a specific difficulty mode
void showModeLeaderboard(char level[]) {
    struct Score list[50], temp;
    int i, j, n = 0;

    for (i = 0; i < total_scores; i++) {
        if (strcmp(scores[i].status, "WON") == 0 && strcmp(scores[i].difficulty, level) == 0) {
            list[n] = scores[i];
            n++;
        }
    }

    printf("\n===== %s MODE LEADERBOARD =====\n", level);
    if (n == 0) {
        printf("No winning records in %s mode!\n", level);
        return;
    }

    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - i - 1; j++) {
            if (list[j].attempts > list[j + 1].attempts) {
                temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
        }
    }

    printf("Rank\tPlayer\t\tAttempts\n");
    printf("--------------------------------\n");
    for (i = 0; i < n; i++) {
        printf("%d\t%-10s\t%d\n", i + 1, list[i].player_name, list[i].attempts);
    }
}

void displayLeaderboard() {
    int ch;

    printf("\n===== LEADERBOARD MENU =====\n");
    printf("1. Easy Mode\n");
    printf("2. Medium Mode\n");
    printf("3. Hard Mode\n");
    printf("4. All Modes\n");
    printf("Enter Choice: ");
    scanf("%d", &ch);

    if (ch == 1) {
        showModeLeaderboard("Easy");
    } else if (ch == 2) {
        showModeLeaderboard("Medium");
    } else if (ch == 3) {
        showModeLeaderboard("Hard");
    } else if (ch == 4) {
        showModeLeaderboard("Easy");
        showModeLeaderboard("Medium");
        showModeLeaderboard("Hard");
    } else {
        printf("Invalid Choice!\n");
    }
}

// Linear search by player name
void searchPlayer() {
    char search_name[50];
    int i, found = 0;

    if (total_scores == 0) {
        printf("\nNo records available!\n");
        return;
    }

    printf("Enter Player Name: ");
    scanf(" %49[^\n]", search_name);

    printf("\n===== SEARCH RESULTS =====\n");
    for (i = 0; i < total_scores; i++) {
        if (strcmp(scores[i].player_name, search_name) == 0) {
            printf("Player: %s | Level: %s | Attempts: %d | Status: %s\n",
                   scores[i].player_name, scores[i].difficulty,
                   scores[i].attempts, scores[i].status);
            found = 1;
        }
    }

    if (found == 0) {
        printf("No records found for %s!\n", search_name);
    }
}

void playGame(char name[]) {
    int level, max_r = 100, max_att = 10;
    int secret, guess, att = 0, won = 0;
    char diff[20] = "Medium", hint[30];

    printf("\n===== SELECT LEVEL =====\n");
    printf("1. Easy (1 to 50, 7 attempts)\n");
    printf("2. Medium (1 to 100, 10 attempts)\n");
    printf("3. Hard (1 to 500, 12 attempts)\n");
    printf("Enter Choice: ");
    scanf("%d", &level);

    if (level == 1) {
        max_r = 50;
        max_att = 7;
        strcpy(diff, "Easy");
    } else if (level == 3) {
        max_r = 500;
        max_att = 12;
        strcpy(diff, "Hard");
    }

    secret = (rand() % max_r) + 1;
    freeGuesses();
    printf("\nGuess the number between 1 and %d!\n", max_r);

    while (att < max_att) {
        printf("Attempt %d/%d - Enter Guess: ", att + 1, max_att);
        scanf("%d", &guess);

        if (guess < 1 || guess > max_r) {
            printf("Please enter a number between 1 and %d.\n", max_r);
            continue;
        }

        if (searchGuess(guess) == 1) {
            printf("Already guessed %d! Try another number.\n", guess);
            continue;
        }

        att++;

        if (guess == secret) {
            addGuess(guess, "Correct!");
            printf("\nYou won in %d attempts!\n", att);
            won = 1;
            break;
        } else if (guess < secret) {
            if (secret - guess <= 5) {
                strcpy(hint, "Too Low (Very Close!)");
            } else {
                strcpy(hint, "Too Low");
            }
        } else {
            if (guess - secret <= 5) {
                strcpy(hint, "Too High (Very Close!)");
            } else {
                strcpy(hint, "Too High");
            }
        }

        printf("Hint: %s\n", hint);
        addGuess(guess, hint);
    }

    if (won == 0) {
        printf("\nGame Over! The number was %d.\n", secret);
        saveScore(name, diff, max_r, secret, att, "LOST");
    } else {
        saveScore(name, diff, max_r, secret, att, "WON");
    }
}

int main() {
    char name[50];
    int choice;

    srand(time(0));
    connectDB();

    printf("Enter Player Name: ");
    scanf(" %49[^\n]", name);

    do {
        printf("\n===== NUMBER GUESSING GAME =====\n");
        printf("Player: %s\n", name);
        printf("1. Play Game\n");
        printf("2. View Guess History\n");
        printf("3. View Leaderboard\n");
        printf("4. Search Player Records\n");
        printf("5. Exit\n");
        printf("Enter Choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                playGame(name);
                break;
            case 2:
                displayGuesses();
                break;
            case 3:
                displayLeaderboard();
                break;
            case 4:
                searchPlayer();
                break;
            case 5:
                printf("Exiting Game...\n");
                break;
            default:
                printf("Invalid Choice!\n");
        }
    } while (choice != 5);

    freeGuesses();
    if (conn != NULL) {
        mysql_close(conn);
    }

    return 0;
}
