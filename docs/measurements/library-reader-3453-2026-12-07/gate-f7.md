1019 libraries, 1019 with all three
| Exports and references | Libraries | Head cycles, median | Exact, median | Vector, median | Head / exact: least | Median | Most | Slower than exact | Head / vector: least | Median | Most | Slower than vector |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0–3 | 2 | 423 | 612 | 985 | 0.666 | 0.692 | 0.717 | 0 | 0.427 | 0.430 | 0.432 | 0 |
| 4–7 | 23 | 436 | 962 | 1,457 | 0.420 | 0.477 | 0.594 | 0 | 0.293 | 0.309 | 0.443 | 0 |
| 8–15 | 352 | 588 | 1,303 | 1,639 | 0.338 | 0.454 | 0.549 | 0 | 0.304 | 0.360 | 0.514 | 0 |
| 16–31 | 120 | 697 | 1,816 | 1,766 | 0.298 | 0.398 | 0.507 | 0 | 0.358 | 0.402 | 0.541 | 0 |
| 32–63 | 137 | 1,133 | 3,296 | 2,242 | 0.256 | 0.349 | 0.413 | 0 | 0.417 | 0.501 | 0.786 | 0 |
| 64–127 | 126 | 1,883 | 5,916 | 3,159 | 0.265 | 0.320 | 0.413 | 0 | 0.396 | 0.598 | 0.903 | 0 |
| 128–255 | 92 | 3,615 | 12,076 | 5,238 | 0.252 | 0.301 | 0.388 | 0 | 0.420 | 0.682 | 0.780 | 0 |
| 256–1023 | 116 | 7,938 | 28,788 | 11,392 | 0.225 | 0.278 | 0.373 | 0 | 0.383 | 0.742 | 0.834 | 0 |
| 1024–4095 | 41 | 37,101 | 140,326 | 55,368 | 0.219 | 0.263 | 0.333 | 0 | 0.387 | 0.777 | 0.899 | 0 |
| 4096 and more | 10 | 252,507 | 1,357,261 | 535,870 | 0.159 | 0.216 | 0.306 | 0 | 0.259 | 0.477 | 0.792 | 0 |

Closest to the exact path:
  0.717 /usr/lib/libicudata.so.78.3 1+0 head 423.1 exact 589.9 vector 979.2
  0.666 /usr/lib/libunwind-setjmp.so.0.0.0 2+0 head 423.2 exact 635.1 vector 991.0
  0.594 /usr/lib/libdl.so.2 3+4 head 728.6 exact 1225.6 vector 1646.0
  0.549 /usr/lib/xtables/libip6t_DNPT.so 1+9 head 671.6 exact 1223.1 vector 1615.5
  0.545 /usr/lib/librt.so.1 5+7 head 871.0 exact 1598.6 vector 1764.7
  0.545 /usr/lib/python3.14/lib-dynload/_testimportmultiple.cpython-314-x86_64-linux-gnu.so 3+5 head 592.9 exact 1088.6 vector 1490.6
  0.541 /usr/lib/xtables/libxt_socket.so 1+9 head 643.4 exact 1188.5 vector 1606.5
  0.540 /usr/lib/libBrokenLocale.so.1 2+6 head 649.1 exact 1202.6 vector 1628.9
Closest to the vector path:
  0.903 /usr/lib/libnsl.so.1 2+114 head 3846.9 exact 9305.6 vector 4259.6
  0.899 /usr/lib/libm.so.6 1194+29 head 27125.3 exact 83109.8 vector 30168.6
  0.886 /usr/lib/libc.so.6 2630+21 head 59423.4 exact 244779.8 vector 67075.6
  0.834 /usr/lib/libncursesw.so.6.6 761+120 head 17083.1 exact 63633.7 vector 20488.4
  0.817 /usr/lib/libdb-5.3.so 1808+137 head 36311.5 exact 138305.9 vector 44447.4
  0.816 /usr/lib/libcryptsetup.so.12.11.0 153+238 head 7440.1 exact 24420.0 vector 9117.7
  0.815 /usr/lib/libtcl8.6.so 887+198 head 20034.9 exact 70956.0 vector 24594.1
  0.812 /usr/lib/libpython3.14.so.1.0 1833+401 head 41601.2 exact 157912.3 vector 51224.3

0 problems
