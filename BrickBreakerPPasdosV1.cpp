#include <ncurses.h>
#include <string>

// Konstanta ukuran arena
const int WIDTH = 50;      // Lebar arena permainan (50 kolom)
const int HEIGHT = 22;     // Tinggi arena permainan (22 baris)
const int BRICK_ROWS = 4;  // Jumlah baris balok ke bawah
const int BRICK_COLS = 8;  // Jumlah kolom balok ke samping

// Variabel Global Game State
int score = 0;
int lives = 3;
bool isRunning = true;

// Pengaturan Tingkat Kesulitan
int difficulty = 2;                 // 1 = Mudah, 2 = Sedang, 3 = Sulit
int ballStepInterval = 4;           // Jeda gerak bola (semakin kecil = semakin cepat)
std::string difficultyName = "SEDANG";

// Data Paddle (Lino)
int paddleX = WIDTH / 2 - 4;
const int paddleY = HEIGHT - 2;
int paddleWidth = 8;

// Data Bola (Andra)
int ballX = WIDTH / 2;
int ballY = paddleY - 1;
int ballDirX = 0;
int ballDirY = -1;

// Data Brick / Balok (Leo)
int bricks[BRICK_ROWS][BRICK_COLS];

// Bagian Lino
void initNcurses() {
    initscr();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);

    // Aktifkan pewarnaan terminal jika didukung
    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(1, COLOR_CYAN, -1);    // Bingkai arena
        init_pair(2, COLOR_GREEN, -1);   // Paddle
        init_pair(3, COLOR_YELLOW, -1);  // Bola
        init_pair(4, COLOR_RED, -1);     // Balok baris 1
        init_pair(5, COLOR_MAGENTA, -1); // Balok baris 2
        init_pair(6, COLOR_BLUE, -1);    // Balok baris 3
        init_pair(7, COLOR_CYAN, -1);    // Balok baris 4
    }
}

void drawBoxBorder(int top, int left, int bottom, int right) {
    attron(COLOR_PAIR(1) | A_BOLD);

    // Sudut bingkai
    mvaddch(top, left, ACS_ULCORNER);     // ┌
    mvaddch(top, right, ACS_URCORNER);    // ┐
    mvaddch(bottom, left, ACS_LLCORNER);  // └
    mvaddch(bottom, right, ACS_LRCORNER); // ┘

    // Garis horizontal atas & bawah
    mvhline(top, left + 1, ACS_HLINE, right - left - 1);
    mvhline(bottom, left + 1, ACS_HLINE, right - left - 1);

    // Garis vertikal kiri & kanan
    mvvline(top + 1, left, ACS_VLINE, bottom - top - 1);
    mvvline(top + 1, right, ACS_VLINE, bottom - top - 1);

    attroff(COLOR_PAIR(1) | A_BOLD);
}

void applyDifficulty(int level, bool resetLives) {
    difficulty = level;
    if (level == 1) {
        difficultyName = "MUDAH ";
        ballStepInterval = 6; // Bola bergerak lebih santai
        paddleWidth = 10;     // Paddle lebih lebar
        if (resetLives) lives = 5;
    } else if (level == 2) {
        difficultyName = "SEDANG";
        ballStepInterval = 4; // Kecepatan standar
        paddleWidth = 8;
        if (resetLives) lives = 3;
    } else if (level == 3) {
        difficultyName = "SULIT ";
        ballStepInterval = 2; // Bola bergerak cepat
        paddleWidth = 6;      // Paddle lebih pendek
        if (resetLives) lives = 2;
    }

    // Pastikan paddle tidak keluar pagar kanan saat lebarnya berubah
    if (paddleX + paddleWidth >= WIDTH) {
        paddleX = WIDTH - paddleWidth;
    }
}

void showDifficultyMenu() {
    nodelay(stdscr, FALSE); // Tunggu input pemain di menu awal
    erase();
    drawBoxBorder(2, 4, 16, 46);

    attron(A_BOLD);
    mvprintw(4, 16, "=== BRICK BREAKER ===");
    attroff(A_BOLD);

    mvprintw(6, 8, "Pilih Tingkat Kesulitan:");
    mvprintw(8, 10, "[1] MUDAH  - Paddle Lebar, Bola Santai");
    mvprintw(9, 10, "[2] SEDANG - Seimbang (Default)");
    mvprintw(10, 10, "[3] SULIT  - Paddle Pendek, Bola Cepat");
    mvprintw(13, 8, "Tekan 1, 2, atau 3 untuk mulai...");
    mvprintw(14, 8, "(Tekan Q untuk keluar)");
    refresh();

    while (true) {
        int ch = getch();
        if (ch == '1') {
            applyDifficulty(1, true);
            break;
        } else if (ch == '2' || ch == '\n' || ch == '\r') {
            applyDifficulty(2, true);
            break;
        } else if (ch == '3') {
            applyDifficulty(3, true);
            break;
        } else if (ch == 'q' || ch == 'Q') {
            isRunning = false;
            break;
        }
    }

    nodelay(stdscr, TRUE); // Kembalikan ke mode real-time
}

void drawArenaAndUI() {
    // Gambar batas pinggiran halus menggunakan garis box-drawing
    drawBoxBorder(0, 0, HEIGHT, WIDTH);

    // Gambar Paddle dengan penanda zona tengah ('-') agar mudah dibidik
    int sideZone = paddleWidth / 3;
    attron(COLOR_PAIR(2) | A_BOLD);
    mvaddch(paddleY, paddleX, '[');
    for (int i = 1; i < paddleWidth - 1; i++) {
        if (i >= sideZone && i < paddleWidth - sideZone) {
            mvaddch(paddleY, paddleX + i, '-'); // Zona pantul lurus
        } else {
            mvaddch(paddleY, paddleX + i, '='); // Zona pantul serong
        }
    }
    mvaddch(paddleY, paddleX + paddleWidth - 1, ']');
    attroff(COLOR_PAIR(2) | A_BOLD);

    // Tampilkan HUD informasi
    mvprintw(HEIGHT + 1, 1, "SKOR: %-4d | NYAWA: %d | LEVEL: %s", score, lives, difficultyName.c_str());
    mvprintw(HEIGHT + 2, 1, "[A/D / Panah] Gerak | [1/2/3] Level | [Q] Keluar");
}

void updatePaddle(int ch) {
    // Geser 1 kolom per langkah pada 60 FPS agar gerakan halus & presisi
    if ((ch == KEY_LEFT || ch == 'a' || ch == 'A') && paddleX > 1) {
        paddleX--;
    } else if ((ch == KEY_RIGHT || ch == 'd' || ch == 'D') && paddleX + paddleWidth < WIDTH) {
        paddleX++;
    }
}

//Bagian 2 : Andra
void resetBall() {
    ballX = paddleX + (paddleWidth / 2);
    ballY = paddleY - 1;
    ballDirX = 0;  // Mulai lurus ke atas agar mudah dikontrol
    ballDirY = -1;
}

void drawBall() {
    attron(COLOR_PAIR(3) | A_BOLD);
    mvaddch(ballY, ballX, 'O');
    attroff(COLOR_PAIR(3) | A_BOLD);
}

void updateBall() {
    ballX += ballDirX;
    ballY += ballDirY;

    // Pantulan dinding kiri & kanan
    if (ballX <= 1) {
        ballX = 1;
        ballDirX = -ballDirX;
    } else if (ballX >= WIDTH - 1) {
        ballX = WIDTH - 1;
        ballDirX = -ballDirX;
    }

    // Pantulan dinding atas
    if (ballY <= 1) {
        ballY = 1;
        ballDirY = -ballDirY;
    }

    // Pantulan saat mengenai Paddle (3 zona: kiri, tengah lurus, kanan)
    if (ballY == paddleY - 1 && ballX >= paddleX && ballX < paddleX + paddleWidth) {
        ballDirY = -1;
        int hitOffset = ballX - paddleX;
        int sideZone = paddleWidth / 3;

        if (hitOffset < sideZone) {
            ballDirX = -1; // Kena bagian kiri paddle -> pantul serong kiri
        } else if (hitOffset >= paddleWidth - sideZone) {
            ballDirX = 1;  // Kena bagian kanan paddle -> pantul serong kanan
        } else {
            ballDirX = 0;  // Kena bagian tengah paddle -> pantul lurus ke atas
        }
    }

    // Bola jatuh melewati batas bawah (nyawa berkurang)
    if (ballY >= HEIGHT - 1) {
        lives--;
        if (lives > 0) {
            resetBall();
        } else {
            isRunning = false;
        }
    }
}
// Bagian : Leo
void initBricks() {
    for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
            bricks[r][c] = 1; // Isi semua 32 kotak dengan angka 1 (artinya balok masih utuh)
        }
    }
}

void drawBricks() {
    for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
            if (bricks[r][c] == 1) { // Jika balok bernilai 1, gambar '[===]' di layar
                mvprintw(2 + r, 3 + (c * 6), "[===]");
            }
        }
    }
}

bool checkBrickCollision() {
    int remainingBricks = 0;

    for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
            if (bricks[r][c] == 1) {
                remainingBricks++;
                int brickStartX = 3 + (c * 6);
                int brickEndX = brickStartX + 4;
                int brickY = 2 + r;

                if (ballY == brickY && ballX >= brickStartX && ballX <= brickEndX) {
                    bricks[r][c] = 0;
                    ballDirY = -ballDirY;
                    score += 10;
                    remainingBricks--;
                }
            }
        }
    }

    return remainingBricks == 0;
}
// ==========================================
// GAME LOOP UTAMA
// ==========================================
void initBricks() {
    for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
            bricks[r][c] = 1;
        }
    }
}

void drawBricks() {
    for (int r = 0; r < BRICK_ROWS; r++) {
        int colorPair = 4 + (r % 4); // Warna berbeda tiap baris balok
        attron(COLOR_PAIR(colorPair) | A_BOLD);
        for (int c = 0; c < BRICK_COLS; c++) {
            if (bricks[r][c] == 1) {
                mvprintw(2 + r, 3 + (c * 6), "[===]");
            }
        }
        attroff(COLOR_PAIR(colorPair) | A_BOLD);
    }
}

bool checkBrickCollision() {
    int remainingBricks = 0;

    for (int r = 0; r < BRICK_ROWS; r++) {
        for (int c = 0; c < BRICK_COLS; c++) {
            if (bricks[r][c] == 1) {
                remainingBricks++;
                int brickStartX = 3 + (c * 6);
                int brickEndX = brickStartX + 4;
                int brickY = 2 + r;

                if (ballY == brickY && ballX >= brickStartX && ballX <= brickEndX) {
                    bricks[r][c] = 0;
                    ballDirY = -ballDirY;
                    score += 10 * difficulty; // Skor lebih besar di level sulit
                    remainingBricks--;
                }
            }
        }
    }

    return remainingBricks == 0;
}

// ==========================================
// GAME LOOP UTAMA
// ==========================================
int main() {
    initNcurses();
    showDifficultyMenu();

    if (!isRunning) {
        endwin();
        return 0;
    }

    initBricks();
    resetBall();

    bool isWin = false;
    int frameCount = 0;

    while (isRunning) {
        // Baca seluruh antrean tombol tanpa membuang input agar kontrol super responsif
        int ch;
        while ((ch = getch()) != ERR) {
            if (ch == 'q' || ch == 'Q') {
                isRunning = false;
                break;
            } else if (ch == '1' || ch == '2' || ch == '3') {
                applyDifficulty(ch - '0', false); // Ubah kesulitan langsung saat main
            } else {
                updatePaddle(ch);
            }
        }

        // Kecepatan bola mengikuti tingkat kesulitan yang dipilih
        if (frameCount % ballStepInterval == 0) {
            updateBall();
            if (checkBrickCollision()) {
                isWin = true;
                isRunning = false;
            }
        }

        erase();
        drawArenaAndUI();
        drawBricks();
        drawBall();
        refresh();

        frameCount++;
        napms(16); // ~60 FPS agar gerakan paddle mulus dan responsif
    }

    // Layar Akhir (bersihkan sisa antrean tombol gerakan agar tidak langsung tertutup)
    nodelay(stdscr, FALSE);
    flushinp();
    napms(400);
    flushinp();

    erase();
    drawBoxBorder(6, 5, 16, 45);
    attron(A_BOLD);
    if (isWin) {
        mvprintw(8, 15, "SELAMAT! KAMU MENANG!");
    } else {
        mvprintw(8, 20, "GAME OVER!");
    }
    attroff(A_BOLD);
    mvprintw(10, 16, "Skor Akhir : %d", score);
    mvprintw(11, 16, "Level      : %s", difficultyName.c_str());
    mvprintw(13, 8, "Tekan [ENTER] atau [Q] untuk keluar");
    refresh();

    while (true) {
        int exitCh = getch();
        if (exitCh == '\n' || exitCh == '\r' || exitCh == KEY_ENTER || exitCh == 'q' || exitCh == 'Q') {
            break;
        }
    }

    endwin();
    return 0;
}
