#ifndef TREE_H
#define TREE_H
class Tree
{
public:
    explicit Tree(int years = 0);
    void grow(int years);
    int age() const;

private:
    int ages;
};
#endif
