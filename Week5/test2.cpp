#include <iostream>
using namespace std;
class BaseClass {
public:
    void fn1() {
        cout << "调用 BaseClass::fn1()" << endl;
    }
    void fn2() {
        cout << "调用 BaseClass::fn2()" << endl;
    }
};

class DerivedClass : public BaseClass {
public:
    void fn1() {
        cout << "调用 DerivedClass::fn1()" << endl;
    }
    void fn2() {
        cout << "调用 DerivedClass::fn2()" << endl;
    }
};

int main() {
    cout << "=== 测试开始 ===" << endl;
    DerivedClass dObj;
    BaseClass* pBase = &dObj;
    DerivedClass* pDerived = &dObj;

    cout << "\n1. 使用 DerivedClass 对象调用：" << endl;
    dObj.fn1();
    dObj.fn2();

    cout << "\n2. 使用 DerivedClass 指针调用：" << endl;
    pDerived->fn1();
    pDerived->fn2();

    cout << "\n3. 使用 BaseClass 指针调用：" << endl;
    pBase->fn1();
    pBase->fn2();

    return 0;
}