#include<stdio.h>

const int a = 1;
const int b = 2, c = 3, d = 4;
int e = a;
int f, g;
static int h;
static int m, n;

void func1() {
    printf("23373273\n"); //1
    return;
}

void func2(int x) {
    printf("2\n"); //2
}

int func3() {
    printf("3\n"); //3
    return -5;
}

int func4(int x, int y, int z) {
    printf("4\n"); //4
    return (x + y + z) / 2;
}

void func5(int c1) {
    int i, j;
    for ( ; ;) {
        break;
        if(i == 0) {

        } else {
            ;
        }
    } 
    for ( ; c1 != 0 ; ) {
        if (c1 >= 1) {
            c1 = c1 - 1;
        }
    }
    for (i = 0; ; ) {
        if (i <= 0) {
            break;
        }
    }
    for (; ; c1 = c1 + 1) {
        if (c1 == 0) {
            continue;
        }
        break;
    }
    for (i = 0, j = 0; i < 1; ) {
        i = i + 1;
    }
    for (i = 0; ; i = i + 1) {
        if (!i) {
            break;
        }
    }
    for ( ; c1 != 1; c1 = c1 + 1) {

    }
    for (i = 1; i > 0; i = i - 1) {
        return;
    }
}

int main() {
    func1(); 
    func2(2);
    int a1, b1;
    a1 = func3();
    a1 = +a1;
    a1 = -a1;
    b1 = func4(a1, a1 - 1, a1 - 2);
    printf("%d\n", a1); //5
    printf("%d\n", b1); //6
    if (a == 1) {
        printf("7\n");
    } else {
        {

        }
        ;
    }
    int c1, d1;
    c1 = b - a; //1;
    d1 = b * c / a % d;//2
    func5(c1);
    printf("8\n");
    printf("%d\n", b + c + d);
    printf("end\n");
    return 0;
}