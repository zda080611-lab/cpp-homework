#include "friend_classes.h"

int X::value() const
{
    return i;
}

void Y::g(X* x)
{
    if (x)
        x->i += 1;
}

void Z::f(X* x)
{
    if (x)
        x->i += 5;
}

void h(X* x)
{
    if (x)
        x->i += 10;
}
