#ifndef FRIEND_CLASSES_H
#define FRIEND_CLASSES_H
class X;
class Y
{
public:
    void g(X* x);
};

class Z
{
public:
    void f(X* x);
};

class X
{
public:
    int value() const;

private:
    int i = 0;
    friend void Y::g(X* x);
    friend class Z;
    friend void h(X* x);
};

void h(X* x);
#endif
