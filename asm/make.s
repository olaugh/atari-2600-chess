; the board part of a move; the score part is in the table banks

MAKE: ldx ply / ldy TO,x / lda bd,y / and #$38 / sta cp
 lda CAP,x / and #$40 / ora castle / ora cp / sta CAP,x
 lda FR,x / and #$3F / tay / lda bd,y / and #$F8 / sta pc
 lda bd,y / and #7 / sta bd,y
 lda castle / beq mk0 / and CMT,y / ldy TO,x / and CMT,y / sta castle
mk0: ldy TO,x / lda bd,y / and #7 / ora pc / sta bd,y
 lda pc / and #$38 / cmp #8 / beq mkp / cmp #$30 / beq mkk
mksc: lda side / eor #$40 / sta side / jmp LEGAL       ; first is it legal, then the score
mkk: jsr KIDX / lda TO,x / sta ks,y / sec / sbc FR,x / cmp #2 / beq mkc / cmp #$FE / bne mksc
mkc: lda TO,x / ora #$C0 / sta TO,x / jsr RKSQ / ldy sq1 / lda bd,y / and #7 / sta bd,y / ldy sq2 / lda bd,y / and #7 / ora #$A0 / ora side / sta bd,y / jmp mksc
mkp: lda FR,x / eor TO,x / cmp #16 / beq mkd / and #7 / beq mkq / lda cp / bne mkq
 lda TO,x / eor #8 / tay / lda bd,y / and #7 / sta bd,y / lda TO,x / ora #$80 / bne mks
mkd: lda FR,x / ora #$40 / sta FR,x / bne mksc
mkq: ldy TO,x / cpy #56 / bcs mkq1 / cpy #8 / bcs mksc
mkq1: lda bd,y / and #$C7 / ora #$28 / sta bd,y / tya / ora #$40
mks: sta TO,x / jmp mksc
KIDX: ldy #0 / bit pc / bvc ki1 / iny
ki1: rts
RKSQ: lda TO,x / and #$3F / tay / and #4 / beq rk1 / iny / sty sq1 / dey / dey / sty sq2 / rts
rk1: dey / dey / sty sq1 / iny / iny / iny / sty sq2 / rts
UNMAKE: ldx ply / lda side / eor #$40 / sta side
 lda CAP,x / and #$87 / sta castle / lda CAP,x / and #$38 / sta cp
 lda TO,x / and #$3F / tay / lda bd,y / and #$F8 / sta pc
 lda TO,x / and #$C0 / cmp #$40 / bne um1 / lda #$88 / ora side / sta pc
um1: lda bd,y / and #7 / ldy cp / beq um2 / ora cp / ora #$C0 / eor side
um2: pha / lda TO,x / and #$3F / tay / pla / sta bd,y
 lda FR,x / and #$3F / tay / lda bd,y / and #7 / ora pc / sta bd,y
 lda TO,x / bpl um3 / cmp #$C0 / bcs um4
 eor #$88 / tay / lda bd,y / and #7 / ora #$C8 / eor side / sta bd,y / bne um3
um4: jsr RKSQ / ldy sq2 / lda bd,y / and #7 / sta bd,y / ldy sq1 / lda bd,y / and #7 / ora #$A0 / ora side / sta bd,y
um3: lda pc / and #$38 / cmp #$30 / bne um5 / jsr KIDX / lda FR,x / and #$3F / sta ks,y
um5: jmp G_AFTER
