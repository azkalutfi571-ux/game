#include <ncurses.h>
#include <cstdlib>
#include <ctime>
#include <deque>
#include <vector>

using namespace std;

const int HEIGHT = 20;
const int WIDTH = 50;

struct Point {
    int y;
    int x;
};

deque<Point> snake;
vector<Point> obstacles;
Point food;
Point bonusFood = {-1, -1};

int score = 0;
int highScore = 0;
int bonusTimer = 0;
int currentSpeed = 120;
int direction = KEY_RIGHT;
bool gameOver = false;
bool paused = false;

bool samePoint(Point a, Point b) {
    return a.y == b.y && a.x == b.x;
}

bool isOccupied(Point p) {
    for (const auto& s : snake) {
        if (samePoint(p, s)) return true;
    }
    for (const auto& obs : obstacles) {
        if (samePoint(p, obs)) return true;
    }
    if (samePoint(p, food) || samePoint(p, bonusFood)) return true;
    return false;
}

void placeFood() {
    Point p;
    do {
        p.y = rand() % HEIGHT;
        p.x = rand() % WIDTH;
    } while (isOccupied(p));
    food = p;
}

void placeBonusFood() {
    Point p;
    do {
        p.y = rand() % HEIGHT;
        p.x = rand() % WIDTH;
    } while (isOccupied(p));
    bonusFood = p;
    bonusTimer = 60;
}

void addObstacle() {
    Point p;
    do {
        p.y = rand() % HEIGHT;
        p.x = rand() % WIDTH;
    } while (isOccupied(p) || (abs(p.y - snake.front().y) < 4 && abs(p.x - snake.front().x) < 4));
    obstacles.push_back(p);
}

void initializeGame() {
    snake.clear();
    obstacles.clear();

    Point head = {HEIGHT / 2, WIDTH / 2};
    snake.push_back(head);
    snake.push_back({head.y, head.x - 1});
    snake.push_back({head.y, head.x - 2});

    score = 0;
    currentSpeed = 120;
    bonusFood = {-1, -1};
    bonusTimer = 0;
    direction = KEY_RIGHT;
    gameOver = false;
    paused = false;

    placeFood();
}

bool isOpposite(int newDirection) {
    return (direction == KEY_UP && newDirection == KEY_DOWN) ||
           (direction == KEY_DOWN && newDirection == KEY_UP) ||
           (direction == KEY_LEFT && newDirection == KEY_RIGHT) ||
           (direction == KEY_RIGHT && newDirection == KEY_LEFT);
}

void changeDirection(int key) {
    int newDirection = direction;

    switch (key) {
        case KEY_UP: case 'w': case 'W': newDirection = KEY_UP; break;
        case KEY_DOWN: case 's': case 'S': newDirection = KEY_DOWN; break;
        case KEY_LEFT: case 'a': case 'A': newDirection = KEY_LEFT; break;
        case KEY_RIGHT: case 'd': case 'D': newDirection = KEY_RIGHT; break;
    }

    if (!isOpposite(newDirection)) {
        direction = newDirection;
    }
}

void moveSnake() {
    Point newHead = snake.front();

    switch (direction) {
        case KEY_UP:    newHead.y--; break;
        case KEY_DOWN:  newHead.y++; break;
        case KEY_LEFT:  newHead.x--; break;
        case KEY_RIGHT: newHead.x++; break;
    }

   
    if (newHead.y < 0 || newHead.y >= HEIGHT ||
        newHead.x < 0 || newHead.x >= WIDTH) {
        gameOver = true;
        return;
    }

   
    for (const auto& obs : obstacles) {
        if (samePoint(newHead, obs)) {
            gameOver = true;
            return;
        }
    }

    bool eatingNormal = samePoint(newHead, food);
    bool eatingBonus = (bonusTimer > 0 && samePoint(newHead, bonusFood));
    bool eating = eatingNormal || eatingBonus;

   
    int bodyLimit = (int)snake.size() - (eating ? 0 : 1);
    for (int i = 0; i < bodyLimit; i++) {
        if (samePoint(newHead, snake[i])) {
            gameOver = true;
            return;
        }
    }

    snake.push_front(newHead);

  
    if (bonusTimer > 0) {
        bonusTimer--;
        if (bonusTimer == 0) {
            bonusFood = {-1, -1};
        }
    }

    if (eatingNormal) {
        score += 10;
        placeFood();

       
        if (currentSpeed > 50) {
            currentSpeed -= 3;
            timeout(currentSpeed);
        }

       
        if (score % 50 == 0 && bonusTimer == 0) {
            placeBonusFood();
        }

      
        if (score % 100 == 0) {
            addObstacle();
        }
    } else if (eatingBonus) {
        score += 30;
        bonusTimer = 0;
        bonusFood = {-1, -1};
    } else {
        snake.pop_back();
    }

    if (score > highScore) {
        highScore = score;
    }
}
void drawGame() {
    erase(); 

    mvprintw(0, 2, "============== SNAKE EVOLUTION ==============");
    mvprintw(1, 2, "Skor: %d  |  High Score: %d  |  Speed: %d%%",
             score, highScore, (130 - currentSpeed));

    if (bonusTimer > 0) {
        attron(COLOR_PAIR(3) | A_BOLD);
        mvprintw(2, 2, "BONUS ($) MUNCUL! Sisa waktu: %d", bonusTimer);
        attroff(COLOR_PAIR(3) | A_BOLD);
    }

    
    for (int x = 0; x < WIDTH + 2; x++) {
        mvaddch(3, x + 2, '#');
        mvaddch(HEIGHT + 4, x + 2, '#');
    }
    for (int y = 0; y < HEIGHT; y++) {
        mvaddch(y + 4, 2, '#');
        mvaddch(y + 4, WIDTH + 3, '#');
    }
    attroff(COLOR_PAIR(4));

    
    attron(COLOR_PAIR(5) | A_BOLD);
    for (const auto& obs : obstacles) {
        mvaddch(obs.y + 4, obs.x + 3, 'X');
    }
    attroff(COLOR_PAIR(5) | A_BOLD);

    
    attron(COLOR_PAIR(2) | A_BOLD);
    mvaddch(food.y + 4, food.x + 3, '*');
    attroff(COLOR_PAIR(2) | A_BOLD);

   
    if (bonusTimer > 0) {
        attron(COLOR_PAIR(3) | A_BOLD | A_BLINK);
        mvaddch(bonusFood.y + 4, bonusFood.x + 3, '$');
        attroff(COLOR_PAIR(3) | A_BOLD | A_BLINK);
    }

   
    for (int i = 0; i < (int)snake.size(); i++) {
        if (i == 0) {
            attron(COLOR_PAIR(1) | A_BOLD);
            mvaddch(snake[i].y + 4, snake[i].x + 3, '@');
            attroff(COLOR_PAIR(1) | A_BOLD);
        } else {
            attron(COLOR_PAIR(1));
            mvaddch(snake[i].y + 4, snake[i].x + 3, 'o');
            attroff(COLOR_PAIR(1));
        }
    }

    mvprintw(HEIGHT + 6, 2, "Kontrol: W/A/S/D atau Panah | P: Pause | Q: Keluar");
    mvprintw(HEIGHT + 7, 2, "Item: [*] +10 Poin  [$] +30 Poin  [X] Rintangan");

    if (paused) {
        attron(A_REVERSE);
        mvprintw(HEIGHT / 2 + 4, WIDTH / 2 - 5, " PERMAINAN DIJEDA ");
        attroff(A_REVERSE);
    }

    refresh();
}

void showStartScreen() {
    clear();
    mvprintw(4, 10, "=========================================");
    mvprintw(5, 10, "             SNAKE EVOLUTION             ");
    mvprintw(6, 10, "=========================================");
    mvprintw(8, 10, "- Makan [*] untuk +10 poin & speed up.");
    mvprintw(9, 10, "- Makan [$] untuk +30 poin sebelum waktu habis.");
    mvprintw(10, 10, "- Hindari dinding [#], badan sendiri, & rintangan [X].");
    mvprintw(12, 10, "Tekan tombol apa saja untuk mulai...");
    refresh();
    getch();
}

void showEndScreen() {
    clear();
    mvprintw(5, 12, "==================================");
    mvprintw(6, 12, "            GAME OVER!            ");
    mvprintw(7, 12, "==================================");
    mvprintw(9, 12, "Skor Akhir : %d", score);
    mvprintw(10, 12, "High Score : %d", highScore);
    mvprintw(12, 12, "Tekan [R] main lagi atau [Q] keluar.");
    refresh();
}

int main() {
    srand((unsigned int)time(0));

    initscr();
    noecho();
    cbreak();
    keypad(stdscr, TRUE);
    curs_set(0);

    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_GREEN, COLOR_BLACK);   // Ular
        init_pair(2, COLOR_RED, COLOR_BLACK);     // Makanan biasa
        init_pair(3, COLOR_YELLOW, COLOR_BLACK);
        init_pair(4, COLOR_CYAN, COLOR_BLACK);
        init_pair(5, COLOR_MAGENTA, COLOR_BLACK);
    }

    bool exitProgram = false;

    while (!exitProgram) {
        initializeGame();

        timeout(-1);
        showStartScreen();

        timeout(currentSpeed);
        flushinp();

        while (!gameOver) {
            drawGame();

            int key = getch();

            if (key == 'q' || key == 'Q') {
                exitProgram = true;
                break;
            }

            if (key == 'p' || key == 'P') {
                paused = !paused;
            }

            if (paused) {
                continue;
            }

            if (key != ERR) {
                changeDirection(key);
            }

            moveSnake();
        }

        if (exitProgram) break;

        timeout(-1);
        showEndScreen();

        while (true) {
            int choice = getch();
            if (choice == 'q' || choice == 'Q') {
                exitProgram = true;
                break;
            } else if (choice == 'r' || choice == 'R') {
                break;
            }
        }
    }

    endwin();
    return 0;
}
