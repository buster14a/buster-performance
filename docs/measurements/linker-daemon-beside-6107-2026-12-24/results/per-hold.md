## Hold a 

| Unchanged relink | Timed | main, us | here, us | here - main, us, 95% | rounds |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects (543 arguments) | the daemon's answer | 71.6 | 71.9 | +0.2 [+0.2, +0.3] | 4000 |
| 512 C objects (543 arguments) | the client, start to exit | 165.9 | 165.6 | -0.3 [-0.6, -0.1] | 4000 |
| 128 C++ objects | the daemon's answer | 27.3 | 27.8 | +0.5 [+0.5, +0.6] | 4000 |
| 128 C++ objects | the client, start to exit | 96.1 | 96.4 | +0.3 [+0.1, +0.5] | 4000 |
| one small object | the daemon's answer | 12.1 | 12.3 | +0.2 [+0.2, +0.2] | 4000 |
| one small object | the client, start to exit | 71.8 | 71.9 | +0.1 [-0.0, +0.3] | 4000 |
| 512 C objects in a thin archive | the daemon's answer | 12.6 | 50.4 | +37.8 [+37.7, +37.8] | 4000 |
| 512 C objects in a thin archive | the client, start to exit | 73.8 | 110.8 | +36.9 [+36.8, +37.1] | 4000 |

| Ordinary link | Lanes | main, ms | here, ms | here / main - 1, 95% | rounds |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects (543 arguments) | one | 43.538 | 43.651 | +0.26% [+0.06, +0.41] | 60 |
| 512 C objects (543 arguments) | default | 17.082 | 17.016 | -0.38% [-1.20, +0.44] | 150 |
| 128 C++ objects | one | 28.867 | 28.928 | +0.21% [+0.09, +0.38] | 80 |
| 128 C++ objects | default | 10.438 | 10.423 | -0.14% [-0.93, +0.82] | 200 |
| one small object | one | 0.535 | 0.534 | -0.23% [-0.37, -0.08] | 1000 |
| one small object | default | 0.969 | 0.973 | +0.36% [-0.33, +1.17] | 1000 |

## Hold b 

| Unchanged relink | Timed | main, us | here, us | here - main, us, 95% | rounds |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects (543 arguments) | the daemon's answer | 71.8 | 72.2 | +0.5 [+0.4, +0.5] | 4000 |
| 512 C objects (543 arguments) | the client, start to exit | 166.6 | 166.7 | +0.1 [-0.2, +0.3] | 4000 |
| 128 C++ objects | the daemon's answer | 27.7 | 27.8 | +0.1 [+0.0, +0.1] | 4000 |
| 128 C++ objects | the client, start to exit | 96.7 | 96.7 | -0.0 [-0.2, +0.1] | 4000 |
| one small object | the daemon's answer | 12.2 | 12.3 | +0.1 [+0.1, +0.2] | 4000 |
| one small object | the client, start to exit | 71.2 | 71.3 | +0.1 [-0.0, +0.2] | 4000 |
| 512 C objects in a thin archive | the daemon's answer | 12.9 | 51.0 | +38.1 [+38.0, +38.1] | 4000 |
| 512 C objects in a thin archive | the client, start to exit | 74.3 | 111.5 | +37.2 [+37.0, +37.4] | 4000 |

| Ordinary link | Lanes | main, ms | here, ms | here / main - 1, 95% | rounds |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects (543 arguments) | one | 43.614 | 43.656 | +0.10% [-0.07, +0.26] | 60 |
| 512 C objects (543 arguments) | default | 17.076 | 17.106 | +0.18% [-0.72, +0.78] | 150 |
| 128 C++ objects | one | 28.866 | 28.922 | +0.19% [+0.07, +0.35] | 80 |
| 128 C++ objects | default | 10.412 | 10.329 | -0.79% [-1.65, +0.07] | 200 |
| one small object | one | 0.535 | 0.534 | -0.16% [-0.29, +0.00] | 1000 |
| one small object | default | 0.967 | 0.968 | +0.10% [-0.61, +0.81] | 1000 |

