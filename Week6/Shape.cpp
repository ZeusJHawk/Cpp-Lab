#include <iostream>
using namespace std;

const double PI = 3.1415;

class Shape {
public:
    virtual ~Shape() = default;
    virtual double getArea() const = 0;
    virtual double getPerim() const = 0;
};

class Rectangle : public Shape {
private:
    double width;
    double height;

public:
    Rectangle(double w, double h) : width(w), height(h) {}

    double getArea() const override {
        return width * height;
    }

    double getPerim() const override {
        return 2 * (width + height);
    }
};

class Circle : public Shape {
private:
    double radius;

public:
    Circle(double r) : radius(r) {}

    double getArea() const override {
        return PI * radius * radius;
    }

    double getPerim() const override {
        return 2 * PI * radius;
    }
};

int main() {
    Shape* shapes[] = {
        new Rectangle(3.0, 4.0),
        new Circle(2.5)
    };

    for (Shape* s : shapes) {
        cout << "面积: " << s->getArea()
             << ", 周长: " << s->getPerim() << endl;
        delete s;
    }

    return 0;
}
