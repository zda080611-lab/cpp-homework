#include <iostream>
using namespace std;
class Cat {
private:
    static int numOfCats;

public:
    Cat() {
        ++numOfCats;
    }

    static int getNumOfCats() {
        return numOfCats;
    }
};




int Cat::numOfCats = 0;

int main() {
    cout << Cat::getNumOfCats() << endl;

    Cat cat1;
    Cat cat2;
    cout << Cat::getNumOfCats() << endl;

    Cat cat3;
    cout << cat3.getNumOfCats() << endl;

    return 0;
}