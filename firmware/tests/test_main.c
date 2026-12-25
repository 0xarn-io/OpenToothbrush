#include "check.h"
int checks, failures;
void test_core(void);
void test_app(void);
void test_fuzz(void);
void test_plus(void);
int main(void)
{
    test_core();
    test_app();
    test_fuzz();
    test_plus();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
