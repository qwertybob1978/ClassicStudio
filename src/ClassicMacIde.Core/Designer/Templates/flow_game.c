/* Generated from flow.graph.json by the text-game flow editor. Do not edit; change the flow instead. */
#include <stdio.h>

#define KIND_ROOM 0
#define KIND_CHOICE 1
#define KIND_ENDING 2

typedef struct { unsigned char kind; const char *text; signed char go[4]; } FlowNode;

/* go[]: north/yes, south/no, east, west; -1 = no exit. */
static const FlowNode flow_nodes[] = {
/*@NODES@*/};

static char flow_read(void)
{
    int c, first = 0;
    printf("> ");
    while ((c = getchar()) != '\n' && c != EOF) {
        if (first == 0 && c != ' ') first = c;
    }
    if (c == EOF && first == 0) return 'q';
    return (char)((first >= 'A' && first <= 'Z') ? first + 32 : first);
}

void flow_game_run(void)
{
    int here = /*@FIRST_NODE@*/;
    for (;;) {
        const FlowNode *node = &flow_nodes[here];
        char command;
        int next = -1;
        printf("\n%s\n", node->text);
        if (node->kind == KIND_ENDING) return;
        if (node->kind == KIND_ROOM) {
            printf("Exits:%s%s%s%s\n", node->go[0] >= 0 ? " n" : "", node->go[1] >= 0 ? " s" : "",
                   node->go[2] >= 0 ? " e" : "", node->go[3] >= 0 ? " w" : "");
        } else {
            printf("(y/n)\n");
        }
        command = flow_read();
        if (command == 'q') return;
        if (node->kind == KIND_ROOM) {
            next = command == 'n' ? node->go[0] : command == 's' ? node->go[1] : command == 'e' ? node->go[2] : command == 'w' ? node->go[3] : -1;
        } else {
            next = command == 'y' ? node->go[0] : command == 'n' ? node->go[1] : -1;
        }
        if (next >= 0) here = next; else printf("You cannot do that.\n");
    }
}
