int main()
{
    int a;
    int b;
    int c;
    int d;
    
    a = 1111111111;
    b = 0111111111;
    c = 0x11111111;

    d = a + b * c + (a / b + c) * 0xFFFFFFFF;

    putint(d);

    return 0;
}