#include <stdio.h>
typedef _Complex double Z; typedef _Complex float CF;
Z a = (Z){ 1 }; Z b = (float){ 0.1 }; Z c = (int){ 1.5 }; Z d = (CF){ 0.1 }; CF e = (Z){ 0.1 }; Z f = (float)0.1; Z g = (CF)0.1f;
int main(void) { printf("%.17g %.17g %.17g %.17g %.9g %.17g %.17g\n", __real__ a, __real__ b, __real__ c, __real__ d, __real__ e, __real__ f, __real__ g); }
