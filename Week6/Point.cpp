#include <iostream>
using namespace std;

class Point {
private:
    int x, y;

public:
    Point(int x = 0, int y = 0) : x(x), y(y) {}
    Point& operator++() {
        ++x;
        ++y;
        return *this; 
    }

    Point operator++(int) {
        Point temp = *this;
        ++x;
        ++y;
        return temp; 
    }
    Point& operator--() {
        --x;
        --y;
        return *this; 
    }

    Point operator--(int) {
        Point temp = *this; 
        --x;
        --y;
        return temp;
    }

    void show() const {
        cout << "(" << x << ", " << y << ")" << endl;
    }
};

int main() {
    Point p(10, 20);
    cout << "初始 p = ";
    p.show();
    Point p1 = ++p;
    cout << "++p 后,p = ";
    p.show();
    cout << "p1 (++p 返回值) = ";
    p1.show();
    Point p2 = p++;
    cout << "p++ 后,p = ";
    p.show();
    cout << "p2 (p++ 返回值) = ";
    p2.show();
    cout << "----------------" << endl;
    Point p3 = --p;
    cout << "--p 后,p = ";
    p.show();
    cout << "p3 (--p 返回值) = ";
    p3.show();
    Point p4 = p--;
    cout << "p-- 后,p = ";
    p.show();
    cout << "p4 (p-- 返回值) = ";
    p4.show();
    return 0;
}