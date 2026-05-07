int main() {
    int count = 0;
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 2; j++)
            for (int k = 0; k < 2; k++)
                count++;
    putint(count);  // 输出 8
    return 0;
}