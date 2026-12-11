#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <cstdlib>
#include <sstream>

using namespace std;

int N; // Размер доски
vector<vector<bool>> board; // Текущая доска: true - магараджа стоит
vector<pair<int, int>> currentSolution; // Текущее размещение магарадж
vector<pair<int, int>> bestSolution; // Найденное лучшее размещение
int maxCount = 0; // Максимальное количество найденных магарадж

// Проверка: бьёт ли магараджа из (r1,c1) клетку (r2,c2)
bool isAttacking(int r1, int c1, int r2, int c2) {
    if (r1 == r2 && c1 == c2) return false;
    // Ходы ферзя: строка, столбец, диагонали
    if (r1 == r2 || c1 == c2) return true;
    if (abs(r1 - r2) == abs(c1 - c2)) return true;
    // Ходы коня
    int dr = abs(r1 - r2);
    int dc = abs(c1 - c2);
    if ((dr == 2 && dc == 1) || (dr == 1 && dc == 2)) return true;
    return false;
}

// Проверка, можно ли поставить магараджу в (r,c)
bool canPlace(int r, int c) {
    for (auto& p : currentSolution) {
        if (isAttacking(p.first, p.second, r, c)) return false;
    }
    return true;
}

// Рекурсивный поиск расстановок
void search(int row) {
    // Обновляем лучшее решение
    if ((int)currentSolution.size() > maxCount) {
        maxCount = (int)currentSolution.size();
        bestSolution = currentSolution;
    }
    // Если достигли идеального решения - запоминаем
    if ((int)currentSolution.size() == N) {
        if (maxCount < N) {
            maxCount = N;
            bestSolution = currentSolution;
        }
        return;
    }
    if (row >= N) return;

    // Пробуем поставить магараджу в каждую клетку текущей строки
    for (int c = 0; c < N; ++c) {
        if (canPlace(row, c)) {
            currentSolution.push_back({ row, c });
            board[row][c] = true;
            search(row + 1);
            board[row][c] = false;
            currentSolution.pop_back();
        }
    }
    // Также пробуем пропустить строку (для поиска максимума, если идеал не найден)
    search(row + 1);
}

// Запись результата в result.txt
void writeResult(bool perfect) {
    ofstream out("result.txt");
    if (!out.is_open()) {
        cerr << "Error: cannot open result.txt for writing" << endl;
        return;
    }
    if (!perfect) {
        out << "Impossible to place " << N << " peaceful maharajas on " << N << "x" << N << " board." << endl;
        out << "Maximum possible number: " << maxCount << endl;
    }
    else {
        out << "Solution found: " << N << " peaceful maharajas on " << N << "x" << N << " board." << endl;
    }
    out << "Positions (row col):" << endl;
    for (auto& p : bestSolution) {
        out << p.first << " " << p.second << endl;
    }
    out.close();
}

// Запись таблицы в result_table.txt
void writeTable() {
    ofstream out("result_table.txt");
    if (!out.is_open()) {
        cerr << "Error: cannot open result_table.txt for writing" << endl;
        return;
    }
    vector<vector<char>> table(N, vector<char>(N, '-'));
    for (auto& p : bestSolution) {
        table[p.first][p.second] = 'M';
    }
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            out << table[i][j];
            if (j < N - 1) out << ' ';
        }
        out << endl;
    }
    out.close();
}

int main(int argc, char* argv[]) {
    // Проверка аргументов командной строки
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <n>" << endl;
        return 1;
    }

    // Парсинг n
    try {
        stringstream ss(argv[1]);
        ss >> N;
        if (ss.fail() || !ss.eof()) {
            cerr << "Error: invalid argument, expected integer" << endl;
            return 1;
        }
    }
    catch (...) {
        cerr << "Error: invalid argument" << endl;
        return 1;
    }

    if (N <= 0) {
        cerr << "Error: n must be positive" << endl;
        return 1;
    }

    // Инициализация
    board.assign(N, vector<bool>(N, false));
    currentSolution.clear();
    bestSolution.clear();
    maxCount = 0;

    // Поиск решения
    search(0);

    bool perfect = (maxCount == N);

    // Запись результатов
    writeResult(perfect);
    writeTable();

    // Открытие файлов системным вызовом
    system("result.txt");
    system("result_table.txt");

    return 0;
}