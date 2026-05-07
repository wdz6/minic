int main() {
    int count = 0;
    for (int i = 0; i < 3; i++) {
        if (i == 1) continue;
        for (int j = 0; j < 3; j++) {
            if (j == 1) continue;
            count++;
        }
    }
    putint(count);  // 输出 4
    return 0;
}