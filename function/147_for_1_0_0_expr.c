int main() {
    int sum = 0;
    int i;

    // for循环示例
    for (i = 1;;) {
        if (i > 10) {
            break;
        }
        sum = sum + i;
        i = i + 1;
    }

    putint(sum);

    return 0;
}