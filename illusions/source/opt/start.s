.text
.global start
start:
    SP.H = 0x0080; SP.L = 0xFF00;      /* a stack inside the sim's memory */
    FP = SP;
    R0 = SYSCFG; BITSET (R0, 1); SYSCFG = R0;   /* CCEN: the cycle counter runs */
    CSYNC;
    call _main;
    R1 = R0;
    P0 = 1;                            /* exit */
    R0 = 0;
    EXCPT 0;
1:  jump 1b;
.global _cycles_now
_cycles_now:
    R0 = CYCLES;
    rts;
.global _out_int
_out_int:                              /* print R0 with the sim's DBG pseudo-insn */
    DBG R0;
    rts;
