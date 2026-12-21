// FRAKTOR — (c) fiftONE3 — TestMain.cpp
#include "TestFramework.h"

int main()
{
    int failedCases = 0;
    for (const auto& c : ftest::registry())
    {
        const int before = ftest::failures();
        std::printf("[ RUN  ] %s\n", c.name.c_str());
        c.fn();
        const bool ok = ftest::failures() == before;
        failedCases += ok ? 0 : 1;
        std::printf("[ %s ] %s\n", ok ? " OK " : "FAIL", c.name.c_str());
    }
    std::printf("\n%zu test cases, %d failed, %d failed checks\n", ftest::registry().size(), failedCases, ftest::failures());
    return ftest::failures() == 0 ? 0 : 1;
}
