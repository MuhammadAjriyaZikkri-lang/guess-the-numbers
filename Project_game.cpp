#include <ncurses.h>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <fstream>
#include <algorithm>
#include <string>

using namespace std;

struct Pemain { string username; string password; int totalScore; };
vector<Pemain> daftarPemain;
bool warnaAktif = false;

void initWarna() {
    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(1, COLOR_CYAN, -1);
        init_pair(2, COLOR_GREEN, -1);
        init_pair(3, COLOR_YELLOW, -1);
        init_pair(4, COLOR_MAGENTA, -1);
        warnaAktif = true;
    }
}

void pasangWarna(int pair, int attr = A_NORMAL) {
    if (warnaAktif) attron(COLOR_PAIR(pair) | attr);
    else if (attr != A_NORMAL) attron(attr);
}

void lepasWarna(int pair, int attr = A_NORMAL) {
    if (warnaAktif) attroff(COLOR_PAIR(pair) | attr);
    else if (attr != A_NORMAL) attroff(attr);
}

void loadUsers() {
    daftarPemain.clear();
    ifstream file("users.txt");
    Pemain p;
    while (file >> p.username >> p.password >> p.totalScore) daftarPemain.push_back(p);
}

void saveUsers() {
    ofstream file("users.txt");
    for (const auto& p : daftarPemain) file << p.username << " " << p.password << " " << p.totalScore << "\n";
}

int cariPemain(const string& u) {
    for (size_t i = 0; i < daftarPemain.size(); i++) if (daftarPemain[i].username == u) return i;
    return -1;
}

void simpanRiwayat(const string& u, int point, const string& hasil) {
    ofstream file("riwayat.txt", ios::app);
    if (file.is_open()) file << u << " " << point << " " << hasil << "\n";
}

string inputText(int r, int c, const string& label) {
    char buf[100] = "";
    move(r, c); clrtoeol();
    mvprintw(r, c, "%s: ", label.c_str());
    refresh();
    echo(); curs_set(1);
    getnstr(buf, 99);
    noecho(); curs_set(0);
    return string(buf);
}

void tunggu() {
    pasangWarna(1);
    mvprintw(LINES - 2, 2, "Tekan tombol apa saja untuk melanjutkan...");
    lepasWarna(1);
    refresh();
    getch();
}

void registerPemain() {
    clear(); box(stdscr, 0, 0);
    pasangWarna(1, A_BOLD); mvprintw(2, 4, "=== REGISTRASI AKUN BARU ==="); lepasWarna(1, A_BOLD);

    string u = inputText(4, 4, "Username (tanpa spasi)");
    string p = inputText(5, 4, "Password (tanpa spasi)");

    if (u.empty() || p.empty() || u.find_first_of(" \t\r\n") != string::npos || p.find_first_of(" \t\r\n") != string::npos) {
        pasangWarna(3); mvprintw(7, 4, "Input tidak valid / mengandung spasi / kosong!"); lepasWarna(3);
        tunggu(); return;
    }
    if (cariPemain(u) != -1) {
        pasangWarna(3); mvprintw(7, 4, "Username sudah terdaftar!"); lepasWarna(3);
        tunggu(); return;
    }

    daftarPemain.push_back({u, p, 0});
    saveUsers();
    pasangWarna(2, A_BOLD); mvprintw(7, 4, "Pendaftaran berhasil! Silakan login."); lepasWarna(2, A_BOLD);
    tunggu();
}

int login() {
    while (true) {
        clear(); box(stdscr, 0, 0);
        pasangWarna(1, A_BOLD); mvprintw(2, 4, "=== GUESS THE NUMBERS - LOGIN ==="); lepasWarna(1, A_BOLD);
        mvprintw(4, 4, "1. Login");
        mvprintw(5, 4, "2. Daftar Akun Baru");
        mvprintw(6, 4, "3. Keluar");
        mvprintw(8, 4, "Pilih [1-3]: ");
        refresh();

        char menu = getch();
        if (menu == '2') { registerPemain(); continue; }
        if (menu == '3') return -1;
        if (menu != '1') continue;

        clear(); box(stdscr, 0, 0);
        pasangWarna(1, A_BOLD); mvprintw(2, 4, "=== LOGIN PENGGUNA ==="); lepasWarna(1, A_BOLD);
        string u = inputText(4, 4, "Username");
        string p = inputText(5, 4, "Password");

        int idx = cariPemain(u);
        if (idx != -1 && daftarPemain[idx].password == p) {
            pasangWarna(2, A_BOLD); mvprintw(7, 4, "Login berhasil! Selamat datang, %s.", daftarPemain[idx].username.c_str()); lepasWarna(2, A_BOLD);
            tunggu(); return idx;
        }
        pasangWarna(3); mvprintw(7, 4, "Username atau password salah!"); lepasWarna(3);
        tunggu();
    }
}

void tampilkanLeaderboard() {
    clear(); box(stdscr, 0, 0);
    vector<Pemain> r = daftarPemain;
    sort(r.begin(), r.end(), [](const Pemain& a, const Pemain& b) {
        return a.totalScore != b.totalScore ? a.totalScore > b.totalScore : a.username < b.username;
    });

    pasangWarna(1, A_BOLD);
    mvprintw(2, 5, "========== LEADERBOARD ==========");
    mvprintw(4, 5, "RANK"); mvprintw(4, 15, "USERNAME"); mvprintw(4, 35, "TOTAL SCORE");
    lepasWarna(1, A_BOLD);

    if (r.empty()) {
        pasangWarna(4); mvprintw(6, 5, "Belum ada pemain."); lepasWarna(4);
        tunggu(); return;
    }

    int b = 6;
    for (size_t i = 0; i < r.size(); i++) {
        int pair = (i == 0) ? 3 : (i == 1 ? 2 : 1);
        pasangWarna(pair);
        mvprintw(b, 5, "%zu", i + 1);
        mvprintw(b, 15, "%s", r[i].username.c_str());
        mvprintw(b, 35, "%d", r[i].totalScore);
        lepasWarna(pair);
        if (++b >= LINES - 3) { tunggu(); clear(); box(stdscr, 0, 0); b = 3; }
    }
    tunggu();
}

void tampilkanRiwayat(const string& u) {
    clear(); box(stdscr, 0, 0);
    pasangWarna(1, A_BOLD);
    mvprintw(2, 5, "========== RIWAYAT (%s) ==========", u.c_str());
    mvprintw(4, 5, "POINT"); mvprintw(4, 18, "HASIL");
    lepasWarna(1, A_BOLD);

    ifstream file("riwayat.txt");
    string nama, hasil; int point, b = 6; bool found = false;
    while (file >> nama >> point >> hasil) {
        if (nama == u) {
            int pair = (hasil == "MENANG") ? 2 : 3;
            pasangWarna(pair);
            mvprintw(b, 5, "+%d", point);
            mvprintw(b, 18, "%s", hasil.c_str());
            lepasWarna(pair);
            found = true;
            if (++b >= LINES - 3) { tunggu(); clear(); box(stdscr, 0, 0); b = 3; }
        }
    }
    if (!found) { pasangWarna(4); mvprintw(6, 5, "Belum ada riwayat."); lepasWarna(4); }
    tunggu();
}

void mainkanRonde(int idx) {
    clear(); box(stdscr, 0, 0);
    int target = (rand() % 100) + 1, nyawa = 5;
    bool menang = false;

    while (nyawa > 0) {
        move(4, 4);
        clrtoeol();
        pasangWarna(nyawa == 1 ? 3 : 2, A_BOLD);
        mvprintw(4, 4, "Nyawa tersisa: ");
        for (int i = 0; i < nyawa; i++) {
            printw("<3 ");
        } lepasWarna(nyawa == 1 ? 3 : 2, A_BOLD);

    pasangWarna(1, A_BOLD);
    mvprintw(2, 4, "Tebak angka 1-100! (Pemain: %s)", daftarPemain[idx].username.c_str());
    lepasWarna(1, A_BOLD);

        string raw = inputText(6, 4, "Tebakan (1-100)");
        int tebakan = 0;
        try {
            size_t i = 0;
            tebakan = stoi(raw, &i);
            if (i != raw.size()) throw 0;
        } catch (...) {
            move(8, 4); clrtoeol(); pasangWarna(3); mvprintw(8, 4, "Input tidak valid!"); lepasWarna(3);
            refresh(); continue;
        }

        if (tebakan < 1 || tebakan > 100) {
            move(8, 4); clrtoeol(); pasangWarna(4); mvprintw(8, 4, "Harus rentang 1-100!"); lepasWarna(4);
            refresh(); continue;
        }
        
        if (tebakan == target) {menang = true; break;
        } else {
            nyawa--;
        }

        move(8, 4); clrtoeol(); move(9, 4); clrtoeol();
        pasangWarna(4);
        mvprintw(8, 4, tebakan > target ? "Terlalu besar!" : "Terlalu kecil!");
        lepasWarna(4);
        pasangWarna(abs(tebakan - target) <= 10 ? 2 : 3);
        mvprintw(9, 4, abs(tebakan - target) <= 10 ? "Info: Cukup dekat!" : "Info: Cukup jauh!");
        lepasWarna(abs(tebakan - target) <= 10 ? 2 : 3);
        refresh();
    }

    int point = menang ? (600 + (nyawa - 1) * 100) : 0;
    daftarPemain[idx].totalScore += point;
    saveUsers();
    simpanRiwayat(daftarPemain[idx].username, point, menang ? "MENANG" : "KALAH");

    pasangWarna(menang ? 2 : 3, A_BOLD);
    mvprintw(11, 4, "%s! Angkanya: %d", menang ? "MENANG" : "KALAH", target);
    mvprintw(12, 4, "Point didapat: +%d", point);
    lepasWarna(menang ? 2 : 3, A_BOLD);
    pasangWarna(1, A_BOLD);
    mvprintw(13, 4, "Total score kamu: %d", daftarPemain[idx].totalScore);
    lepasWarna(1, A_BOLD);
    tunggu();
}

int main() {
    initscr(); cbreak(); noecho(); curs_set(0);
    initWarna();
    srand(time(nullptr));
    loadUsers();

    int cur = login();
    if (cur == -1) { endwin(); return 0; }

    char p;
    do {
        clear(); box(stdscr, 0, 0);
        pasangWarna(1, A_BOLD); mvprintw(2, 4, "=== GUESS THE NUMBERS ==="); lepasWarna(1, A_BOLD);
        mvprintw(3, 4, "Pemain: %s | Score: %d", daftarPemain[cur].username.c_str(), daftarPemain[cur].totalScore);
        mvprintw(5, 4, "1. Mulai Main");
        mvprintw(6, 4, "2. Lihat Leaderboard");
        mvprintw(7, 4, "3. Lihat Riwayat");
        mvprintw(8, 4, "4. Ganti Akun");
        mvprintw(9, 4, "5. Keluar");
        mvprintw(11, 4, "Pilih [1-5]: ");
        refresh();

        p = getch();
        if (p == '1') mainkanRonde(cur);
        else if (p == '2') tampilkanLeaderboard();
        else if (p == '3') tampilkanRiwayat(daftarPemain[cur].username);
        else if (p == '4') { cur = login(); if (cur == -1) break; }
    } while (p != '5');

    endwin();
    return 0;
}