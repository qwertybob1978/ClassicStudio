#include <stdio.h>
#include "adventure.hpp"
#include "pascal_text.hpp"
#include "receive_buffer.hpp"
static int checks, failed;
#define CHECK(c) do { checks++; if (!(c)) { failed++; printf("line %d: %s\n", __LINE__, #c); } } while (0)
int main()
{
    static Adventure a; static ReceiveBuffer b;
    CHECK(!strncmp(a.open_chest().status, "Locked", 6));
    CHECK(a.take_key().inventory != 0);
    CHECK(a.take_key().inventory == 0);
    CHECK(!strncmp(a.look().scene, "You hold", 8));
    CHECK(!strncmp(a.open_chest().inventory, "Inventory: treasure", 19));
    CHECK(!strncmp(a.take_key().status, "The adventure", 13));
    CHECK(!strcmp(a.reset().inventory, "Inventory: empty"));
    b.receive('a'); b.receive('b'); b.receive('\b'); b.receive(1); b.receive('\n');
    CHECK(b.bytes()[0] == 2 && b.bytes()[1] == 'a' && b.bytes()[2] == '\r');
    for (int i = 0; i < 300; i++) b.receive(static_cast<unsigned char>('a' + i % 26));
    CHECK(b.bytes()[0] == 255 && b.bytes()[255] == 'a' + 299 % 26);
    b.clear(); CHECK(b.bytes()[0] == 0);
    unsigned char in[] = {2, 'h', 'i'}, out[256];
    CHECK(line_to_send(in, out) == 3 && out[2] == '\r');
    CHECK(PascalText("hey").bytes()[0] == 3);
    printf("%d checks, %d failed\n", checks, failed);
    return failed != 0;
}
