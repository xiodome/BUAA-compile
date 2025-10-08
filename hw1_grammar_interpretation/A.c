#include<stdio.h>

const int a[2] = {1, 2};
const int b[3] = {}, c[4] = {1, 0 , 2};
int d[5] = {1, 0, 2};
int e[2];

void func2(int d[]) {
    printf("%d\n", d[0] + 3);//4
    if (d[0] == 1 || d[0] == 0) {
        printf("%d\n", d[1] + 5); //5
    }
    if (b[0] == 0 && b[1] != 1) {
        printf("%d\n", d[2] + 4); //6
    }
}

int main() {
    static int x;
    static int y, z;
    printf("23373273\n"); //1
    printf("2\n");
    printf("3\n");
    func2(d);
    printf("7\n");
    printf("8\n");
    printf("9\n");
    printf("end\n");
    return 0;
}