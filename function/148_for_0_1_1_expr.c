int main() {
    int sum = 0;
    int i;

    // for循环示例
    i = 1;
    for (; i <= 10; i = i + 1) {
        sum = sum + i;
    }

    putint(sum);

    return 0;
}