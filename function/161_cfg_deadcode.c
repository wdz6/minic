int main() {
    int x = 10;
    int y = 20;

    // 恒假条件的死代码
    if (0) {
        putint(1);
        return 1;
    }

    // 恒真条件后的死代码
    if (1) {
        putint(2);
    } else {
        putint(3);
    }

    x = x + y;
    putint(x);

    // 直接返回后的死代码
    return 0;

    // 以下都是不可达的死代码
    while (1 == 1) {
        putint(4);
        break;
    }

    return 1;
}