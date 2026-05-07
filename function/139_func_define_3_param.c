int test(int a, int b, int c)
{
    if(!((a < b) && (a > c))) {
        return 2;
    } else {
        return 1;
    }
}

int main()
{
    int a, b, c;
    int d;

    a = 1;
    b = 2;
    c = 3;

    d = test(a, b, c);

    return d;
}