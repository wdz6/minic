//test domain of global var define and local define
int a = 3;
int b = 5;

int main(){
    int c;
    {
        int a = 5;
        c = a + b;
    }

	c = a + c;

    return c;
}