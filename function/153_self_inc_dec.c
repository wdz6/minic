int main() {
    int a, b, c, d;
    int sum = 0;

    // 测试自增和自减
    a = 5;
    b = ++a;  // 前缀自增
    putint(a);  // 输出 6
    putint(b);  // 输出 6

    c = 5;
    d = c++;  // 后缀自增
    putint(c);  // 输出 6
    putint(d);  // 输出 5

    a = 5;
    b = --a;  // 前缀自减
    putint(a);  // 输出 4
    putint(b);  // 输出 4

    c = 5;
    d = c--;  // 后缀自减
    putint(c);  // 输出 4
    putint(d);  // 输出 5

    // 在for循环中使用自增和自减
    for (int i = 0; i < 5; ++i) {
        sum = sum + i;
    }
    putint(sum);  // 输出 10 (0+1+2+3+4)

    sum = 0;
    for (int i = 5; i > 0; --i) {
        sum = sum + i;
    }
    putint(sum);  // 输出 15 (5+4+3+2+1)

    return 0;
}