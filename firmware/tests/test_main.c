#include "check.h"
int checks, failures;
void test_core(void);
void test_app(void);
void test_fuzz(void);
void test_plus(void);
void test_ui(const char *pictures);
void test_coach(void);
void test_touch(void);
void test_speed(void);
int main(int argc, char **argv) /* optional: a folder for pictures of the display */
{
    test_core();
    test_app();
    test_fuzz();
    test_plus();
    test_coach();
    test_touch();
    test_speed();
    test_ui(argc > 1 ? argv[1] : 0);
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
