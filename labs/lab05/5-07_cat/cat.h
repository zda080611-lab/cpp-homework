#ifndef CAT_H
#define CAT_H
class Cat
{
public:
    Cat();
    Cat(const Cat&);
    ~Cat();
    static int getNumOfCats();

private:
    static int numOfCats;
};
#endif
