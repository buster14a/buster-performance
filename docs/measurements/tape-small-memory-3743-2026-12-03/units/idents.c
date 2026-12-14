#define L0(p) p##0, p##1, p##2, p##3, p##4, p##5, p##6, p##7, p##8, p##9,
#define L1(p) L0(p##0) L0(p##1) L0(p##2) L0(p##3) L0(p##4) L0(p##5) L0(p##6) L0(p##7) L0(p##8) L0(p##9)
#define L2(p) L1(p##0) L1(p##1) L1(p##2) L1(p##3) L1(p##4) L1(p##5) L1(p##6) L1(p##7) L1(p##8) L1(p##9)
#define L3(p) L2(p##0) L2(p##1) L2(p##2) L2(p##3) L2(p##4) L2(p##5) L2(p##6) L2(p##7) L2(p##8) L2(p##9)
#define L4(p) L3(p##0) L3(p##1) L3(p##2) L3(p##3) L3(p##4) L3(p##5) L3(p##6) L3(p##7) L3(p##8) L3(p##9)
enum names { L4(n) names_count };
long run(long x)
{
    return x + names_count + n31415;
}
