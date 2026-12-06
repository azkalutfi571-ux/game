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
