int main() {
    int count = 0;
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 2; j++)
          count++;
    putint(count);  // 输出 4
    return 0;
}