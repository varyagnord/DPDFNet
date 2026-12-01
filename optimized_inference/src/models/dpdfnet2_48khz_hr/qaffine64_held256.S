/* Private K64 projection using 16 register-held activation groups. */
.intel_syntax noprefix
.text
.p2align 5
.globl dpdf_qaffine64_held256
.hidden dpdf_qaffine64_held256
.type dpdf_qaffine64_held256,@function
dpdf_qaffine64_held256:
    .cfi_startproc
    vbroadcastss ymm15, xmm0
    mov eax, DWORD PTR [rsp+8]
    neg eax
    vmovd xmm14, eax
    vpbroadcastd ymm14, xmm14
    mov r10d, DWORD PTR [rsp+16]
    mov eax, 0x00010001
    vmovd xmm8, eax
    vpbroadcastd ymm8, xmm8
    vpbroadcastd ymm16, DWORD PTR [rdi+0]
    vpbroadcastd ymm17, DWORD PTR [rdi+4]
    vpbroadcastd ymm18, DWORD PTR [rdi+8]
    vpbroadcastd ymm19, DWORD PTR [rdi+12]
    vpbroadcastd ymm20, DWORD PTR [rdi+16]
    vpbroadcastd ymm21, DWORD PTR [rdi+20]
    vpbroadcastd ymm22, DWORD PTR [rdi+24]
    vpbroadcastd ymm23, DWORD PTR [rdi+28]
    vpbroadcastd ymm24, DWORD PTR [rdi+32]
    vpbroadcastd ymm25, DWORD PTR [rdi+36]
    vpbroadcastd ymm26, DWORD PTR [rdi+40]
    vpbroadcastd ymm27, DWORD PTR [rdi+44]
    vpbroadcastd ymm28, DWORD PTR [rdi+48]
    vpbroadcastd ymm29, DWORD PTR [rdi+52]
    vpbroadcastd ymm30, DWORD PTR [rdi+56]
    vpbroadcastd ymm31, DWORD PTR [rdi+60]
.p2align 5
.Ltile:
    vpxor ymm0, ymm0, ymm0
    vpxor ymm1, ymm1, ymm1
    vpxor ymm2, ymm2, ymm2
    vpxor ymm3, ymm3, ymm3
    vpxor ymm4, ymm4, ymm4
    vpxor ymm5, ymm5, ymm5
    vpxor ymm6, ymm6, ymm6
    vpxor ymm7, ymm7, ymm7
    {evex} vpdpbusd ymm0, ymm16, YMMWORD PTR [rsi+0]
    {evex} vpdpbusd ymm1, ymm16, YMMWORD PTR [rsi+512]
    {evex} vpdpbusd ymm2, ymm16, YMMWORD PTR [rsi+1024]
    {evex} vpdpbusd ymm3, ymm16, YMMWORD PTR [rsi+1536]
    {evex} vpdpbusd ymm4, ymm16, YMMWORD PTR [rsi+2048]
    {evex} vpdpbusd ymm5, ymm16, YMMWORD PTR [rsi+2560]
    {evex} vpdpbusd ymm6, ymm16, YMMWORD PTR [rsi+3072]
    {evex} vpdpbusd ymm7, ymm16, YMMWORD PTR [rsi+3584]
    {evex} vpdpbusd ymm0, ymm17, YMMWORD PTR [rsi+32]
    {evex} vpdpbusd ymm1, ymm17, YMMWORD PTR [rsi+544]
    {evex} vpdpbusd ymm2, ymm17, YMMWORD PTR [rsi+1056]
    {evex} vpdpbusd ymm3, ymm17, YMMWORD PTR [rsi+1568]
    {evex} vpdpbusd ymm4, ymm17, YMMWORD PTR [rsi+2080]
    {evex} vpdpbusd ymm5, ymm17, YMMWORD PTR [rsi+2592]
    {evex} vpdpbusd ymm6, ymm17, YMMWORD PTR [rsi+3104]
    {evex} vpdpbusd ymm7, ymm17, YMMWORD PTR [rsi+3616]
    {evex} vpdpbusd ymm0, ymm18, YMMWORD PTR [rsi+64]
    {evex} vpdpbusd ymm1, ymm18, YMMWORD PTR [rsi+576]
    {evex} vpdpbusd ymm2, ymm18, YMMWORD PTR [rsi+1088]
    {evex} vpdpbusd ymm3, ymm18, YMMWORD PTR [rsi+1600]
    {evex} vpdpbusd ymm4, ymm18, YMMWORD PTR [rsi+2112]
    {evex} vpdpbusd ymm5, ymm18, YMMWORD PTR [rsi+2624]
    {evex} vpdpbusd ymm6, ymm18, YMMWORD PTR [rsi+3136]
    {evex} vpdpbusd ymm7, ymm18, YMMWORD PTR [rsi+3648]
    {evex} vpdpbusd ymm0, ymm19, YMMWORD PTR [rsi+96]
    {evex} vpdpbusd ymm1, ymm19, YMMWORD PTR [rsi+608]
    {evex} vpdpbusd ymm2, ymm19, YMMWORD PTR [rsi+1120]
    {evex} vpdpbusd ymm3, ymm19, YMMWORD PTR [rsi+1632]
    {evex} vpdpbusd ymm4, ymm19, YMMWORD PTR [rsi+2144]
    {evex} vpdpbusd ymm5, ymm19, YMMWORD PTR [rsi+2656]
    {evex} vpdpbusd ymm6, ymm19, YMMWORD PTR [rsi+3168]
    {evex} vpdpbusd ymm7, ymm19, YMMWORD PTR [rsi+3680]
    {evex} vpdpbusd ymm0, ymm20, YMMWORD PTR [rsi+128]
    {evex} vpdpbusd ymm1, ymm20, YMMWORD PTR [rsi+640]
    {evex} vpdpbusd ymm2, ymm20, YMMWORD PTR [rsi+1152]
    {evex} vpdpbusd ymm3, ymm20, YMMWORD PTR [rsi+1664]
    {evex} vpdpbusd ymm4, ymm20, YMMWORD PTR [rsi+2176]
    {evex} vpdpbusd ymm5, ymm20, YMMWORD PTR [rsi+2688]
    {evex} vpdpbusd ymm6, ymm20, YMMWORD PTR [rsi+3200]
    {evex} vpdpbusd ymm7, ymm20, YMMWORD PTR [rsi+3712]
    {evex} vpdpbusd ymm0, ymm21, YMMWORD PTR [rsi+160]
    {evex} vpdpbusd ymm1, ymm21, YMMWORD PTR [rsi+672]
    {evex} vpdpbusd ymm2, ymm21, YMMWORD PTR [rsi+1184]
    {evex} vpdpbusd ymm3, ymm21, YMMWORD PTR [rsi+1696]
    {evex} vpdpbusd ymm4, ymm21, YMMWORD PTR [rsi+2208]
    {evex} vpdpbusd ymm5, ymm21, YMMWORD PTR [rsi+2720]
    {evex} vpdpbusd ymm6, ymm21, YMMWORD PTR [rsi+3232]
    {evex} vpdpbusd ymm7, ymm21, YMMWORD PTR [rsi+3744]
    {evex} vpdpbusd ymm0, ymm22, YMMWORD PTR [rsi+192]
    {evex} vpdpbusd ymm1, ymm22, YMMWORD PTR [rsi+704]
    {evex} vpdpbusd ymm2, ymm22, YMMWORD PTR [rsi+1216]
    {evex} vpdpbusd ymm3, ymm22, YMMWORD PTR [rsi+1728]
    {evex} vpdpbusd ymm4, ymm22, YMMWORD PTR [rsi+2240]
    {evex} vpdpbusd ymm5, ymm22, YMMWORD PTR [rsi+2752]
    {evex} vpdpbusd ymm6, ymm22, YMMWORD PTR [rsi+3264]
    {evex} vpdpbusd ymm7, ymm22, YMMWORD PTR [rsi+3776]
    {evex} vpdpbusd ymm0, ymm23, YMMWORD PTR [rsi+224]
    {evex} vpdpbusd ymm1, ymm23, YMMWORD PTR [rsi+736]
    {evex} vpdpbusd ymm2, ymm23, YMMWORD PTR [rsi+1248]
    {evex} vpdpbusd ymm3, ymm23, YMMWORD PTR [rsi+1760]
    {evex} vpdpbusd ymm4, ymm23, YMMWORD PTR [rsi+2272]
    {evex} vpdpbusd ymm5, ymm23, YMMWORD PTR [rsi+2784]
    {evex} vpdpbusd ymm6, ymm23, YMMWORD PTR [rsi+3296]
    {evex} vpdpbusd ymm7, ymm23, YMMWORD PTR [rsi+3808]
    {evex} vpdpbusd ymm0, ymm24, YMMWORD PTR [rsi+256]
    {evex} vpdpbusd ymm1, ymm24, YMMWORD PTR [rsi+768]
    {evex} vpdpbusd ymm2, ymm24, YMMWORD PTR [rsi+1280]
    {evex} vpdpbusd ymm3, ymm24, YMMWORD PTR [rsi+1792]
    {evex} vpdpbusd ymm4, ymm24, YMMWORD PTR [rsi+2304]
    {evex} vpdpbusd ymm5, ymm24, YMMWORD PTR [rsi+2816]
    {evex} vpdpbusd ymm6, ymm24, YMMWORD PTR [rsi+3328]
    {evex} vpdpbusd ymm7, ymm24, YMMWORD PTR [rsi+3840]
    {evex} vpdpbusd ymm0, ymm25, YMMWORD PTR [rsi+288]
    {evex} vpdpbusd ymm1, ymm25, YMMWORD PTR [rsi+800]
    {evex} vpdpbusd ymm2, ymm25, YMMWORD PTR [rsi+1312]
    {evex} vpdpbusd ymm3, ymm25, YMMWORD PTR [rsi+1824]
    {evex} vpdpbusd ymm4, ymm25, YMMWORD PTR [rsi+2336]
    {evex} vpdpbusd ymm5, ymm25, YMMWORD PTR [rsi+2848]
    {evex} vpdpbusd ymm6, ymm25, YMMWORD PTR [rsi+3360]
    {evex} vpdpbusd ymm7, ymm25, YMMWORD PTR [rsi+3872]
    {evex} vpdpbusd ymm0, ymm26, YMMWORD PTR [rsi+320]
    {evex} vpdpbusd ymm1, ymm26, YMMWORD PTR [rsi+832]
    {evex} vpdpbusd ymm2, ymm26, YMMWORD PTR [rsi+1344]
    {evex} vpdpbusd ymm3, ymm26, YMMWORD PTR [rsi+1856]
    {evex} vpdpbusd ymm4, ymm26, YMMWORD PTR [rsi+2368]
    {evex} vpdpbusd ymm5, ymm26, YMMWORD PTR [rsi+2880]
    {evex} vpdpbusd ymm6, ymm26, YMMWORD PTR [rsi+3392]
    {evex} vpdpbusd ymm7, ymm26, YMMWORD PTR [rsi+3904]
    {evex} vpdpbusd ymm0, ymm27, YMMWORD PTR [rsi+352]
    {evex} vpdpbusd ymm1, ymm27, YMMWORD PTR [rsi+864]
    {evex} vpdpbusd ymm2, ymm27, YMMWORD PTR [rsi+1376]
    {evex} vpdpbusd ymm3, ymm27, YMMWORD PTR [rsi+1888]
    {evex} vpdpbusd ymm4, ymm27, YMMWORD PTR [rsi+2400]
    {evex} vpdpbusd ymm5, ymm27, YMMWORD PTR [rsi+2912]
    {evex} vpdpbusd ymm6, ymm27, YMMWORD PTR [rsi+3424]
    {evex} vpdpbusd ymm7, ymm27, YMMWORD PTR [rsi+3936]
    {evex} vpdpbusd ymm0, ymm28, YMMWORD PTR [rsi+384]
    {evex} vpdpbusd ymm1, ymm28, YMMWORD PTR [rsi+896]
    {evex} vpdpbusd ymm2, ymm28, YMMWORD PTR [rsi+1408]
    {evex} vpdpbusd ymm3, ymm28, YMMWORD PTR [rsi+1920]
    {evex} vpdpbusd ymm4, ymm28, YMMWORD PTR [rsi+2432]
    {evex} vpdpbusd ymm5, ymm28, YMMWORD PTR [rsi+2944]
    {evex} vpdpbusd ymm6, ymm28, YMMWORD PTR [rsi+3456]
    {evex} vpdpbusd ymm7, ymm28, YMMWORD PTR [rsi+3968]
    {evex} vpdpbusd ymm0, ymm29, YMMWORD PTR [rsi+416]
    {evex} vpdpbusd ymm1, ymm29, YMMWORD PTR [rsi+928]
    {evex} vpdpbusd ymm2, ymm29, YMMWORD PTR [rsi+1440]
    {evex} vpdpbusd ymm3, ymm29, YMMWORD PTR [rsi+1952]
    {evex} vpdpbusd ymm4, ymm29, YMMWORD PTR [rsi+2464]
    {evex} vpdpbusd ymm5, ymm29, YMMWORD PTR [rsi+2976]
    {evex} vpdpbusd ymm6, ymm29, YMMWORD PTR [rsi+3488]
    {evex} vpdpbusd ymm7, ymm29, YMMWORD PTR [rsi+4000]
    {evex} vpdpbusd ymm0, ymm30, YMMWORD PTR [rsi+448]
    {evex} vpdpbusd ymm1, ymm30, YMMWORD PTR [rsi+960]
    {evex} vpdpbusd ymm2, ymm30, YMMWORD PTR [rsi+1472]
    {evex} vpdpbusd ymm3, ymm30, YMMWORD PTR [rsi+1984]
    {evex} vpdpbusd ymm4, ymm30, YMMWORD PTR [rsi+2496]
    {evex} vpdpbusd ymm5, ymm30, YMMWORD PTR [rsi+3008]
    {evex} vpdpbusd ymm6, ymm30, YMMWORD PTR [rsi+3520]
    {evex} vpdpbusd ymm7, ymm30, YMMWORD PTR [rsi+4032]
    {evex} vpdpbusd ymm0, ymm31, YMMWORD PTR [rsi+480]
    {evex} vpdpbusd ymm1, ymm31, YMMWORD PTR [rsi+992]
    {evex} vpdpbusd ymm2, ymm31, YMMWORD PTR [rsi+1504]
    {evex} vpdpbusd ymm3, ymm31, YMMWORD PTR [rsi+2016]
    {evex} vpdpbusd ymm4, ymm31, YMMWORD PTR [rsi+2528]
    {evex} vpdpbusd ymm5, ymm31, YMMWORD PTR [rsi+3040]
    {evex} vpdpbusd ymm6, ymm31, YMMWORD PTR [rsi+3552]
    {evex} vpdpbusd ymm7, ymm31, YMMWORD PTR [rsi+4064]
    vpmulld ymm9, ymm14, YMMWORD PTR [rdx+0]
    vpaddd ymm0, ymm0, ymm9
    vcvtdq2ps ymm0, ymm0
    vmulps ymm9, ymm15, YMMWORD PTR [rcx+0]
    vfmadd213ps ymm0, ymm9, YMMWORD PTR [r8+0]
    vmovups YMMWORD PTR [r9+0], ymm0
    vpmulld ymm9, ymm14, YMMWORD PTR [rdx+32]
    vpaddd ymm1, ymm1, ymm9
    vcvtdq2ps ymm1, ymm1
    vmulps ymm9, ymm15, YMMWORD PTR [rcx+32]
    vfmadd213ps ymm1, ymm9, YMMWORD PTR [r8+32]
    vmovups YMMWORD PTR [r9+32], ymm1
    vpmulld ymm9, ymm14, YMMWORD PTR [rdx+64]
    vpaddd ymm2, ymm2, ymm9
    vcvtdq2ps ymm2, ymm2
    vmulps ymm9, ymm15, YMMWORD PTR [rcx+64]
    vfmadd213ps ymm2, ymm9, YMMWORD PTR [r8+64]
    vmovups YMMWORD PTR [r9+64], ymm2
    vpmulld ymm9, ymm14, YMMWORD PTR [rdx+96]
    vpaddd ymm3, ymm3, ymm9
    vcvtdq2ps ymm3, ymm3
    vmulps ymm9, ymm15, YMMWORD PTR [rcx+96]
    vfmadd213ps ymm3, ymm9, YMMWORD PTR [r8+96]
    vmovups YMMWORD PTR [r9+96], ymm3
    vpmulld ymm9, ymm14, YMMWORD PTR [rdx+128]
    vpaddd ymm4, ymm4, ymm9
    vcvtdq2ps ymm4, ymm4
    vmulps ymm9, ymm15, YMMWORD PTR [rcx+128]
    vfmadd213ps ymm4, ymm9, YMMWORD PTR [r8+128]
    vmovups YMMWORD PTR [r9+128], ymm4
    vpmulld ymm9, ymm14, YMMWORD PTR [rdx+160]
    vpaddd ymm5, ymm5, ymm9
    vcvtdq2ps ymm5, ymm5
    vmulps ymm9, ymm15, YMMWORD PTR [rcx+160]
    vfmadd213ps ymm5, ymm9, YMMWORD PTR [r8+160]
    vmovups YMMWORD PTR [r9+160], ymm5
    vpmulld ymm9, ymm14, YMMWORD PTR [rdx+192]
    vpaddd ymm6, ymm6, ymm9
    vcvtdq2ps ymm6, ymm6
    vmulps ymm9, ymm15, YMMWORD PTR [rcx+192]
    vfmadd213ps ymm6, ymm9, YMMWORD PTR [r8+192]
    vmovups YMMWORD PTR [r9+192], ymm6
    vpmulld ymm9, ymm14, YMMWORD PTR [rdx+224]
    vpaddd ymm7, ymm7, ymm9
    vcvtdq2ps ymm7, ymm7
    vmulps ymm9, ymm15, YMMWORD PTR [rcx+224]
    vfmadd213ps ymm7, ymm9, YMMWORD PTR [r8+224]
    vmovups YMMWORD PTR [r9+224], ymm7
    add rsi, 4096
    add rdx, 256
    add rcx, 256
    add r8, 256
    add r9, 256
    dec r10d
    jnz .Ltile
    vzeroupper
    ret
    .cfi_endproc
.size dpdf_qaffine64_held256,.-dpdf_qaffine64_held256
.section .note.GNU-stack,"",@progbits
