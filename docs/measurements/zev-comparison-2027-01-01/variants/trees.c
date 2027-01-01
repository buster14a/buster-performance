#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
    struct Node *left;
    struct Node *right;
} Node;

static Node *arena; static size_t used;
static Node *make_tree(int64_t depth) {
    if (depth <= 0) return NULL;
    Node *node = arena + used++;
    node->left = make_tree(depth - 1);
    node->right = make_tree(depth - 1);
    return node;
}

static int64_t check_tree(const Node *node) {
    if (!node) return 1;
    return 1 + check_tree(node->left) + check_tree(node->right);
}


int main(void) {
    arena = (Node *)malloc((size_t)1 << 24); const int64_t least = 4;
    const int64_t most = 18;
    Node *top = make_tree(most + 1);
    int64_t total = check_tree(top);
    used = 0;

    Node *kept = make_tree(most);
    for (int64_t depth = least; depth <= most; depth += 2) {
        int64_t rounds = 1LL << (most - depth + least);
        for (int64_t r = 0; r < rounds; r++) {
            size_t mark = used; Node *t = make_tree(depth);
            total += check_tree(t);
            used = mark;
        }
    }
    total += check_tree(kept);
    
    printf("%lld\n", (long long)total);
    return 0;
}
