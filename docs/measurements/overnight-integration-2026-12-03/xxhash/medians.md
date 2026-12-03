# Individual native xxHash measurements

The hash series contains main, the packed-shuffle PR, the direct-address PR, their pair, the original combined build and the identical main copy. The record series contains main, the shared returns PR, the original record-copy PR, record copies plus direct addresses, the original combined build and the identical main copy. The refined series contains main, original record copies, final record copies, the original combination, the final combination and the identical main copy.

| Series | Workload | Variant | Median ms | User cycles | User instructions |
| --- | --- | --- | ---: | ---: | ---: |
| hash | long | main | 294.881 | 1,627,319,297 | 1,539,495,169 |
| hash | long | shuffles | 295.019 | 1,627,798,452 | 1,539,495,155 |
| hash | long | addresses | 295.908 | 1,632,604,384 | 1,198,133,818 |
| hash | long | pair | 295.900 | 1,632,908,653 | 1,198,133,836 |
| hash | long | all | 89.616 | 489,433,838 | 1,075,804,943 |
| hash | long | main-copy | 295.158 | 1,627,824,600 | 1,539,495,177 |
| hash | short | main | 7.957 | 37,669,292 | 100,132,084 |
| hash | short | shuffles | 7.983 | 37,706,873 | 100,132,076 |
| hash | short | addresses | 7.982 | 37,660,112 | 100,132,076 |
| hash | short | pair | 8.027 | 37,851,268 | 100,132,075 |
| hash | short | all | 11.589 | 57,695,751 | 96,922,549 |
| hash | short | main-copy | 8.077 | 38,291,443 | 100,132,076 |
| record | long | main | 295.056 | 1,627,847,259 | 1,539,495,198 |
| record | long | returns | 294.909 | 1,627,326,956 | 1,539,495,176 |
| record | long | records | 96.759 | 529,129,392 | 1,417,166,291 |
| record | long | pair | 90.139 | 492,407,363 | 1,075,804,944 |
| record | long | all | 89.681 | 489,356,232 | 1,075,804,942 |
| record | long | main-copy | 294.891 | 1,627,347,804 | 1,539,495,160 |
| record | short | main | 8.124 | 38,225,523 | 100,132,075 |
| record | short | returns | 8.031 | 37,695,208 | 100,132,076 |
| record | short | records | 11.639 | 57,655,045 | 96,922,534 |
| record | short | pair | 11.659 | 57,656,944 | 96,922,536 |
| record | short | all | 11.637 | 57,605,750 | 96,922,539 |
| record | short | main-copy | 8.080 | 37,801,049 | 100,132,082 |
| refined | long | main | 294.883 | 1,627,296,862 | 1,539,495,156 |
| refined | long | original | 96.721 | 528,976,684 | 1,417,166,290 |
| refined | long | refined | 98.526 | 538,773,337 | 1,417,166,513 |
| refined | long | original-all | 89.537 | 489,301,721 | 1,075,804,942 |
| refined | long | refined-all | 90.231 | 492,745,132 | 1,075,805,134 |
| refined | long | main-copy | 294.993 | 1,627,838,982 | 1,539,495,159 |
| refined | short | main | 8.106 | 37,654,271 | 100,132,098 |
| refined | short | original | 11.779 | 57,857,509 | 96,922,534 |
| refined | short | refined | 8.492 | 39,311,147 | 99,062,224 |
| refined | short | original-all | 11.717 | 57,725,508 | 96,922,542 |
| refined | short | refined-all | 8.453 | 39,466,222 | 99,062,224 |
| refined | short | main-copy | 8.200 | 38,019,107 | 100,132,090 |
