/* The Acorn builds rename main() to cms_main(), which the C start-up code calls: in C++ the new
 * name needs C linkage. Included before main.cpp with -include. */
#ifdef __cplusplus
extern "C" int cms_main(void);
#endif
