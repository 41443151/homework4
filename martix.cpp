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
