#include <iostream>
using namespace std;

class Shape {
public:

    virtual double getArea() const = 0; 
    virtual ~Shape() {} 
};

class Rectangle : public Shape {
protected:
    double width;
    double height;

public:
    Rectangle(double w, double h) : width(w), height(h) {}
    double getArea() const override {
        return width * height;
    }
    
    void setWidth(double w) { width = w; }
    void setHeight(double h) { height = h; }
};

class Circle : public Shape {
private:
    double radius;
    const double PI = 3.1415926;

public:
    Circle(double r) : radius(r) {}
    double getArea() const override {
        return PI * radius * radius;
    }
};

class Square : public Rectangle {
public:
    Square(double side) : Rectangle(side, side) {}
    void setWidth(double side) {
        width = side;
        height = side;
    }
    
    void setHeight(double side) {
        width = side;
        height = side;
    }
};

int main() {
    Rectangle rect(4.0, 5.0);
    Circle circle(3.0);
    Square square(4.0);

    Shape* shapes[3];
    shapes[0] = &rect;
    shapes[1] = &circle;
    shapes[2] = &square;
    
    cout << "Rectangle 的面积: " << shapes[0]->getArea() << endl; 
    cout << "Circle 的面积: " << shapes[1]->getArea() << endl; 
    cout << "Square 的面积: " << shapes[2]->getArea() << endl;

    return 0;
}