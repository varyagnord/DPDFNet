/* K64. packed0 contains the two N8 tiles interleaved per four-K group.
 * Same readonly argument and FP32 output contract. AVX512F + AVX512VNNI. */
.intel_syntax noprefix
.text
.p2align 5
.globl dpdf_qaffine4pair64_packed512
.hidden dpdf_qaffine4pair64_packed512
.type dpdf_qaffine4pair64_packed512,@function
dpdf_qaffine4pair64_packed512:
    .cfi_startproc
    mov rcx, QWORD PTR [rdi+0]
    mov rsi, QWORD PTR [rdi+8]
    vpxord zmm0, zmm0, zmm0
    vpxord zmm1, zmm1, zmm1
    vpxord zmm2, zmm2, zmm2
    vpxord zmm3, zmm3, zmm3
    vpxord zmm4, zmm4, zmm4
    vpxord zmm5, zmm5, zmm5
    vpxord zmm6, zmm6, zmm6
    vpxord zmm7, zmm7, zmm7
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+0]
    vpbroadcastd zmm12, DWORD PTR [rcx+0]
    vpbroadcastd zmm13, DWORD PTR [rcx+64]
    vpbroadcastd zmm14, DWORD PTR [rcx+128]
    vpbroadcastd zmm15, DWORD PTR [rcx+192]
    vpdpbusd zmm0, zmm12, zmm9
    vpdpbusd zmm1, zmm13, zmm9
    vpdpbusd zmm2, zmm14, zmm9
    vpdpbusd zmm3, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+64]
    vpbroadcastd zmm12, DWORD PTR [rcx+4]
    vpbroadcastd zmm13, DWORD PTR [rcx+68]
    vpbroadcastd zmm14, DWORD PTR [rcx+132]
    vpbroadcastd zmm15, DWORD PTR [rcx+196]
    vpdpbusd zmm4, zmm12, zmm9
    vpdpbusd zmm5, zmm13, zmm9
    vpdpbusd zmm6, zmm14, zmm9
    vpdpbusd zmm7, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+128]
    vpbroadcastd zmm12, DWORD PTR [rcx+8]
    vpbroadcastd zmm13, DWORD PTR [rcx+72]
    vpbroadcastd zmm14, DWORD PTR [rcx+136]
    vpbroadcastd zmm15, DWORD PTR [rcx+200]
    vpdpbusd zmm0, zmm12, zmm9
    vpdpbusd zmm1, zmm13, zmm9
    vpdpbusd zmm2, zmm14, zmm9
    vpdpbusd zmm3, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+192]
    vpbroadcastd zmm12, DWORD PTR [rcx+12]
    vpbroadcastd zmm13, DWORD PTR [rcx+76]
    vpbroadcastd zmm14, DWORD PTR [rcx+140]
    vpbroadcastd zmm15, DWORD PTR [rcx+204]
    vpdpbusd zmm4, zmm12, zmm9
    vpdpbusd zmm5, zmm13, zmm9
    vpdpbusd zmm6, zmm14, zmm9
    vpdpbusd zmm7, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+256]
    vpbroadcastd zmm12, DWORD PTR [rcx+16]
    vpbroadcastd zmm13, DWORD PTR [rcx+80]
    vpbroadcastd zmm14, DWORD PTR [rcx+144]
    vpbroadcastd zmm15, DWORD PTR [rcx+208]
    vpdpbusd zmm0, zmm12, zmm9
    vpdpbusd zmm1, zmm13, zmm9
    vpdpbusd zmm2, zmm14, zmm9
    vpdpbusd zmm3, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+320]
    vpbroadcastd zmm12, DWORD PTR [rcx+20]
    vpbroadcastd zmm13, DWORD PTR [rcx+84]
    vpbroadcastd zmm14, DWORD PTR [rcx+148]
    vpbroadcastd zmm15, DWORD PTR [rcx+212]
    vpdpbusd zmm4, zmm12, zmm9
    vpdpbusd zmm5, zmm13, zmm9
    vpdpbusd zmm6, zmm14, zmm9
    vpdpbusd zmm7, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+384]
    vpbroadcastd zmm12, DWORD PTR [rcx+24]
    vpbroadcastd zmm13, DWORD PTR [rcx+88]
    vpbroadcastd zmm14, DWORD PTR [rcx+152]
    vpbroadcastd zmm15, DWORD PTR [rcx+216]
    vpdpbusd zmm0, zmm12, zmm9
    vpdpbusd zmm1, zmm13, zmm9
    vpdpbusd zmm2, zmm14, zmm9
    vpdpbusd zmm3, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+448]
    vpbroadcastd zmm12, DWORD PTR [rcx+28]
    vpbroadcastd zmm13, DWORD PTR [rcx+92]
    vpbroadcastd zmm14, DWORD PTR [rcx+156]
    vpbroadcastd zmm15, DWORD PTR [rcx+220]
    vpdpbusd zmm4, zmm12, zmm9
    vpdpbusd zmm5, zmm13, zmm9
    vpdpbusd zmm6, zmm14, zmm9
    vpdpbusd zmm7, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+512]
    vpbroadcastd zmm12, DWORD PTR [rcx+32]
    vpbroadcastd zmm13, DWORD PTR [rcx+96]
    vpbroadcastd zmm14, DWORD PTR [rcx+160]
    vpbroadcastd zmm15, DWORD PTR [rcx+224]
    vpdpbusd zmm0, zmm12, zmm9
    vpdpbusd zmm1, zmm13, zmm9
    vpdpbusd zmm2, zmm14, zmm9
    vpdpbusd zmm3, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+576]
    vpbroadcastd zmm12, DWORD PTR [rcx+36]
    vpbroadcastd zmm13, DWORD PTR [rcx+100]
    vpbroadcastd zmm14, DWORD PTR [rcx+164]
    vpbroadcastd zmm15, DWORD PTR [rcx+228]
    vpdpbusd zmm4, zmm12, zmm9
    vpdpbusd zmm5, zmm13, zmm9
    vpdpbusd zmm6, zmm14, zmm9
    vpdpbusd zmm7, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+640]
    vpbroadcastd zmm12, DWORD PTR [rcx+40]
    vpbroadcastd zmm13, DWORD PTR [rcx+104]
    vpbroadcastd zmm14, DWORD PTR [rcx+168]
    vpbroadcastd zmm15, DWORD PTR [rcx+232]
    vpdpbusd zmm0, zmm12, zmm9
    vpdpbusd zmm1, zmm13, zmm9
    vpdpbusd zmm2, zmm14, zmm9
    vpdpbusd zmm3, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+704]
    vpbroadcastd zmm12, DWORD PTR [rcx+44]
    vpbroadcastd zmm13, DWORD PTR [rcx+108]
    vpbroadcastd zmm14, DWORD PTR [rcx+172]
    vpbroadcastd zmm15, DWORD PTR [rcx+236]
    vpdpbusd zmm4, zmm12, zmm9
    vpdpbusd zmm5, zmm13, zmm9
    vpdpbusd zmm6, zmm14, zmm9
    vpdpbusd zmm7, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+768]
    vpbroadcastd zmm12, DWORD PTR [rcx+48]
    vpbroadcastd zmm13, DWORD PTR [rcx+112]
    vpbroadcastd zmm14, DWORD PTR [rcx+176]
    vpbroadcastd zmm15, DWORD PTR [rcx+240]
    vpdpbusd zmm0, zmm12, zmm9
    vpdpbusd zmm1, zmm13, zmm9
    vpdpbusd zmm2, zmm14, zmm9
    vpdpbusd zmm3, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+832]
    vpbroadcastd zmm12, DWORD PTR [rcx+52]
    vpbroadcastd zmm13, DWORD PTR [rcx+116]
    vpbroadcastd zmm14, DWORD PTR [rcx+180]
    vpbroadcastd zmm15, DWORD PTR [rcx+244]
    vpdpbusd zmm4, zmm12, zmm9
    vpdpbusd zmm5, zmm13, zmm9
    vpdpbusd zmm6, zmm14, zmm9
    vpdpbusd zmm7, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+896]
    vpbroadcastd zmm12, DWORD PTR [rcx+56]
    vpbroadcastd zmm13, DWORD PTR [rcx+120]
    vpbroadcastd zmm14, DWORD PTR [rcx+184]
    vpbroadcastd zmm15, DWORD PTR [rcx+248]
    vpdpbusd zmm0, zmm12, zmm9
    vpdpbusd zmm1, zmm13, zmm9
    vpdpbusd zmm2, zmm14, zmm9
    vpdpbusd zmm3, zmm15, zmm9
    vmovdqu64 zmm9, ZMMWORD PTR [rsi+960]
    vpbroadcastd zmm12, DWORD PTR [rcx+60]
    vpbroadcastd zmm13, DWORD PTR [rcx+124]
    vpbroadcastd zmm14, DWORD PTR [rcx+188]
    vpbroadcastd zmm15, DWORD PTR [rcx+252]
    vpdpbusd zmm4, zmm12, zmm9
    vpdpbusd zmm5, zmm13, zmm9
    vpdpbusd zmm6, zmm14, zmm9
    vpdpbusd zmm7, zmm15, zmm9
    vpaddd zmm0, zmm0, zmm4
    vpaddd zmm1, zmm1, zmm5
    vpaddd zmm2, zmm2, zmm6
    vpaddd zmm3, zmm3, zmm7
    vextracti64x4 ymm4, zmm0, 1
    vextracti64x4 ymm5, zmm1, 1
    vextracti64x4 ymm6, zmm2, 1
    vextracti64x4 ymm7, zmm3, 1
    mov rax, QWORD PTR [rdi+24]
    vmovdqu ymm8, YMMWORD PTR [rax]
    mov rax, QWORD PTR [rdi+32]
    vmovdqu ymm9, YMMWORD PTR [rax]
    mov rax, QWORD PTR [rdi+40]
    vmovdqu ymm10, YMMWORD PTR [rax]
    mov rax, QWORD PTR [rdi+48]
    vmovdqu ymm11, YMMWORD PTR [rax]
    mov rcx, QWORD PTR [rdi+56]
    mov rdx, QWORD PTR [rdi+64]
    mov r8, QWORD PTR [rdi+72]
    mov r9, QWORD PTR [rdi+80]
    mov r10, QWORD PTR [rdi+88]
    mov eax, DWORD PTR [rdi+112]
    neg eax
    vmovd xmm12, eax
    vpbroadcastd ymm12, xmm12
    vbroadcastss ymm14, DWORD PTR [rdi+96]
    vpmulld ymm13, ymm8, ymm12
    vpaddd ymm0, ymm0, ymm13
    vcvtdq2ps ymm0, ymm0
    vmulps ymm15, ymm14, ymm10
    vfmadd213ps ymm0, ymm15, YMMWORD PTR [rcx]
    vmovups YMMWORD PTR [r8], ymm0
    vpmulld ymm13, ymm9, ymm12
    vpaddd ymm4, ymm4, ymm13
    vcvtdq2ps ymm4, ymm4
    vmulps ymm15, ymm14, ymm11
    vfmadd213ps ymm4, ymm15, YMMWORD PTR [rdx]
    vmovups YMMWORD PTR [r9], ymm4
    add r8, r10
    add r9, r10
    mov eax, DWORD PTR [rdi+116]
    neg eax
    vmovd xmm12, eax
    vpbroadcastd ymm12, xmm12
    vbroadcastss ymm14, DWORD PTR [rdi+100]
    vpmulld ymm13, ymm8, ymm12
    vpaddd ymm1, ymm1, ymm13
    vcvtdq2ps ymm1, ymm1
    vmulps ymm15, ymm14, ymm10
    vfmadd213ps ymm1, ymm15, YMMWORD PTR [rcx]
    vmovups YMMWORD PTR [r8], ymm1
    vpmulld ymm13, ymm9, ymm12
    vpaddd ymm5, ymm5, ymm13
    vcvtdq2ps ymm5, ymm5
    vmulps ymm15, ymm14, ymm11
    vfmadd213ps ymm5, ymm15, YMMWORD PTR [rdx]
    vmovups YMMWORD PTR [r9], ymm5
    add r8, r10
    add r9, r10
    mov eax, DWORD PTR [rdi+120]
    neg eax
    vmovd xmm12, eax
    vpbroadcastd ymm12, xmm12
    vbroadcastss ymm14, DWORD PTR [rdi+104]
    vpmulld ymm13, ymm8, ymm12
    vpaddd ymm2, ymm2, ymm13
    vcvtdq2ps ymm2, ymm2
    vmulps ymm15, ymm14, ymm10
    vfmadd213ps ymm2, ymm15, YMMWORD PTR [rcx]
    vmovups YMMWORD PTR [r8], ymm2
    vpmulld ymm13, ymm9, ymm12
    vpaddd ymm6, ymm6, ymm13
    vcvtdq2ps ymm6, ymm6
    vmulps ymm15, ymm14, ymm11
    vfmadd213ps ymm6, ymm15, YMMWORD PTR [rdx]
    vmovups YMMWORD PTR [r9], ymm6
    add r8, r10
    add r9, r10
    mov eax, DWORD PTR [rdi+124]
    neg eax
    vmovd xmm12, eax
    vpbroadcastd ymm12, xmm12
    vbroadcastss ymm14, DWORD PTR [rdi+108]
    vpmulld ymm13, ymm8, ymm12
    vpaddd ymm3, ymm3, ymm13
    vcvtdq2ps ymm3, ymm3
    vmulps ymm15, ymm14, ymm10
    vfmadd213ps ymm3, ymm15, YMMWORD PTR [rcx]
    vmovups YMMWORD PTR [r8], ymm3
    vpmulld ymm13, ymm9, ymm12
    vpaddd ymm7, ymm7, ymm13
    vcvtdq2ps ymm7, ymm7
    vmulps ymm15, ymm14, ymm11
    vfmadd213ps ymm7, ymm15, YMMWORD PTR [rdx]
    vmovups YMMWORD PTR [r9], ymm7
    vzeroupper
    ret
    .cfi_endproc
.size dpdf_qaffine4pair64_packed512,.-dpdf_qaffine4pair64_packed512
.section .note.GNU-stack,"",@progbits
