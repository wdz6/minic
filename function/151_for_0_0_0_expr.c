int main() {
    int sum = 0;
    int i;

    // for循环示例
    i = 1;
    for (;;) {
        if (i > 10) {
            break;
        }
        sum = sum + i;
        i = i + 1;
    }

    putint(sum);

    return 0;
}