int main() {
    int sum = 0;
    int i;

    // for循环示例
    i = 1;
    for (; ; i = i + 1) {
        if (i > 10) {
            break;
        }
        sum = sum + i;
    }

    putint(sum);

    return 0;
}