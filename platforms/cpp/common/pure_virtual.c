/* What a C++ program with pure virtual functions needs from the C++ runtime, for the builds that
 * link without one (Acorn). It is only reached if a pure virtual function is called, a bug: stop. */
void __cxa_pure_virtual(void)
{
    for (;;) {
    }
}
