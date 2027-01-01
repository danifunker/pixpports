.code16gcc
.globl _start
_start: cld
    movw %cs,realseg
    movw %cs,%ax; movw %ax,%ds; movw %ax,%es; movw %ax,%ss
    movl $0xfff0,%esp
    movl $__bss_start,%edi; movl $_end,%ecx; subl %edi,%ecx; xorl %eax,%eax; rep stosb
    calll main_
    movw $0x4c00,%ax
    int $0x21

# u32 pmode(u32 *work, u32 rounds): into protected mode with flat 32-bit segments and paging (the first 4 MB
# mapped one to one, tables at 0x60000), ROUNDS of work on 256 dwords there, and back to real mode
.globl pmode
pmode:
    pushl %ebp; pushl %ebx; pushl %esi; pushl %edi
    movl 20(%esp),%esi; movl 24(%esp),%ecx
    xorl %eax,%eax; movw %cs,%ax; shll $4,%eax; movl %eax,%ebx
    addl %eax,%esi
    leal gdt(%ebx),%edx; movl %edx,gdtr+2
    movl %ebx,%edx; movw %dx,gdt+16+2; shrl $16,%edx; movb %dl,gdt+16+4     # selector 10: 32-bit code at this segment
    movl %ebx,%edx; movw %dx,gdt+24+2; shrl $16,%edx; movb %dl,gdt+24+4     # 18: 16-bit code, 20: 16-bit data here
    movl %ebx,%edx; movw %dx,gdt+32+2; shrl $16,%edx; movb %dl,gdt+32+4
    pushw %es; movw $0x6000,%ax; movw %ax,%es                               # the tables
    xorl %edi,%edi; movl $0x61007,%eax; stosl; xorl %eax,%eax; pushl %ecx; movl $1023,%ecx; rep stosl
    movl $7,%eax; movl $1024,%ecx; 1: stosl; addl $4096,%eax; loopl 1b; popl %ecx; popw %es
    movl %esp,%ebp
    cli; lgdtl gdtr; movl $0x60000,%eax; movl %eax,%cr3
    movl %cr0,%eax; orl $0x80000001,%eax; movl %eax,%cr0
    .byte 0x66,0xea; .long pm32; .word 0x10
back16:
    movw $0x20,%ax; movw %ax,%ds; movw %ax,%es; movw %ax,%ss
    movl %cr0,%eax; andl $0x7ffffffe,%eax; movl %eax,%cr0
    .byte 0xea; .word real; realseg: .word 0
real:
    movw %cs,%ax; movw %ax,%ds; movw %ax,%es; movw %ax,%ss; movl %ebp,%esp
    sti; movl %edx,%eax
    popl %edi; popl %esi; popl %ebx; popl %ebp; retl
.code32
pm32:
    movw $0x08,%ax; movw %ax,%ds; movw %ax,%es; movw %ax,%ss; leal (%ebx,%ebp),%esp
    movw %cs:0x2c,%ax                                                       # (any load through cs)
    xorl %edx,%edx; movl $0x12345678,%edi
2:  movl %ecx,%eax; andl $255,%eax
    movl (%esi,%eax,4),%ebx
    addl %ebx,%edx; adcl $0x1f3,%edx; roll $7,%edx
    pushl %edx; call 3f; popl %ebx
    subl %ebx,%edi; sbbl $0,%edx
    movw %di,2(%esi,%eax,4); xorb %dl,1(%esi,%eax,4)
    imull $0x343fd,%edi,%edi; addl $0x269ec3,%edi
    testl $0x40,%edi; jz 4f; notl %edx; 4: cmpl %edi,%edx; setb %al; movzbl %al,%eax; leal 5(%edx,%eax,8),%edx
    decl %ecx; jnz 2b
    addl %edi,%edx
    .byte 0xea; .long back16; .word 0x18
3:  shrl $3,4(%esp); xorl %edi,4(%esp); ret
.code16gcc
.balign 8
gdt: .quad 0, 0x00cf92000000ffff, 0x00409a000000ffff, 0x00009a000000ffff, 0x000092000000ffff
gdtr: .word 39; .long 0
