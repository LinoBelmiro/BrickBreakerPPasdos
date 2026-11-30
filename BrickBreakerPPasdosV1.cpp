#include <ncurses.h> // Lino 1-52

const int WIDTH = 50;      // Lebar arena permainan (50 kolom)
const int HEIGHT = 22;     // Tinggi arena permainan (22 baris)
const int BRICK_ROWS = 4;  // Jumlah baris balok ke bawah
const int BRICK_COLS = 8;  // Jumlah kolom balok ke samping

int score = 0;             // Penyimpan nilai skor (masih 0)
int lives = 5;             // Penyimpan sisa nyawa pemain (awal 5)
bool isRunning = true;     // true = game jalan, false = berhenti

int paddleX = WIDTH / 2 - 4; // Posisi horizontal pemukul (di tengah layar)
const int paddleY = HEIGHT - 2; // Posisi vertikal pemukul (baris ke-20, dekat bawah)
const int paddleWidth = 8;   // Panjang papan pemukul (8 karakter)

int ballX = WIDTH / 2;     // Posisi horizontal bola (di tengah)
int ballY = paddleY - 1;   // Posisi vertikal bola (1 baris di atas pemukul)
int bricks[BRICK_ROWS][BRICK_COLS]; // Tabel data 4x8 untuk menyimpan status balok

void initNcurses() {
    initscr();              // Mengubah terminal biasa menjadi layar kanvas game
    noecho();               // Menyembunyikan huruf tombol yang diketik pemain
    curs_set(0);            // Menghilangkan kursor kedip-kedip agar tidak mengganggu
    keypad(stdscr, TRUE);   // Mengaktifkan tombol panah kiri & kanan keyboard
    nodelay(stdscr, TRUE);  // Game tetap jalan tanpa menunggu pemain menekan tombol
}

void drawArenaAndUI() {
    for (int x = 0; x <= WIDTH; x++) {
        mvaddch(0, x, '#');       // Gambar pagar atas dengan simbol #
        mvaddch(HEIGHT, x, '#');  // Gambar pagar bawah dengan simbol #
    }
    for (int y = 0; y <= HEIGHT; y++) {
        mvaddch(y, 0, '#');       // Gambar pagar kiri dengan simbol #
        mvaddch(y, WIDTH, '#');   // Gambar pagar kanan dengan simbol #
    }
    for (int i = 0; i < paddleWidth; i++) {
        mvaddch(paddleY, paddleX + i, '='); // Gambar pemukul sepanjang 8 simbol '='
    }
    mvprintw(HEIGHT + 1, 1, "SKOR: %d | NYAWA: %d | [A/D] Gerak | [Q] Keluar", score, lives);
    mvprintw(HEIGHT + 2, 1, "STATUS: Progress 1 (Prototipe Tampilan & Paddle)");
}

void updatePaddle(int ch) {
    if ((ch == KEY_LEFT || ch == 'a' || ch == 'A') && paddleX > 1) {
        paddleX -= 2; // Geser pemukul ke kiri 2 langkah jika belum mentok pagar kiri
        if (paddleX < 1) paddleX = 1;
    } else if ((ch == KEY_RIGHT || ch == 'd' || ch == 'D') && paddleX + paddleWidth < WIDTH) {
        paddleX += 2; // Geser pemukul ke kanan 2 langkah jika belum mentok pagar kanan
        if (paddleX + paddleWidth > WIDTH) paddleX = WIDTH - paddleWidth;
    }
}

void resetBall() {
    ballX = WIDTH / 2;
    ballY = paddleY - 1;
    ballDirX = 1;
    ballDirY = -1;
}

void drawBall() {
    mvaddch(ballY, ballX, 'O');
}

void updateBall() {
    // 1. Geser posisi bola sesuai arah gerak saat ini
    ballX += ballDirX;
    ballY += ballDirY;

    // 2. Pantulan dinding kiri & kanan
    if (ballX <= 1) {
        ballX = 1;
        ballDirX = -ballDirX;
    } else if (ballX >= WIDTH - 1) {
        ballX = WIDTH - 1;
        ballDirX = -ballDirX;
    }

    // 3. Pantulan dinding atas
    if (ballY <= 1) {
        ballY = 1;
        ballDirY = -ballDirY;
    }

    // 4. Pantulan saat bola menyentuh papan pemukul (Paddle)
    if (ballY == paddleY - 1 && ballX >= paddleX && ballX < paddleX + paddleWidth) {
        ballDirY = -ballDirY;
    }

    // 5. Bola jatuh melewati batas bawah (nyawa berkurang)
    if (ballY >= HEIGHT - 1) {
        lives--;
        if (lives > 0) {
            resetBall();
        } else {
            isRunning = false;
        }
    }
}
// TODO (Anggota 2):
// 1. Buat bola bergerak otomatis menggunakan ballDirX dan ballDirY
// 2. Tambahkan logika pantulan jika mengenai dinding kiri, kanan, dan atas
// 3. Tambahkan logika pantulan jika mengenai paddle
// 4. Kurangi lives jika bola jatuh melewati batas bawah arena
}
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

void checkBrickCollision() {
    // TODO (Anggota 3): Ubah nilai balok dari 1 menjadi 0 jika tertabrak bola & tambah skor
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
int main() {
    initNcurses();
    initBricks();
    resetBall();

    bool isWin = false;
    int frameCount = 0;

    while (isRunning) {
        int ch = getch();
        if (ch != ERR) {
            flushinp(); // Buang antrean tombol berlebih agar tidak delay
            if (ch == 'q' || ch == 'Q') {
                break;
            }
            updatePaddle(ch);
        }

        // Bola bergerak setiap 3 frame agar kontrol paddle tetap responsif
        if (frameCount % 3 == 0) {
            updateBall();
            if (checkBrickCollision()) {
                isWin = true;
                isRunning = false;
            }
        }

        // Gunakan erase() alih-alih clear() untuk menghilangkan flicker di Windows
        erase();
        drawArenaAndUI();
        drawBricks();
        drawBall();
        refresh();

        frameCount++;
        napms(25); // 25ms per frame (~40 FPS) bawaan ncurses
    }

    // Layar Akhir Sederhana
    nodelay(stdscr, FALSE);
    erase();
    if (isWin) {
        mvprintw(HEIGHT / 2, WIDTH / 2 - 8, "SELAMAT! KAMU MENANG!");
    } else {
        mvprintw(HEIGHT / 2, WIDTH / 2 - 5, "GAME OVER!");
    }
    mvprintw(HEIGHT / 2 + 1, WIDTH / 2 - 8, "Skor Akhir: %d", score);
    mvprintw(HEIGHT / 2 + 3, WIDTH / 2 - 13, "Tekan tombol apa saja untuk keluar...");
    refresh();
    getch();

    endwin();
    return 0;
}
