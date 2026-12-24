#include <iostream>

int main()
{
    for (int row = 1; row <= 9; ++row)
    {
        for (int column = 1; column <= row; ++column)
        {
            if (column > 1)
                std::cout << '\t';
            std::cout << column << '*' << row << '=' << column * row;
        }
        std::cout << '\n';
    }
}
