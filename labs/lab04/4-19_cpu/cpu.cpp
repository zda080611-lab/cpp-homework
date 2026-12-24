#include "cpu.h"
#include <stdexcept>

CPU::CPU(unsigned mhz, unsigned wordSize, unsigned cores, bool ht)
{
    if (mhz == 0 || mhz > 3000 || (wordSize != 32 && wordSize != 64)
        || (cores != 1 && cores != 2 && cores != 4))
        throw std::invalid_argument("CPU 参数不在题目范围内");

    frequency = mhz;
    word64 = wordSize == 64;
    coreCode = cores == 4 ? 2 : cores - 1;
    hyperThread = ht;
}

void CPU::show(std::ostream& out) const
{
    out << frequency << " MHz，" << (word64 ? 64 : 32) << " 位，"
        << (1u << coreCode) << " 核，超线程 " << (hyperThread ? "是" : "否") << '\n';
}
