// Chapter 23: portability. Sizes differ between machines; state what you need and build it byte by byte.
#include "cpptest.hpp"

namespace
{

// A saved score is four bytes, low byte first, on every machine.
void put_u32(unsigned char *out, unsigned long value)
{
    for (int i = 0; i < 4; ++i) out[i] = static_cast<unsigned char>((value >> (8 * i)) & 0xFF);
}

unsigned long get_u32(const unsigned char *in)
{
    unsigned long value = 0;
    for (int i = 3; i >= 0; --i) value = (value << 8) | in[i];
    return value;
}

void the_same_bytes_everywhere()
{
    unsigned char bytes[4];
    put_u32(bytes, 0x12345678ul);
    CHECK_EQ(bytes[0], 0x78);
    CHECK_EQ(bytes[3], 0x12);
    CHECK(get_u32(bytes) == 0x12345678ul);
    CHECK(sizeof(long) >= 4); // int may be 2: 16-bit DOS
}

} // namespace

int main()
{
    the_same_bytes_everywhere();
    return cpptest::report();
}
