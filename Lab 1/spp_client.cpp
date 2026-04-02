#include <iostream>
#include <fstream>
#include <string>
#include <conio.h>
#include <windows.h>
using namespace std;

const char* F1_PATH = "C:\\SETI\\Lab 1\\requests.bin";
const char* F2_PATH = "C:\\SETI\\Lab 1\\passwords.bin";

void gotoxy(int x, int y) {// Курсор консоли
    COORD coord = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), coord);
}

int main() {
    system("cls");

    string input = "";

    cout << "========================================" << endl;
    cout << "       PASSWORD GENERATOR              " << endl;
    cout << "========================================" << endl;
    cout << " Format: site,length,digits,symbols    " << endl;
    cout << " Example: google,12,1,1                " << endl;
    cout << "          vk,8,1,0                     " << endl;
    cout << "          mail,16,0,1                  " << endl;
    cout << "========================================" << endl;
    cout << " ENTER - send request                  " << endl;
    cout << " ESC   - exit                          " << endl;
    cout << "========================================" << endl;
    cout << endl;
    cout << "Enter request: ";
    cout << endl << endl << endl;
    cout << "> ";

    ofstream(F1_PATH).close();
    ofstream(F2_PATH).close();

    streampos last_pos = 0;

    while (true) {
        // Показываем ввод
        gotoxy(2, 13);
        cout << input << "                                      ";
        gotoxy(2 + input.length(), 13);

        if (_kbhit()) {// Обработка клавиш
            int key = _getch();

            if (key == 13) { // ENTER
                if (!input.empty()) {
                    ofstream f1(F1_PATH, ios::app | ios::binary);
                    f1 << input << "\n";
                    f1.close();

                    gotoxy(0, 15);
                    cout << "[SENT] Waiting for password...                  " << endl;
                    input = "";
                }
            }
            else if (key == 27) { // ESC
                break;
            }
            else if (key == 8) { // Backspace
                if (input.length() > 0) {
                    input.pop_back();
                }
            }
            else if (key >= 32 && key <= 126) { // Печатные символы
                input += char(key);
            }
        }

        // Читаем ответы
        ifstream f2(F2_PATH, ios::binary);
        if (f2.is_open()) {
            f2.seekg(0, ios::end);
            streampos curr_size = f2.tellg();

            if (curr_size > last_pos) {
                f2.seekg(last_pos);
                string line;
                while (getline(f2, line)) {
                    gotoxy(0, 16);
                    cout << "[PASSWORD] " << line << string(30, ' ') << endl;
                    Beep(800, 200);
                }
                last_pos = curr_size;
            }
            f2.close();
        }
        Sleep(50);
    }

    cout << "\n\nThank you! Goodbye!" << endl;
    return 0;
}