#ifndef CPU_H
#define CPU_H
#include <ostream>

class CPU
{
public:
    CPU(unsigned frequency, unsigned wordSize, unsigned coreCount, bool hyperThread);
    void show(std::ostream& out) const;

private:
    unsigned frequency : 12;  // 12 位足以容纳 3000 MHz。
    unsigned word64 : 1;      // 0 表示 32，1 表示 64。
    unsigned coreCode : 2;    // 0、1、2 分别对应 1、2、4 个核心。
    unsigned hyperThread : 1;
};
#endif
