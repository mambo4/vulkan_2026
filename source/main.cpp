#include <stdio.h>

/*

a rudimentary c console program
displays arguments passed via command line


*/


int main(int argc, char *argv[]) {
    // program logic
    printf("[%d] arguments\n", argc);
    for (int i=0;i<=argc; i++)
    {
        printf("arg[%d]: %s\n",i,argv[i]);
    }
    return 0;
}

