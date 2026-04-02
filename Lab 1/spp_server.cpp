#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <ctime>
#include <windows.h>
#include <conio.h>
#include <sstream>
using namespace std;

const char* F1_PATH = "C:\\SETI\\Lab 1\\requests.bin";
const char* F2_PATH = "C:\\SETI\\Lab 1\\passwords.bin";

string generatePassword(int length, int digits, int symbols) {
    string chars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    if (digits == 1) chars += "0123456789";
    if (symbols == 1) chars += "!@#$%^&*()_+-=[]{}|;:,.<>?";

    string pass = "";
    for (int i = 0; i < length; i++) {
        pass += chars[rand() % chars.length()];
    }
    return pass;
}

int main() {
    srand(time(0));

    cout << "========================================" << endl;
    cout << "     PASSWORD GENERATOR - SERVER       " << endl;
    cout << "========================================" << endl;
    cout << " ESC - exit                            " << endl;
    cout << " Waiting for commands...               " << endl;
    cout << "========================================" << endl;

    ofstream(F1_PATH).close();
    ofstream(F2_PATH).close();

    streampos last_pos = 0;
    int request_id = 1;

    while (true) {
        ifstream f1(F1_PATH, ios::binary);
        if (f1.is_open()) {
            f1.seekg(0, ios::end);
            streampos curr_size = f1.tellg();

            if (curr_size > last_pos) {
                f1.seekg(last_pos);
                string line;

                while (getline(f1, line)) {
                    if (line.empty()) continue;

                    string site = "";
                    string temp = "";
                    int length = 8;
                    int digits = 0;
                    int symbols = 0;
                    int pos = 0;

                    while (pos < line.length() && line[pos] != ',') {
                        site += line[pos];
                        pos++;
                    }
                    pos++;

                    temp = "";
                    while (pos < line.length() && line[pos] != ',') {
                        temp += line[pos];
                        pos++;
                    }
                    if (!temp.empty()) length = atoi(temp.c_str());
                    pos++;

                    temp = "";
                    while (pos < line.length() && line[pos] != ',') {
                        temp += line[pos];
                        pos++;
                    }
                    if (!temp.empty()) digits = atoi(temp.c_str());
                    pos++;

                    temp = "";
                    while (pos < line.length() && line[pos] != ',') {
                        temp += line[pos];
                        pos++;
                    }
                    if (!temp.empty()) symbols = atoi(temp.c_str());

                    string password = generatePassword(length, digits, symbols);

                    ofstream f2(F2_PATH, ios::app | ios::binary);
                    f2 << request_id << "," << site << "," << password << "\n";
                    f2.close();

                    cout << "[GENERATED] " << site << " -> " << password << endl;
                    request_id++;
                }
                last_pos = curr_size;
            }
            f1.close();
        }

        if (_kbhit()) {
            if (_getch() == 27) {
                cout << "\nExit..." << endl;
                break;
            }
        }
        Sleep(100);
    }
    return 0;
}