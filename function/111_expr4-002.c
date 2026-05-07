int main()
{
    int a;

    a = 0x021F + -0x2FF + 0x3F0000 + 0x4F * 0x5F + 0x6F / -0x2F +
        (0110 + 01 + 0 + 077 + -023 + -012) + 23 * 45 + 45 / 2 + 45 % 4 - 5;

    putint(a);

    return -2;
}