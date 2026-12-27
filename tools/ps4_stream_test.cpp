// Host readback test. Compare the extracted PS4 stream to the original NAS2.
#include "../spring_stream.h"
#include <cstdio>
#include <cstring>
int main(int argc, char **argv) {
    if (argc != 3) return 2;
    SpringStream stream(argv[1]);
    FILE *ref = fopen(argv[2], "rb");
    if (!ref) return 2;
    unsigned char expect[131071], actual[131071];
    size_t total = 0;
    while (size_t n = fread(expect, 1, sizeof expect, ref)) {
        if (!stream.read(actual,n) || memcmp(actual,expect,n)) return 1;
        total += n;
    }
    if (ferror(ref) || !total || stream.read(actual,1)) return 1;
    fclose(ref);
    printf("NAS2: %zu bytes identical after decoding.\n",total);
}
