// 函数定义
int calculate_sum_and_product(int a, int b, int c, int d) {
    int sum;
    int product;

    sum = a + b + c + d;
    product = a * b * c * d;

    // 返回和与积的差
    return sum - product;
}

// 主函数
int main()
{
    int result;

    // 调用函数并传递四个整数参数
    result = calculate_sum_and_product(5, 2, 3, 4);

    // 结果应该是 (5 + 2 + 3 + 4) - (5 * 2 * 3 * 4)
    // 结果 = 14 - 120 = -106
    putint(result);

    return 0;
}

