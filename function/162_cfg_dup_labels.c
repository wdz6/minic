int main() {

    int x;

    x = getint();

    if (x > 5) while (x < 10) {

        if (x == 7) {
            x = x + 1;
            putint(1);
        }

        if (x == 8) {
            putint(2);
            x = x + 1;
            continue;
        }

        if(x > 5 && x < 9) putint(3);

        putint(4);

        x = x + 1;
    }

    return 0;
}
