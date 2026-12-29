/* Observe the policy for a nonempty pack stack with an unknown label. */
#pragma pack(push, valid, 1)
#pragma pack(pop, missing)
struct observed { char c; int i; };
#pragma pack(pop, valid)
struct after { char c; int i; };
unsigned char data[] = { sizeof(struct observed), _Alignof(struct observed),
                         sizeof(struct after), _Alignof(struct after) };
