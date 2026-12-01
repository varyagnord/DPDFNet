.intel_syntax noprefix
.text
.p2align 5
.globl dpdf_qaffine256_stripe_evex
.hidden dpdf_qaffine256_stripe_evex
.type dpdf_qaffine256_stripe_evex,@function
dpdf_qaffine256_stripe_evex:
.cfi_startproc
    vbroadcastss zmm15, xmm0
    mov eax, DWORD PTR [rsp+8]
    neg eax
    vpbroadcastd zmm14, eax
    mov r10d, DWORD PTR [rsp+16]
.p2align 5
.Ltile:
    vpxord zmm0, zmm0, zmm0
    vpxord zmm1, zmm1, zmm1
    vpxord zmm2, zmm2, zmm2
    vpxord zmm3, zmm3, zmm3
    vpxord zmm4, zmm4, zmm4
    vpxord zmm5, zmm5, zmm5
    vpxord zmm6, zmm6, zmm6
    vpxord zmm7, zmm7, zmm7
    xor r11d, r11d
.p2align 5
.Lgroup:
    vpbroadcastd zmm9, DWORD PTR [rdi+r11+0]
    vpdpbusd zmm0, zmm9, ZMMWORD PTR [rsi+0]
    vpdpbusd zmm1, zmm9, ZMMWORD PTR [rsi+64]
    vpdpbusd zmm2, zmm9, ZMMWORD PTR [rsi+128]
    vpdpbusd zmm3, zmm9, ZMMWORD PTR [rsi+192]
    vpbroadcastd zmm9, DWORD PTR [rdi+r11+4]
    vpdpbusd zmm4, zmm9, ZMMWORD PTR [rsi+256]
    vpdpbusd zmm5, zmm9, ZMMWORD PTR [rsi+320]
    vpdpbusd zmm6, zmm9, ZMMWORD PTR [rsi+384]
    vpdpbusd zmm7, zmm9, ZMMWORD PTR [rsi+448]
    add rsi, 512
    add r11d, 8
    cmp r11d, 256
    jb .Lgroup
    vpaddd zmm0, zmm0, zmm4
    vpmulld zmm9, zmm14, ZMMWORD PTR [rdx+0]
    vpaddd zmm0, zmm0, zmm9
    vcvtdq2ps zmm0, zmm0
    vmulps zmm9, zmm15, ZMMWORD PTR [rcx+0]
    vfmadd213ps zmm0, zmm9, ZMMWORD PTR [r8+0]
    vmovups ZMMWORD PTR [r9+0], zmm0
    vpaddd zmm1, zmm1, zmm5
    vpmulld zmm9, zmm14, ZMMWORD PTR [rdx+64]
    vpaddd zmm1, zmm1, zmm9
    vcvtdq2ps zmm1, zmm1
    vmulps zmm9, zmm15, ZMMWORD PTR [rcx+64]
    vfmadd213ps zmm1, zmm9, ZMMWORD PTR [r8+64]
    vmovups ZMMWORD PTR [r9+64], zmm1
    vpaddd zmm2, zmm2, zmm6
    vpmulld zmm9, zmm14, ZMMWORD PTR [rdx+128]
    vpaddd zmm2, zmm2, zmm9
    vcvtdq2ps zmm2, zmm2
    vmulps zmm9, zmm15, ZMMWORD PTR [rcx+128]
    vfmadd213ps zmm2, zmm9, ZMMWORD PTR [r8+128]
    vmovups ZMMWORD PTR [r9+128], zmm2
    vpaddd zmm3, zmm3, zmm7
    vpmulld zmm9, zmm14, ZMMWORD PTR [rdx+192]
    vpaddd zmm3, zmm3, zmm9
    vcvtdq2ps zmm3, zmm3
    vmulps zmm9, zmm15, ZMMWORD PTR [rcx+192]
    vfmadd213ps zmm3, zmm9, ZMMWORD PTR [r8+192]
    vmovups ZMMWORD PTR [r9+192], zmm3
    add rdx, 256
    add rcx, 256
    add r8, 256
    add r9, 256
    dec r10d
    jne .Ltile
    vzeroupper
    ret
.cfi_endproc
.size dpdf_qaffine256_stripe_evex,.-dpdf_qaffine256_stripe_evex
.section .note.GNU-stack,"",@progbits
