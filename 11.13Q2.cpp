#include <iostream>
using namespace std;
class X;

class Y {
public:
    void g(X* p);
};

class Z;
void h(X* p);

class X {
private:
    int i;

public:
    explicit X(int value = 0) : i(value) {}

    int getI() const {
        return i;
    }

    friend void Y::g(X* p);
    friend class Z;
    friend void h(X* p);
};

class Z {
public:
    void f(X* p) {
        if (p != nullptr) {
            p->i += 5;
        }
    }
};

inline void Y::g(X* p) {
    if (p != nullptr) {
        p->i += 1;
    }
}

inline void h(X* p) {
    if (p != nullptr) {
        p->i += 10;
    }
}



int main() {
    X x(0);
    Y y;
    Z z;

    cout << x.getI() << endl;

    y.g(&x);
    cout << x.getI() << endl;

    z.f(&x);
    cout << x.getI() << endl;

    h(&x);
    cout << x.getI() << endl;

    return 0;
}