int findSpecialNumber(int target) {
    int sum = 0;
    int i;

    // for循环示例
    for (i = 1; i <= 20; i = i + 1) {
        // 如果 i 是 3 的倍数，跳过这次迭代
        if (i % 3 == 0) {
            continue;
        }

        sum = sum + i;

        // 如果和超过目标值，立即退出循环
        if (sum > target) {
            break;
        }

        // 如果找到目标值，立即返回
        if (sum == target) {
            return i;
        }
    }

    // 如果没有找到匹配的数，返回i
    return i;
}

int main() {
    int result;
    int target;

    // 36
    target = getint();
    result = findSpecialNumber(target);
    putint(result);
    putch(10);

    // 27
    target = getint();
    result = findSpecialNumber(target);
    putint(result);
    putch(10);

    // 15
    target = getint();
    result = findSpecialNumber(target);
    putint(result);
    putch(10);

    return 0;
}