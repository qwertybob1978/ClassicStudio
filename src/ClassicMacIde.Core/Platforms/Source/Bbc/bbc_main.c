/* /*@TITLE@*/ - a MODE 7 text program for the BBC Micro (cc65). */
static void vdu(unsigned char value)
{
    __A__ = value;
    __asm__("jsr $FFEE"); /* OSWRCH */
}

static void print(const char *text)
{
    while (*text) vdu((unsigned char)*text++);
    vdu(13);
    vdu(10);
}

int main(void)
{
    vdu(22); /* MODE 7 */
    vdu(7);
    print("HELLO FROM");
    print("/*@TITLE@*/");
    print("");
    print("PRESS A KEY");
    __asm__("jsr $FFE0"); /* OSRDCH */
    return 0;
}
