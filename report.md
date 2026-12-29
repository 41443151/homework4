#41443151 
作業四：稀疏矩陣

### 解題說明

這次作業是用鏈結串列儲存稀疏矩陣。矩陣中很多位置都是 0，所以只需要把不等於 0 的數值存成節點。

- MatrixNode：記錄 row、col、value，以及 rowLink 和 colLink。
- headnode：儲存矩陣有幾列、幾行。
- header：兩條環狀串列共同使用的頭節點。
- last：記錄 row list 的最後一個節點，方便加入新節點。
- av：存放回收的節點，之後需要新節點時可以重新使用。

rowLink 先照 row 排，再照 col 排；colLink 則是先照 col 排，再照 row 排。同一個非零元素只建立一個節點，兩條串列共用它。

#### Figure 4.25

```text
2 0 0 0
4 0 0 3
0 0 0 0
8 0 0 1
0 0 6 0
```

這個矩陣是 5 × 4，只有 6 個非零元素。下面實線表示 rowLink，虛線表示 colLink。

```mermaid
flowchart TD
    M["headnode (5, 4)"] --> H["header"]
    H --> A["A (0, 0, 2)"]
    A --> B["B (1, 0, 4)"]
    B --> C["C (1, 3, 3)"]
    C --> D["D (3, 0, 8)"]
    D --> E["E (3, 3, 1)"]
    E --> F["F (4, 2, 6)"]
    F --> H
    H -.-> A
    A -.-> B
    B -.-> D
    D -.-> F
    F -.-> C
    C -.-> E
    E -.-> H
```

```text
rowLink: header → A → B → C → D → E → F → header
colLink: header → A → B → D → F → C → E → header
```

### 程式實作

```cpp
#include <iostream>
#include <sstream>
#include <string>
using namespace std;
struct MatrixNode {
    int row, col;
    long long value;
    MatrixNode* rowLink;
    MatrixNode* colLink;
};
class Matrix {
private:
    struct AvailableList {
        MatrixNode* first = nullptr;
        ~AvailableList() {
            while (first != nullptr) {
                MatrixNode* p = first;
                first = first->rowLink;
                delete p;
            }
        }
    };
    static AvailableList av;
    MatrixNode* headnode; // 記錄矩陣大小
    MatrixNode* header;
    MatrixNode* last;
    static MatrixNode* GetNode(int r, int c, long long v) {
        MatrixNode* p;
        if (av.first == nullptr)
            p = new MatrixNode;
        else {
            p = av.first;
            av.first = p->rowLink;
        }
        *p = {r, c, v, nullptr, nullptr};
        return p;
    }
    Matrix(int rows, int cols) {
        headnode = GetNode(rows, cols, 0);
        try {
            header = GetNode(-1, -1, 0);
        } catch (...) {
            headnode->rowLink = av.first;
            av.first = headnode;
            throw;
        }
        headnode->rowLink = header;
        header->rowLink = header->colLink = header;
        last = header;
    }
    void Append(int r, int c, long long v) {
        if (v == 0) return;
        MatrixNode* p = GetNode(r, c, v);
        last->rowLink = p;
        p->rowLink = header;
        last = p;
    }
    // 先依 column 分組，再把各組依序接成環狀串列。
    void BuildColumns() {
        if (header->rowLink == header) return;
        struct Column {
            MatrixNode* first;
            MatrixNode* last;
        };
        Column* col = new Column[headnode->col]{};
        for (MatrixNode* p = header->rowLink; p != header; p = p->rowLink) {
            int c = p->col;
            if (col[c].first == nullptr)
                col[c].first = p;
            else
                col[c].last->colLink = p;
            col[c].last = p;
        }
        MatrixNode* p = header;
        for (int c = 0; c < headnode->col; c++) {
            if (col[c].first == nullptr) continue;
            p->colLink = col[c].first;
            p = col[c].last;
        }
        p->colLink = header;
        delete[] col;
    }
    void Swap(Matrix& b) {
        MatrixNode* temp = headnode;
        headnode = b.headnode;
        b.headnode = temp;
        temp = header;
        header = b.header;
        b.header = temp;
        temp = last;
        last = b.last;
        b.last = temp;
    }
    // 先比較 row，row 相同才比較 col。
    static bool Before(const MatrixNode* p, const MatrixNode* q) {
        return p->row < q->row ||
               (p->row == q->row && p->col < q->col);
    }
    Matrix Add(const Matrix& b, bool subtract) const {
        if (headnode->row != b.headnode->row ||
            headnode->col != b.headnode->col)
            throw "Different matrix dimensions";
        Matrix c(headnode->row, headnode->col);
        const MatrixNode* p = header->rowLink;
        const MatrixNode* q = b.header->rowLink;
        while (p != header && q != b.header) {
            if (Before(p, q)) {
                c.Append(p->row, p->col, p->value);
                p = p->rowLink;
            } else if (Before(q, p)) {
                c.Append(q->row, q->col, subtract ? -q->value : q->value);
                q = q->rowLink;
            } else {
                long long v;
                if (subtract) v = p->value - q->value;
                else v = p->value + q->value;
                c.Append(p->row, p->col, v);
                p = p->rowLink;
                q = q->rowLink;
            }
        }
        while (p != header) {
            c.Append(p->row, p->col, p->value);
            p = p->rowLink;
        }
        while (q != b.header) {
            c.Append(q->row, q->col, subtract ? -q->value : q->value);
            q = q->rowLink;
        }
        c.BuildColumns();
        return c;
    }
public:
    Matrix() : Matrix(0, 0) {}
    Matrix(const Matrix& a) : Matrix(a.headnode->row, a.headnode->col) {
        for (const MatrixNode* p = a.header->rowLink; p != a.header; p = p->rowLink)
            Append(p->row, p->col, p->value);
        BuildColumns();
    }
    const Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            Matrix temp(a);
            Swap(temp);
        }
        return *this;
    }
    // 整條 row list 接回 av，不可再沿 colLink 回收同一個節點。
    ~Matrix() {
        last->rowLink = av.first;
        av.first = headnode;
    }
    friend istream& operator>>(istream& in, Matrix& m) {
        int rows, cols;
        string line, extra;
        if (!getline(in >> ws, line)) return in;
        istringstream size(line);
        if (!(size >> rows >> cols) || (size >> extra) || rows < 0 || cols < 0) {
            in.setstate(ios::failbit);
            return in;
        }
        Matrix temp(rows, cols);
        int r, c, oldRow = -1, oldCol = -1;
        long long v;
        while (getline(in, line)) {
            istringstream term(line);
            if (!(term >> r >> c >> v) || (term >> extra)) break;
            if (r == -1 && c == -1 && v == 0) {
                temp.BuildColumns();
                m.Swap(temp);
                return in;
            }
            if (r < 0 || r >= rows || c < 0 || c >= cols ||
                r < oldRow || (r == oldRow && c <= oldCol)) break;
            temp.Append(r, c, v);
            oldRow = r;
            oldCol = c;
        }
        in.setstate(ios::failbit);
        return in;
    }
    friend ostream& operator<<(ostream& out, const Matrix& m) {
        out << m.headnode->row << ' ' << m.headnode->col << '\n';
        for (const MatrixNode* p = m.header->rowLink; p != m.header; p = p->rowLink)
            out << p->row << ' ' << p->col << ' ' << p->value << '\n';
        return out;
    }
    Matrix operator+(const Matrix& b) const { return Add(b, false); }
    Matrix operator-(const Matrix& b) const { return Add(b, true); }
    Matrix operator*(const Matrix& b) const {
        if (headnode->col != b.headnode->row)
            throw "Incompatible matrix dimensions";
        Matrix c(headnode->row, b.headnode->col);
        const MatrixNode* row = header->rowLink;
        while (row != header) {
            const MatrixNode* rowEnd = row;
            while (rowEnd != header && rowEnd->row == row->row)
                rowEnd = rowEnd->rowLink;
            const MatrixNode* col = b.header->colLink;
            while (col != b.header) {
                const MatrixNode* colEnd = col;
                while (colEnd != b.header && colEnd->col == col->col)
                    colEnd = colEnd->colLink;
                const MatrixNode* p = row;
                const MatrixNode* q = col;
                long long sum = 0;
                // A 的 col 對上 B 的 row 才相乘。
                while (p != rowEnd && q != colEnd) {
                    if (p->col < q->row)
                        p = p->rowLink;
                    else if (p->col > q->row)
                        q = q->colLink;
                    else {
                        sum += p->value * q->value;
                        p = p->rowLink;
                        q = q->colLink;
                    }
                }
                c.Append(row->row, col->col, sum);
                col = colEnd;
            }
            row = rowEnd;
        }
        c.BuildColumns();
        return c;
    }
    Matrix Transpose() const {
        Matrix c(headnode->col, headnode->row);
        for (const MatrixNode* p = header->colLink; p != header; p = p->colLink)
            c.Append(p->col, p->row, p->value);
        c.BuildColumns();
        return c;
    }
};
Matrix::AvailableList Matrix::av;
int main() {
    Matrix a, b;
    if (!(cin >> a >> b)) {
        cerr << "Invalid input\n";
        return 1;
    }
    Matrix copy(a);
    Matrix assigned;
    assigned = b;
    cout << "A:\n" << a << "B:\n" << b;
    cout << "Copy of A:\n" << copy << "Assigned B:\n" << assigned;
    cout << "A + B:\n";
    try { cout << a + b; }
    catch (const char* msg) { cout << msg << '\n'; }
    cout << "A - B:\n";
    try { cout << a - b; }
    catch (const char* msg) { cout << msg << '\n'; }
    cout << "A * B:\n";
    try { cout << a * b; }
    catch (const char* msg) { cout << msg << '\n'; }
    cout << "Transpose of A:\n" << a.Transpose();
    return 0;
}
```

| 題號 | 函式 | 用途 |
| --- | --- | --- |
| (a) | `operator>>` | 逐行讀取矩陣資料 |
| (b) | `operator<<` | 印出尺寸和非零元素 |
| (c) | `Matrix(const Matrix& a)` | 複製矩陣 |
| (d) | `operator=` | 指定另一個矩陣 |
| (e) | `~Matrix()` | 將節點接回 av |
| (f) | `operator+` | 矩陣相加 |
| (g) | `operator-` | 矩陣相減 |
| (h) | `operator*` | 矩陣相乘 |
| (i) | `Transpose()` | 轉置矩陣 |

題目中的指定運算子最後有 const，但指定時需要修改物件，所以程式沒有保留最後的 const。

**輸入與建立串列**

輸入的三元組本來就依照 row、col 排序，因此先用 Append 接到 row list 尾端，再用 BuildColumns 將節點依 col 分組並接成 column list。暫存陣列只放指標，建立完成後就釋放。

**加法與減法**

用 p、q 分別從 A、B 的第一個資料節點開始比較。位置相同就加減數值；位置不同就先處理較前面的節點。某邊走完後，再走訪另一邊剩下的節點。結果為 0 就不用建立新節點。

**乘法**

A 的 col 數要等於 B 的 row 數。以 A 的每個非空列去配對 B 的每個非空行，如果 p 的 col 和 q 的 row 相同，就將數值相乘並累加到 sum。這樣不需要把矩陣補滿 0 再計算。

**轉置**

把每個非零節點的 row 和 col 對調。由於原本的 column list 已經依 col 排好，直接照這條串列走訪就能建立轉置後的 row list。

**複製與解構**

複製時要建立新節點，不能只複製指標。解構時使用 last 將整條 row list（含 headnode 與 header）接回 av，因為 colLink 指到的是同一批節點，不需要再回收一次。

### 效能分析

令 R、C 是矩陣的 row、col 數，a、b 是 A、B 的非零項數，z 是結果的非零項數。k 是輸入的三元組數。乘法中 P 是 A 的非空列數，Q 是 B 的非空行數，R_A 是 A 的 row 數，C_B 是 B 的 col 數。

| 功能 | 本程式時間複雜度 | 傳統每列／行有 header 的表示法 |
| --- | --- | --- |
| 輸入 | O(k + C + 1) | O(k + max(R,C) + 1) |
| 輸出 | O(a + 1) | O(a + R + 1) |
| 複製建構子 | O(a + C + 1) | O(a + max(R,C) + 1) |
| 指定 | O(a + C + 1) | O(a + max(R,C) + 1) |
| 解構 | O(1) | 逐個回收 O(a + max(R,C) + 1)，整列回收 O(max(R,C) + 1) |
| 加、減法 | O(a + b + C + 1) | O(a + b + max(R,C) + 1) |
| 乘法 | O(a + Qa + Pb + C_B + 1) | O(R_A C_B + C_B a + R_A b + max(R_A,C_B) + 1) |
| 轉置 | O(a + R + 1) | O(a + max(R,C) + 1) |

傳統乘法欄假設每列和每行都配對計算；若傳統法也先找非空列、行，就能減少空列、行的運算。

本程式有 a 個資料節點，再加 headnode 及 header，總共 a + 2 個節點。傳統表示法則需要 a + max(R,C) + 1 個節點。

建立 column list 時會暫時用到 O(C) 的額外指標空間；加減法的結果與暫存陣列合計 O(z + C + 1)，乘法為 O(z + C_B + 1)，複製為 O(a + C + 1)，轉置為 O(a + R + 1)。輸出及解構額外空間為 O(1)。av 中回收的節點會保留到再次使用或程式結束。

### 測試與驗證

輸入時第一行是 row 數、col 數，後面每行是一組 row、col、value，索引從 0 開始。題目沒給結束標記的格式，因此使用 `-1 -1 0`。數值與中間運算結果需要在 long long 的範圍內。

測試輸入：

```text
2 2
0 0 2
0 1 3
1 1 4
-1 -1 0
2 2
0 1 -3
1 0 5
1 1 1
-1 -1 0
```

實際輸出：

```text
A:
2 2
0 0 2
0 1 3
1 1 4
B:
2 2
0 1 -3
1 0 5
1 1 1
Copy of A:
2 2
0 0 2
0 1 3
1 1 4
Assigned B:
2 2
0 1 -3
1 0 5
1 1 1
A + B:
2 2
0 0 2
1 0 5
1 1 5
A - B:
2 2
0 0 2
0 1 6
1 0 -5
1 1 3
A * B:
2 2
0 0 15
0 1 -3
1 0 20
1 1 4
Transpose of A:
2 2
0 0 2
1 0 3
1 1 4
```

| 測試 | 預期 | 結果 |
| --- | --- | --- |
| 3 加上 -3 | 該位置不存節點 | 通過 |
| 上面 A × B | 15、-3、20、4 | 通過 |
| Figure 4.25 轉置 | 4 × 5，6 個非零項 | 通過 |
| Figure 4.25 乘自己的轉置 | 5 × 5，10 個非零項 | 通過 |
| 非方陣、零矩陣、尺寸不符 | 正確結果或錯誤訊息 | 通過 |
| 複製、自己指定給自己、1000 次重複操作 | 原本複製的資料不變 | 通過 |
| 360 組隨機矩陣 | 與二維陣列的計算結果一致 | 通過 |

C++17 編譯無警告，標頭檔符合限制。AddressSanitizer 和 UndefinedBehaviorSanitizer 測試通過。測試環境限制使 LeakSanitizer 無法完成，沒有將記憶體洩漏列為已驗證項目。

#### 效能量測

A、B 都是 n × n 的對角矩陣，對角值分別是 2、3。GCC 使用 -O2 編譯，各組執行七次並取中位數。

| n | 列、行配對次數 n² | 完整執行時間（ms） |
| --- | --- | --- |
| 10 | 100 | 2.135 |
| 100 | 10,000 | 2.489 |
| 1000 | 1,000,000 | 9.988 |
| 3000 | 9,000,000 | 51.604 |

計時包含程式啟動、讀取、運算和輸出，不是只有乘法。

### 心得討論

這題的重點是分清楚 rowLink 和 colLink 的用途。加減法主要走 row list，但乘法會同時用到兩條串列。如果只確認輸出正確，還不能確定 column list 的接法沒有問題，因此需要再用乘法和轉置檢查。

另外，數值相減後等於 0 就不應存進矩陣。回收節點時也不能把兩條串列分別刪除，因為它們其實使用同一批節點。
