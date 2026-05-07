int main() {
    int i, j;
    int sum = 0;
    int row_sum;

    // 外层for循环
    for (i = 1; i <= 5; i = i + 1) {
        j = 1;
        row_sum = 0;

        // 内层while循环
        while (j <= i) {
            row_sum = row_sum + j;
            j = j + 1;
        }

        sum = sum + row_sum;
        putint(row_sum);  // 打印每行的和
    }

    putint(sum);  // 打印总和

    return 0;
}