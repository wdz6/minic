int main() {
    int count = 0;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (i == 1 && j == 1) break;
            count++;
        }
    }
    putint(count);  // 输出 7
    return 0;
}