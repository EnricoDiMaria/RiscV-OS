#include "lib/common.h"
#include "lib/math.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

void printc(char ch) {
    (void)ch;
}

int main(void) {
    char bytes[4] = {0};
    CHECK(memset(bytes, 'A', sizeof bytes) == bytes);
    for (size_t i = 0; i < sizeof bytes; i++)
        CHECK(bytes[i] == 'A');

    char source[] = "RISC-V";
    char destination[sizeof source];
    CHECK(memcpy(destination, source, sizeof source) == destination);
    CHECK(strcmp(destination, "RISC-V") == 0);

    char copied[16];
    CHECK(strcpy(copied, "kernel") == copied);
    CHECK(strcmp(copied, "kernel") == 0);

    CHECK(strcpy_s(copied, sizeof copied, "allocator") == copied);
    CHECK(strcmp(copied, "allocator") == 0);
    CHECK(strcpy_s(copied, 4, "memory") == NULL);
    CHECK(copied[0] == '\0');
    CHECK(strcpy_s(copied, sizeof copied, NULL) == NULL);
    CHECK(copied[0] == '\0');

    CHECK(strcmp("same", "same") == 0);
    CHECK(strcmp("alpha", "beta") < 0);
    CHECK(strcmp("beta", "alpha") > 0);

    char number[32];
    CHECK(itoa(number, 0) == number);
    CHECK(strcmp(number, "0") == 0);
    CHECK(strcmp(itoa(number, 12345), "12345") == 0);
    CHECK(strcmp(itoa(number, -12345), "-12345") == 0);

    char hexadecimal[17];
    CHECK(htoa(hexadecimal, 0x0123456789ABCDEFULL) == hexadecimal);
    CHECK(strcmp(hexadecimal, "0123456789ABCDEF") == 0);

    CHECK(power2exp(0) == 0);
    CHECK(power2exp(1) == 0);
    CHECK(power2exp(2) == 1);
    CHECK(power2exp(3) == 2);
    CHECK(power2exp(4) == 2);
    CHECK(power2exp(5) == 3);
    CHECK(power2exp(8) == 3);
    CHECK(power2exp(9) == 4);

    return 0;
}
