; xadd.asm: _InterlockedExchangeAdd for ARMv8.0. Microsoft C does not make it inline there (it would with the
; atomic instructions of 8.1, which the processors of the Raspberry Pi 3 and 4 have not) and the SDK has not got it.
        AREA    |.text|, CODE, READONLY, ALIGN=3
        EXPORT  _InterlockedExchangeAdd
_InterlockedExchangeAdd PROC
        mov     x9, x0
again   ldaxr   w0, [x9]
        add     w10, w0, w1
        stlxr   w11, w10, [x9]
        cbnz    w11, again
        dmb     ish
        ret
        ENDP
        END
