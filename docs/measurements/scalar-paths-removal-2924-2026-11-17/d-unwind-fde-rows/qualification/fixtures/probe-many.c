#include <stdint.h>

__attribute__((noinline)) int probe_frame_000(unsigned index)
{
    volatile uint8_t bytes[32768];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 0);
    return bytes[at] + 1;
}

__attribute__((noinline)) int probe_frame_001(unsigned index)
{
    volatile uint8_t bytes[36864];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 1);
    return bytes[at] + 2;
}

__attribute__((noinline)) int probe_frame_002(unsigned index)
{
    volatile uint8_t bytes[40960];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 2);
    return bytes[at] + 3;
}

__attribute__((noinline)) int probe_frame_003(unsigned index)
{
    volatile uint8_t bytes[45056];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 3);
    return bytes[at] + 4;
}

__attribute__((noinline)) int probe_frame_004(unsigned index)
{
    volatile uint8_t bytes[49152];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 4);
    return bytes[at] + 5;
}

__attribute__((noinline)) int probe_frame_005(unsigned index)
{
    volatile uint8_t bytes[53248];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 5);
    return bytes[at] + 6;
}

__attribute__((noinline)) int probe_frame_006(unsigned index)
{
    volatile uint8_t bytes[57344];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 6);
    return bytes[at] + 7;
}

__attribute__((noinline)) int probe_frame_007(unsigned index)
{
    volatile uint8_t bytes[61440];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 7);
    return bytes[at] + 8;
}

__attribute__((noinline)) int probe_frame_008(unsigned index)
{
    volatile uint8_t bytes[65536];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 8);
    return bytes[at] + 9;
}

__attribute__((noinline)) int probe_frame_009(unsigned index)
{
    volatile uint8_t bytes[69632];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 9);
    return bytes[at] + 10;
}

__attribute__((noinline)) int probe_frame_010(unsigned index)
{
    volatile uint8_t bytes[73728];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 10);
    return bytes[at] + 11;
}

__attribute__((noinline)) int probe_frame_011(unsigned index)
{
    volatile uint8_t bytes[77824];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 11);
    return bytes[at] + 12;
}

__attribute__((noinline)) int probe_frame_012(unsigned index)
{
    volatile uint8_t bytes[81920];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 12);
    return bytes[at] + 13;
}

__attribute__((noinline)) int probe_frame_013(unsigned index)
{
    volatile uint8_t bytes[86016];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 13);
    return bytes[at] + 14;
}

__attribute__((noinline)) int probe_frame_014(unsigned index)
{
    volatile uint8_t bytes[90112];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 14);
    return bytes[at] + 15;
}

__attribute__((noinline)) int probe_frame_015(unsigned index)
{
    volatile uint8_t bytes[94208];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 15);
    return bytes[at] + 16;
}

__attribute__((noinline)) int probe_frame_016(unsigned index)
{
    volatile uint8_t bytes[98304];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 16);
    return bytes[at] + 17;
}

__attribute__((noinline)) int probe_frame_017(unsigned index)
{
    volatile uint8_t bytes[102400];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 17);
    return bytes[at] + 18;
}

__attribute__((noinline)) int probe_frame_018(unsigned index)
{
    volatile uint8_t bytes[106496];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 18);
    return bytes[at] + 19;
}

__attribute__((noinline)) int probe_frame_019(unsigned index)
{
    volatile uint8_t bytes[110592];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 19);
    return bytes[at] + 20;
}

__attribute__((noinline)) int probe_frame_020(unsigned index)
{
    volatile uint8_t bytes[114688];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 20);
    return bytes[at] + 21;
}

__attribute__((noinline)) int probe_frame_021(unsigned index)
{
    volatile uint8_t bytes[118784];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 21);
    return bytes[at] + 22;
}

__attribute__((noinline)) int probe_frame_022(unsigned index)
{
    volatile uint8_t bytes[122880];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 22);
    return bytes[at] + 23;
}

__attribute__((noinline)) int probe_frame_023(unsigned index)
{
    volatile uint8_t bytes[126976];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 23);
    return bytes[at] + 24;
}

__attribute__((noinline)) int probe_frame_024(unsigned index)
{
    volatile uint8_t bytes[131072];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 24);
    return bytes[at] + 25;
}

__attribute__((noinline)) int probe_frame_025(unsigned index)
{
    volatile uint8_t bytes[32768];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 25);
    return bytes[at] + 26;
}

__attribute__((noinline)) int probe_frame_026(unsigned index)
{
    volatile uint8_t bytes[36864];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 26);
    return bytes[at] + 27;
}

__attribute__((noinline)) int probe_frame_027(unsigned index)
{
    volatile uint8_t bytes[40960];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 27);
    return bytes[at] + 28;
}

__attribute__((noinline)) int probe_frame_028(unsigned index)
{
    volatile uint8_t bytes[45056];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 28);
    return bytes[at] + 29;
}

__attribute__((noinline)) int probe_frame_029(unsigned index)
{
    volatile uint8_t bytes[49152];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 29);
    return bytes[at] + 30;
}

__attribute__((noinline)) int probe_frame_030(unsigned index)
{
    volatile uint8_t bytes[53248];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 30);
    return bytes[at] + 31;
}

__attribute__((noinline)) int probe_frame_031(unsigned index)
{
    volatile uint8_t bytes[57344];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 31);
    return bytes[at] + 32;
}

__attribute__((noinline)) int probe_frame_032(unsigned index)
{
    volatile uint8_t bytes[61440];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 32);
    return bytes[at] + 33;
}

__attribute__((noinline)) int probe_frame_033(unsigned index)
{
    volatile uint8_t bytes[65536];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 33);
    return bytes[at] + 34;
}

__attribute__((noinline)) int probe_frame_034(unsigned index)
{
    volatile uint8_t bytes[69632];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 34);
    return bytes[at] + 35;
}

__attribute__((noinline)) int probe_frame_035(unsigned index)
{
    volatile uint8_t bytes[73728];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 35);
    return bytes[at] + 36;
}

__attribute__((noinline)) int probe_frame_036(unsigned index)
{
    volatile uint8_t bytes[77824];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 36);
    return bytes[at] + 37;
}

__attribute__((noinline)) int probe_frame_037(unsigned index)
{
    volatile uint8_t bytes[81920];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 37);
    return bytes[at] + 38;
}

__attribute__((noinline)) int probe_frame_038(unsigned index)
{
    volatile uint8_t bytes[86016];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 38);
    return bytes[at] + 39;
}

__attribute__((noinline)) int probe_frame_039(unsigned index)
{
    volatile uint8_t bytes[90112];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 39);
    return bytes[at] + 40;
}

__attribute__((noinline)) int probe_frame_040(unsigned index)
{
    volatile uint8_t bytes[94208];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 40);
    return bytes[at] + 41;
}

__attribute__((noinline)) int probe_frame_041(unsigned index)
{
    volatile uint8_t bytes[98304];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 41);
    return bytes[at] + 42;
}

__attribute__((noinline)) int probe_frame_042(unsigned index)
{
    volatile uint8_t bytes[102400];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 42);
    return bytes[at] + 43;
}

__attribute__((noinline)) int probe_frame_043(unsigned index)
{
    volatile uint8_t bytes[106496];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 43);
    return bytes[at] + 44;
}

__attribute__((noinline)) int probe_frame_044(unsigned index)
{
    volatile uint8_t bytes[110592];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 44);
    return bytes[at] + 45;
}

__attribute__((noinline)) int probe_frame_045(unsigned index)
{
    volatile uint8_t bytes[114688];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 45);
    return bytes[at] + 46;
}

__attribute__((noinline)) int probe_frame_046(unsigned index)
{
    volatile uint8_t bytes[118784];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 46);
    return bytes[at] + 47;
}

__attribute__((noinline)) int probe_frame_047(unsigned index)
{
    volatile uint8_t bytes[122880];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 47);
    return bytes[at] + 48;
}

__attribute__((noinline)) int probe_frame_048(unsigned index)
{
    volatile uint8_t bytes[126976];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 48);
    return bytes[at] + 49;
}

__attribute__((noinline)) int probe_frame_049(unsigned index)
{
    volatile uint8_t bytes[131072];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 49);
    return bytes[at] + 50;
}

__attribute__((noinline)) int probe_frame_050(unsigned index)
{
    volatile uint8_t bytes[32768];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 50);
    return bytes[at] + 51;
}

__attribute__((noinline)) int probe_frame_051(unsigned index)
{
    volatile uint8_t bytes[36864];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 51);
    return bytes[at] + 52;
}

__attribute__((noinline)) int probe_frame_052(unsigned index)
{
    volatile uint8_t bytes[40960];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 52);
    return bytes[at] + 53;
}

__attribute__((noinline)) int probe_frame_053(unsigned index)
{
    volatile uint8_t bytes[45056];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 53);
    return bytes[at] + 54;
}

__attribute__((noinline)) int probe_frame_054(unsigned index)
{
    volatile uint8_t bytes[49152];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 54);
    return bytes[at] + 55;
}

__attribute__((noinline)) int probe_frame_055(unsigned index)
{
    volatile uint8_t bytes[53248];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 55);
    return bytes[at] + 56;
}

__attribute__((noinline)) int probe_frame_056(unsigned index)
{
    volatile uint8_t bytes[57344];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 56);
    return bytes[at] + 57;
}

__attribute__((noinline)) int probe_frame_057(unsigned index)
{
    volatile uint8_t bytes[61440];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 57);
    return bytes[at] + 58;
}

__attribute__((noinline)) int probe_frame_058(unsigned index)
{
    volatile uint8_t bytes[65536];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 58);
    return bytes[at] + 59;
}

__attribute__((noinline)) int probe_frame_059(unsigned index)
{
    volatile uint8_t bytes[69632];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 59);
    return bytes[at] + 60;
}

__attribute__((noinline)) int probe_frame_060(unsigned index)
{
    volatile uint8_t bytes[73728];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 60);
    return bytes[at] + 61;
}

__attribute__((noinline)) int probe_frame_061(unsigned index)
{
    volatile uint8_t bytes[77824];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 61);
    return bytes[at] + 62;
}

__attribute__((noinline)) int probe_frame_062(unsigned index)
{
    volatile uint8_t bytes[81920];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 62);
    return bytes[at] + 63;
}

__attribute__((noinline)) int probe_frame_063(unsigned index)
{
    volatile uint8_t bytes[86016];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 63);
    return bytes[at] + 64;
}

__attribute__((noinline)) int probe_frame_064(unsigned index)
{
    volatile uint8_t bytes[90112];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 64);
    return bytes[at] + 65;
}

__attribute__((noinline)) int probe_frame_065(unsigned index)
{
    volatile uint8_t bytes[94208];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 65);
    return bytes[at] + 66;
}

__attribute__((noinline)) int probe_frame_066(unsigned index)
{
    volatile uint8_t bytes[98304];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 66);
    return bytes[at] + 67;
}

__attribute__((noinline)) int probe_frame_067(unsigned index)
{
    volatile uint8_t bytes[102400];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 67);
    return bytes[at] + 68;
}

__attribute__((noinline)) int probe_frame_068(unsigned index)
{
    volatile uint8_t bytes[106496];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 68);
    return bytes[at] + 69;
}

__attribute__((noinline)) int probe_frame_069(unsigned index)
{
    volatile uint8_t bytes[110592];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 69);
    return bytes[at] + 70;
}

__attribute__((noinline)) int probe_frame_070(unsigned index)
{
    volatile uint8_t bytes[114688];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 70);
    return bytes[at] + 71;
}

__attribute__((noinline)) int probe_frame_071(unsigned index)
{
    volatile uint8_t bytes[118784];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 71);
    return bytes[at] + 72;
}

__attribute__((noinline)) int probe_frame_072(unsigned index)
{
    volatile uint8_t bytes[122880];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 72);
    return bytes[at] + 73;
}

__attribute__((noinline)) int probe_frame_073(unsigned index)
{
    volatile uint8_t bytes[126976];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 73);
    return bytes[at] + 74;
}

__attribute__((noinline)) int probe_frame_074(unsigned index)
{
    volatile uint8_t bytes[131072];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 74);
    return bytes[at] + 75;
}

__attribute__((noinline)) int probe_frame_075(unsigned index)
{
    volatile uint8_t bytes[32768];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 75);
    return bytes[at] + 76;
}

__attribute__((noinline)) int probe_frame_076(unsigned index)
{
    volatile uint8_t bytes[36864];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 76);
    return bytes[at] + 77;
}

__attribute__((noinline)) int probe_frame_077(unsigned index)
{
    volatile uint8_t bytes[40960];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 77);
    return bytes[at] + 78;
}

__attribute__((noinline)) int probe_frame_078(unsigned index)
{
    volatile uint8_t bytes[45056];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 78);
    return bytes[at] + 79;
}

__attribute__((noinline)) int probe_frame_079(unsigned index)
{
    volatile uint8_t bytes[49152];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 79);
    return bytes[at] + 80;
}

__attribute__((noinline)) int probe_frame_080(unsigned index)
{
    volatile uint8_t bytes[53248];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 80);
    return bytes[at] + 81;
}

__attribute__((noinline)) int probe_frame_081(unsigned index)
{
    volatile uint8_t bytes[57344];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 81);
    return bytes[at] + 82;
}

__attribute__((noinline)) int probe_frame_082(unsigned index)
{
    volatile uint8_t bytes[61440];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 82);
    return bytes[at] + 83;
}

__attribute__((noinline)) int probe_frame_083(unsigned index)
{
    volatile uint8_t bytes[65536];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 83);
    return bytes[at] + 84;
}

__attribute__((noinline)) int probe_frame_084(unsigned index)
{
    volatile uint8_t bytes[69632];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 84);
    return bytes[at] + 85;
}

__attribute__((noinline)) int probe_frame_085(unsigned index)
{
    volatile uint8_t bytes[73728];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 85);
    return bytes[at] + 86;
}

__attribute__((noinline)) int probe_frame_086(unsigned index)
{
    volatile uint8_t bytes[77824];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 86);
    return bytes[at] + 87;
}

__attribute__((noinline)) int probe_frame_087(unsigned index)
{
    volatile uint8_t bytes[81920];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 87);
    return bytes[at] + 88;
}

__attribute__((noinline)) int probe_frame_088(unsigned index)
{
    volatile uint8_t bytes[86016];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 88);
    return bytes[at] + 89;
}

__attribute__((noinline)) int probe_frame_089(unsigned index)
{
    volatile uint8_t bytes[90112];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 89);
    return bytes[at] + 90;
}

__attribute__((noinline)) int probe_frame_090(unsigned index)
{
    volatile uint8_t bytes[94208];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 90);
    return bytes[at] + 91;
}

__attribute__((noinline)) int probe_frame_091(unsigned index)
{
    volatile uint8_t bytes[98304];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 91);
    return bytes[at] + 92;
}

__attribute__((noinline)) int probe_frame_092(unsigned index)
{
    volatile uint8_t bytes[102400];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 92);
    return bytes[at] + 93;
}

__attribute__((noinline)) int probe_frame_093(unsigned index)
{
    volatile uint8_t bytes[106496];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 93);
    return bytes[at] + 94;
}

__attribute__((noinline)) int probe_frame_094(unsigned index)
{
    volatile uint8_t bytes[110592];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 94);
    return bytes[at] + 95;
}

__attribute__((noinline)) int probe_frame_095(unsigned index)
{
    volatile uint8_t bytes[114688];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 95);
    return bytes[at] + 96;
}

__attribute__((noinline)) int probe_frame_096(unsigned index)
{
    volatile uint8_t bytes[118784];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 96);
    return bytes[at] + 97;
}

__attribute__((noinline)) int probe_frame_097(unsigned index)
{
    volatile uint8_t bytes[122880];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 97);
    return bytes[at] + 98;
}

__attribute__((noinline)) int probe_frame_098(unsigned index)
{
    volatile uint8_t bytes[126976];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 98);
    return bytes[at] + 99;
}

__attribute__((noinline)) int probe_frame_099(unsigned index)
{
    volatile uint8_t bytes[131072];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 99);
    return bytes[at] + 100;
}

__attribute__((noinline)) int probe_frame_100(unsigned index)
{
    volatile uint8_t bytes[32768];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 100);
    return bytes[at] + 101;
}

__attribute__((noinline)) int probe_frame_101(unsigned index)
{
    volatile uint8_t bytes[36864];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 101);
    return bytes[at] + 102;
}

__attribute__((noinline)) int probe_frame_102(unsigned index)
{
    volatile uint8_t bytes[40960];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 102);
    return bytes[at] + 103;
}

__attribute__((noinline)) int probe_frame_103(unsigned index)
{
    volatile uint8_t bytes[45056];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 103);
    return bytes[at] + 104;
}

__attribute__((noinline)) int probe_frame_104(unsigned index)
{
    volatile uint8_t bytes[49152];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 104);
    return bytes[at] + 105;
}

__attribute__((noinline)) int probe_frame_105(unsigned index)
{
    volatile uint8_t bytes[53248];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 105);
    return bytes[at] + 106;
}

__attribute__((noinline)) int probe_frame_106(unsigned index)
{
    volatile uint8_t bytes[57344];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 106);
    return bytes[at] + 107;
}

__attribute__((noinline)) int probe_frame_107(unsigned index)
{
    volatile uint8_t bytes[61440];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 107);
    return bytes[at] + 108;
}

__attribute__((noinline)) int probe_frame_108(unsigned index)
{
    volatile uint8_t bytes[65536];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 108);
    return bytes[at] + 109;
}

__attribute__((noinline)) int probe_frame_109(unsigned index)
{
    volatile uint8_t bytes[69632];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 109);
    return bytes[at] + 110;
}

__attribute__((noinline)) int probe_frame_110(unsigned index)
{
    volatile uint8_t bytes[73728];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 110);
    return bytes[at] + 111;
}

__attribute__((noinline)) int probe_frame_111(unsigned index)
{
    volatile uint8_t bytes[77824];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 111);
    return bytes[at] + 112;
}

__attribute__((noinline)) int probe_frame_112(unsigned index)
{
    volatile uint8_t bytes[81920];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 112);
    return bytes[at] + 113;
}

__attribute__((noinline)) int probe_frame_113(unsigned index)
{
    volatile uint8_t bytes[86016];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 113);
    return bytes[at] + 114;
}

__attribute__((noinline)) int probe_frame_114(unsigned index)
{
    volatile uint8_t bytes[90112];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 114);
    return bytes[at] + 115;
}

__attribute__((noinline)) int probe_frame_115(unsigned index)
{
    volatile uint8_t bytes[94208];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 115);
    return bytes[at] + 116;
}

__attribute__((noinline)) int probe_frame_116(unsigned index)
{
    volatile uint8_t bytes[98304];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 116);
    return bytes[at] + 117;
}

__attribute__((noinline)) int probe_frame_117(unsigned index)
{
    volatile uint8_t bytes[102400];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 117);
    return bytes[at] + 118;
}

__attribute__((noinline)) int probe_frame_118(unsigned index)
{
    volatile uint8_t bytes[106496];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 118);
    return bytes[at] + 119;
}

__attribute__((noinline)) int probe_frame_119(unsigned index)
{
    volatile uint8_t bytes[110592];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 119);
    return bytes[at] + 120;
}

__attribute__((noinline)) int probe_frame_120(unsigned index)
{
    volatile uint8_t bytes[114688];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 120);
    return bytes[at] + 121;
}

__attribute__((noinline)) int probe_frame_121(unsigned index)
{
    volatile uint8_t bytes[118784];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 121);
    return bytes[at] + 122;
}

__attribute__((noinline)) int probe_frame_122(unsigned index)
{
    volatile uint8_t bytes[122880];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 122);
    return bytes[at] + 123;
}

__attribute__((noinline)) int probe_frame_123(unsigned index)
{
    volatile uint8_t bytes[126976];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 123);
    return bytes[at] + 124;
}

__attribute__((noinline)) int probe_frame_124(unsigned index)
{
    volatile uint8_t bytes[131072];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 124);
    return bytes[at] + 125;
}

__attribute__((noinline)) int probe_frame_125(unsigned index)
{
    volatile uint8_t bytes[32768];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 125);
    return bytes[at] + 126;
}

__attribute__((noinline)) int probe_frame_126(unsigned index)
{
    volatile uint8_t bytes[36864];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 126);
    return bytes[at] + 127;
}

__attribute__((noinline)) int probe_frame_127(unsigned index)
{
    volatile uint8_t bytes[40960];
    const unsigned at = index % sizeof(bytes);
    bytes[at] = (uint8_t)(at + 127);
    return bytes[at] + 128;
}
