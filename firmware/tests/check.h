#ifndef CHECK_H
#define CHECK_H
#include <stdio.h>
extern int checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; \
    printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
#define CHECK_EQ(a, b) do { long a_ = (long)(a), b_ = (long)(b); checks++; if (a_ != b_) { failures++; \
    printf("  FAIL %s:%d  %s = %ld, expected %ld\n", __FILE__, __LINE__, #a, a_, b_); } } while (0)
#define RUN(t) do { int f_ = failures; t(); printf("%s %s\n", failures == f_ ? "ok  " : "FAIL", #t); } while (0)
#endif
