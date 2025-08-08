## Ex:)

```
asm[00]> ADD R1,R2,R3
[*] ASM: ADD R1,R2,R3 -> 0x3231
asm[01]> SUB R4,R1,R2
[*] ASM: SUB R4,R1,R2 -> 0x4124
asm[02]> MUL R5,R1,R4
[*] ASM: MUL R5,R1,R4 -> 0x5145
asm[03]> ADD R6,R4,R5
[*] ASM: ADD R6,R4,R5 -> 0x3456
asm[04]> RUN
[Cycle 0 @ PC: 0]
Regs: R0=0 R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0 
[*] IF: PC=0, I=0x3231
[Cycle 1 @ PC: 1]
Regs: R0=0 R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0 
[*] ID: OP=3, RS=2(0), RT=3(0)
[*] IF: PC=1, I=0x4124
[Cycle 2 @ PC: 2]
Regs: R0=0 R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0 
[*] EX: ALU=0
[*] ID: OP=4, RS=1(0), RT=2(0)
[*] IF: PC=2, I=0x5145
[Cycle 3 @ PC: 3]
Regs: R0=0 R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0 
[*] Fwd: EX/MEM -> EX (RS=1)
[*] EX: ALU=0
[*] ID: OP=5, RS=1(0), RT=4(0)
[*] IF: PC=3, I=0x3456
[Cycle 4 @ PC: 4]
Regs: R0=0 R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0 
[*] WB: R1=0
[*] Fwd: EX/MEM -> EX (RT=4)
[*] EX: ALU=0
[*] ID: OP=3, RS=4(0), RT=5(0)
[Cycle 5 @ PC: 4]
Regs: R0=0 R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0 
[*] WB: R4=0
[*] Fwd: EX/MEM -> EX (RT=5)
[*] EX: ALU=0
[Cycle 6 @ PC: 4]
Regs: R0=0 R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0 
[*] WB: R5=0
[Cycle 7 @ PC: 4]
Regs: R0=0 R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0 
[*] WB: R6=0
[Cycle 8 @ PC: 4]
Regs: R0=0 R1=0 R2=0 R3=0 R4=0 R5=0 R6=0 R7=0
```
