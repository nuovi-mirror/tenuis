#include <stdio.h>
#include <setjmp.h>

jmp_buf env;

void jump_function(void) {
    printf("Inside jump_function\n");
    longjmp(env, 42);

    printf("This should never print\n");
}

int main(void) {
    int result = setjmp(env);

    if (result == 0) {
        printf("Initial setjmp return: %d\n", result);
        jump_function();
    } else {
        printf("Returned from longjmp: %d\n", result);
    }

    printf("Program finished\n");
    return 0;
}
