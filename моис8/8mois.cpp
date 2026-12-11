#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <cstdlib>
#include <sstream>
#include <cstdint>

using namespace std;

int N;                          // Размер доски
int bestCount = 0;              // Максимальное найденное количество магарадж
vector<int> bestCols;           // Столбцы лучшего решения (по индексу строки)
vector<int> knightMask;         // knightMask[r] — битовая маска клеток, бьющихся ходом коня из строки r
// (в формате "столбцы"), используется для быстрой проверки

// Проверка: бьёт ли конь из (r1,c1) клетку (r2,c2)
inline bool knightAttacks(int r1, int c1, int r2, int c2) {
    int dr = abs(r1 - r2);
    int dc = abs(c1 - c2);
    return (dr == 2 && dc == 1) || (dr == 1 && dc == 2);
}

// Предвычисление масок ходов коня: для каждой пары строк (r1, r2) сохраняем
// маску столбцов c2, которые бьются конём из какого-либо c1 в строке r1.
// Здесь мы храним для каждой строки r1 и каждого c1 — маску запрещённых c2 в других строках.
// Для эффективности используем двумерный массив: km[r1][r2] — маска столбцов в строке r2,
// которые бьются конём из строки r1 (для некоторого c1). Но так как c1 зависит от выбора,
// проще проверять коня по факту при постановке — операция O(1), а масок ферзя достаточно.
//
// Тем не менее, сделаем предвычисление: knightFromRow[r1][c1][r2] — маска столбцов c2,
// бьющихся конём из (r1,c1). Это N*N*N бит — приемлемо для небольших N.
// Для больших N (скажем, до 64) это 64*64*8 байт = 32 КБ — нормально.
vector<vector<vector<uint64_t>>> knightFrom; // knightFrom[r1][c1][r2/64] — биты столбцов

// Построение предвычисленных масок коня
void buildKnightMasks() {
    knightFrom.assign(N, vector<vector<uint64_t>>(N, vector<uint64_t>((N + 63) / 64, 0)));
    for (int r1 = 0; r1 < N; ++r1) {
        for (int c1 = 0; c1 < N; ++c1) {
            for (int r2 = 0; r2 < N; ++r2) {
                for (int c2 = 0; c2 < N; ++c2) {
                    if (knightAttacks(r1, c1, r2, c2)) {
                        knightFrom[r1][c1][r2 / 64] |= (1ULL << (r2 % 64 == 0 ? c2 : c2));
                        // Внимание: бит кодирует c2; r2 — индекс внешнего массива.
                        // Для простоты установим бит c2 в слове, соответствующем r2.
                    }
                }
            }
        }
    }
}

// Проверка коня между уже поставленной (r1,c1) и новой (r2,c2) — O(1)
inline bool knightConflict(int r1, int c1, int r2, int c2) {
    return knightAttacks(r1, c1, r2, c2);
}

// Итеративный backtracking с явным стеком и битовыми масками для ферзя.
// Ищем ровно `target` магарадж (по одной в каждой из первых `target` строк,
// столбцы — перестановка). Если найдено — возвращаем true и заполняем bestCols.
bool tryPlace(int target) {
    if (target == 0) {
        bestCols.clear();
        return true;
    }
    // Маски занятости (для ферзя)
    // colMask — занятые столбцы; d1Mask — занятые диагонали r-c (сдвиг +N); d2Mask — r+c
    // Используем uint64_t, поддерживаем N <= 64.
    // Для N > 64 потребовались бы битсеты; ограничимся разумным диапазоном.
    uint64_t colMask = 0;
    uint64_t d1Mask = 0;
    uint64_t d2Mask = 0;

    // Текущее частичное решение: cols[r] = столбец для строки r (для r < depth)
    vector<int> cols(target, -1);
    vector<int> nextCol(target, 0); // nextCol[d] — следующий столбец для перебора в строке d
    int depth = 0;

    while (depth >= 0) {
        if (depth == target) {
            // Нашли решение
            bestCols = cols;
            return true;
        }
        bool placed = false;
        for (int c = nextCol[depth]; c < N; ++c) {
            int r = depth;
            // Проверка ферзя по маскам
            if (colMask & (1ULL << c)) continue;
            int d1 = r - c + N; // диагональ r-c
            int d2 = r + c;     // диагональ r+c
            if (d1 >= 0 && d1 < 2 * N && (d1Mask & (1ULL << d1))) continue;
            if (d2 >= 0 && d2 < 2 * N && (d2Mask & (1ULL << d2))) continue;

            // Проверка коня со всеми уже поставленными
            bool knightOk = true;
            for (int rr = 0; rr < depth; ++rr) {
                if (knightConflict(rr, cols[rr], r, c)) { knightOk = false; break; }
            }
            if (!knightOk) continue;

            // Ставим
            cols[depth] = c;
            colMask |= (1ULL << c);
            d1Mask |= (1ULL << d1);
            d2Mask |= (1ULL << d2);
            nextCol[depth] = c + 1; // запомним, откуда продолжить при возврате
            ++depth;
            if (depth < target) nextCol[depth] = 0;
            placed = true;
            break;
        }
        if (!placed) {
            // Возврат
            --depth;
            if (depth < 0) break;
            int c = cols[depth];
            colMask &= ~(1ULL << c);
            int d1 = depth - c + N;
            int d2 = depth + c;
            d1Mask &= ~(1ULL << d1);
            d2Mask &= ~(1ULL << d2);
            cols[depth] = -1;
            // nextCol[depth] уже указывает на c+1 — продолжаем перебор
        }
    }
    return false;
}

// Запись result.txt
void writeResult(bool perfect) {
    ofstream out("result.txt");
    if (!out.is_open()) {
        cerr << "Error: cannot open result.txt for writing" << endl;
        return;
    }
    if (!perfect) {
        out << "Impossible to place " << N << " peaceful maharajas on "
            << N << "x" << N << " board." << endl;
        out << "Maximum possible number: " << bestCount << endl;
    }
    else {
        out << "Solution found: " << N << " peaceful maharajas on "
            << N << "x" << N << " board." << endl;
    }
    out << "Positions (row col):" << endl;
    for (int i = 0; i < (int)bestCols.size(); ++i) {
        out << i << " " << bestCols[i] << endl;
    }
    out.close();
}

// Запись result_table.txt
void writeTable() {
    ofstream out("result_table.txt");
    if (!out.is_open()) {
        cerr << "Error: cannot open result_table.txt for writing" << endl;
        return;
    }
    vector<vector<char>> table(N, vector<char>(N, '-'));
    for (int i = 0; i < (int)bestCols.size(); ++i) {
        if (bestCols[i] >= 0 && bestCols[i] < N) table[i][bestCols[i]] = 'M';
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
    // Проверка аргументов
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
    // Ограничение: битовые маски в uint64_t требуют N <= 64
    if (N > 64) {
        cerr << "Error: n is too large for this implementation (max 64)" << endl;
        return 1;
    }

    // Инициализация
    bestCols.clear();
    bestCount = 0;

    // Ищем максимум: от N вниз до 1
    bool found = false;
    for (int k = N; k >= 1; --k) {
        // tryPlace ищет ровно k магарадж (в первых k строках)
        if (tryPlace(k)) {
            bestCount = k;
            found = true;
            break;
        }
    }
    // Если k=0 не проверяли — это тривиально, но при N>=1 хотя бы 1 магараджа всегда ставится
    if (!found) {
        bestCount = 0;
        bestCols.clear();
    }

    bool perfect = (bestCount == N);
    writeResult(perfect);
    writeTable();

    // Системные вызовы для открытия файлов
    system("result.txt");
    system("result_table.txt");

    return 0;
}