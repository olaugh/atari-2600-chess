; what follows a move: is it legal, does it check? kq = the king asked about, by = the colour of the attackers
LEGAL: lda #0 / sta rs / ldx ply / lda side / sta by / ldy ks+1 / bit side / bvc lg1 / ldy ks
lg1: sty kq / lda CAP,x / and #$40 / bne lgf / lda TO,x / and #$C0 / cmp #$80 / beq lgf / lda TO,x / and #$3F / cmp kq / beq lgf
 lda FR,x / and #$3F / tay / lda X88,y / ldy kq / sec / sbc X88,y / tay / lda DIR,y / cmp #8 / bcs CHECK / tax / jsr RAY / bcc CHECK
illeg: lda #0 / sta V / jmp G_UNMAKE
lgf: jsr ATT / bcs illeg / bcc CHECK
CHKONLY: lda #1 / sta rs
CHECK: ldx ply / lda side / eor #$40 / sta by / ldy ks / bit side / bvc ch1 / ldy ks+1
ch1: sty kq / lda #0 / sta chk / lda TO,x / bmi chf / and #$3F / sta dr / tay / lda X88,y / ldy kq / sec / sbc X88,y / tay / lda DIR,y / cmp #8 / bcc ch2 / cmp #$FF / beq ch3
 ldy dr / lda bd,y / and #$38 / cmp #$10 / beq chy / bne ch3
ch2: tax / ldy dr / lda bd,y / and #$38 / cmp #$28 / beq ch5 / cpx #4 / bcs ch6 / cmp #$18 / beq ch5 / cmp #8 / bne ch3
ch5: jsr RAY / bcs chy / bcc ch3
ch6: cmp #$20 / beq ch5
ch3: ldx ply / lda FR,x / and #$3F / tay / lda X88,y / ldy kq / sec / sbc X88,y / tay / lda DIR,y / cmp #8 / bcs chn / tax / jsr RAY / bcc chn
chy: lda #$40 / sta chk
chn: ldx ply / lda rs / bne ch4 / jmp G_SCORE
ch4: jmp G_REDESC
chf: jsr ATT / bcs chy / bcc chn
ROOTCHK: lda side / eor #$40 / sta by / ldy ks / bit side / bvc rc1 / ldy ks+1
rc1: sty kq / jsr ATT / jmp G_ATTRET
; direction from kq to square a: 0-7 a line, 8-15 a knight's jump, 255 none
DIRK: tay / lda X88,y / ldy kq / sec / sbc X88,y / tay / lda DIR,y / rts
; is kq attacked along direction x?
RAY: stx dr / lda PL,x / sta ptr / lda PH,x / sta ptr+1 / ldy kq
ry1: lda (ptr),y / bmi ryn / tay / lda bd,y / bpl ry1
 eor by / cmp #$C0 / bcs ryn / and #$38 / cmp #$28 / beq ryy / cmp #$18 / beq ryb / cmp #$20 / beq ryr / cmp #$10 / beq ryn
 tax / tya / ldy kq / cmp (ptr),y / bne ryn / cpx #$30 / beq ryy
 lda dr / cmp #4 / bcs ryn / bit by / bvs ry2 / lsr / rts
ry2: lsr / bcs ryn
ryy: sec / rts
ryb: lda dr / cmp #4 / bcc ryy
ryn: clc / rts
ryr: lda dr / cmp #4 / rts
ATT: ldx #7
at1: jsr RAY / bcs at9 / ldx dr / dex / bpl at1 / ldx #8
at2: lda PL,x / sta ptr / lda PH,x / sta ptr+1 / ldy kq / lda (ptr),y / bmi at3 / tay / lda bd,y / eor by / and #$F8 / cmp #$90 / beq at8
at3: inx / cpx #16 / bne at2 / clc / rts
at8: sec
at9: rts

; the quiet move after bf,bt, from h8 down (bf = 64: the first; what lies there, side, has bit 7 clear); bf = 255 when there is none
QUIET: ldx bf / lda bd,x / bpl qnp / and #$38 / cmp #8 / beq qpres / cmp #$30 / bne qr1
 lda bt / sec / sbc bf / cmp #2 / bne qr0 / jmp qlong
qr0: cmp #$FE / beq qnp
qr1: ldy bt / lda X88,y / ldy bf / sec / sbc X88,y / tay / lda DIR,y / sta dc
 lda bd,x / and #$38 / cmp #$18 / bcc qdn / cmp #$30 / beq qdn
 ldx dc / lda PL,x / sta ptr / lda PH,x / sta ptr+1 / ldy bt / jmp qstep
qdn: inc dc
qdir: ldx bf / lda bd,x / lsr / lsr / lsr / and #7 / tay / lda dc / cmp DEN,y / bcs qend
 tax / lda PL,x / sta ptr / lda PH,x / sta ptr+1 / ldy bf
qstep: lda (ptr),y / bmi qdn / tay / lda bd,y / bmi qdn / bpl qgo
qend: cpy #6 / beq qshort
qnx: ldx bf
qnp: dex / bmi qnone / lda bd,x / bpl qnp / eor side / cmp #$C0 / bcs qnp
 stx bf / and #$38 / cmp #8 / beq qpawn / lsr / lsr / lsr / tay / lda DST,y / sta dc / jmp qdir
qnone: lda #$FF / sta bf / jmp G_QGOT
qpawn: txa / jsr qfwd / tay / lda bd,y / bmi qnx / cpy #56 / bcs qnx / cpy #8 / bcc qnx
qgo: sty bt / ldx ply / lda CAP,x / and #$40 / bne qck
qok: jmp G_QGOT
; in check: only the king moves, or a man that steps onto a line from the king
qck: ldy ks / bit side / bvc qk1 / ldy ks+1
qk1: sty kq / cpy bf / beq qok / lda bt / jsr DIRK / cmp #8 / bcc qok / jmp QUIET
qfwd: bit side / bvs qf1 / clc / adc #8 / rts
qf1: sec / sbc #8 / rts
qpres: txa / jsr qfwd / cmp bt / bne qnx / bit side / bvs qp1 / cpx #16 / bcs qnx / bcc qp2
qp1: cpx #48 / bcc qnx
qp2: jsr qfwd / tay / lda bd,y / bmi qnx / bpl qgo
qshort: lda castle / beq qnx / bit side / bvs qs1 / and #1 / bpl qs2
qs1: and #4
qs2: beq qlong / ldy bf / lda bd+1,y / ora bd+2,y / bmi qlong / lda #1 / jmp CASTT
qlong: lda castle / beq qnx / bit side / bvs ql1 / and #2 / bpl ql2
ql1: and #$80
ql2: beq qnx2 / ldy bf / lda bd-1,y / ora bd-2,y / ora bd-3,y / bmi qnx2 / lda #255
; the king on bf, and the square dc from it, must not be attacked
CASTT: sta dc / lda side / eor #$40 / sta by / lda bf / sta kq / jsr ATT / bcs ct1 / lda bf / clc / adc dc / sta kq / jsr ATT / bcs ct1
 lda kq / clc / adc dc / tay / jmp qgo
ct1: lda dc / bpl qlong
qnx2: jmp qnx

; could bf-bt be played as a quiet move? carry = yes
KILLOK: ldx bf / lda bd,x / bpl kno / eor side / cmp #$C0 / bcs kno / ldy bt / lda bd,y / bmi kno
 lda bd,x / lsr / lsr / lsr / and #7 / tay / cpy #1 / beq kpawn
 sty dc / ldy bt / lda X88,y / ldy bf / sec / sbc X88,y / tay / lda DIR,y / bmi kno / ldy dc / cmp DST,y / bcc kno / cmp DEN,y / bcs kno
 cpy #2 / beq kyes / tax / lda PL,x / sta ptr / lda PH,x / sta ptr+1 / cpy #6 / beq kking / ldy bf
kk1: lda (ptr),y / tay / cpy bt / beq kyes / lda bd,y / bpl kk1
kno: clc / jmp G_KRET
kking: ldy bf / lda (ptr),y / cmp bt / bne kno
kyes: sec / jmp G_KRET
kpawn: txa / jsr qfwd / cmp bt / beq kp1 / tay / lda bd,y / bmi kno / tya / jsr qfwd / cmp bt / bne kno
 bit side / bvs kp2 / cpx #16 / bcs kno / bcc kyes
kp2: cpx #48 / bcs kyes / bcc kno
kp1: cmp #56 / bcs kno / cmp #8 / bcs kyes / bcc kno

; has bf-bt the shape of a legal move of the side to move? (the king's safety is seen to later) carry = yes
VMOVE: ldx bt / lda bd,x / bpl vm1 / eor side / cmp #$C0 / bcc vno
vm1: ldx bf / lda bd,x / lsr / lsr / lsr / and #7 / sta dc / tay / cpy #1 / beq vpawn / cpy #6 / bne vm2
 lda bt / sec / sbc bf / cmp #2 / beq vcs / cmp #$FE / beq vcl
vm2: ldy bt / lda X88,y / ldy bf / sec / sbc X88,y / tay / lda DIR,y / bmi vno / ldy dc / cmp DST,y / bcc vno / cmp DEN,y / bcs vno
 tax / lda PL,x / sta ptr / lda PH,x / sta ptr+1 / ldy bf
vm3: lda (ptr),y / tay / cpy bt / beq vyes / lda dc / cmp #3 / bcc vno / cmp #6 / beq vno / lda bd,y / bpl vm3
vno: clc / jmp G_VRET
vyes: sec / jmp G_VRET
vpawn: txa / jsr qfwd / tax / cmp bt / bne vp1
vp0: ldy bt / lda bd,y / bmi vno / bpl vyes
vp1: eor bt / and #$38 / bne vp3 / txa / sec / sbc bt / cmp #1 / beq vp2 / cmp #$FF / bne vno
vp2: ldy bt / lda bd,y / bmi vyes                  ; an empty square: en passant?
 ldx #24 / lda side / cmp hum / bne vp5 / ldx #16          ; the last move of the other side: the machine's is kept in 16-19
vp5: lda bd,x / and #7 / asl / asl / asl / sta dr / lda bd+1,x / and #7 / ora dr / sta dr / lda bd+2,x / and #7 / asl / asl / asl / sta kq / lda bd+3,x / and #7 / ora kq / tay
 eor dr / cmp #16 / bne vno / lda bd,y / and #$38 / cmp #8 / bne vno / tya / clc / adc dr / lsr / cmp bt / beq vyes / bne vno
vp3: lda bd,x / bmi vno / txa / jsr qfwd / cmp bt / bne vno / ldx bf / bit side / bvs vp4 / cpx #16 / bcc vp0 / bcs vno
vp4: cpx #48 / bcs vp0 / bcc vno
vcs: ldx #1 / lda castle / bit side / bvs vc1 / and #1 / bpl vc2
vc1: and #4
vc2: beq vno / ldy bf / lda bd+1,y / ora bd+2,y / bmi vno / bpl vc5
vcl: ldx #$FF / lda castle / bit side / bvs vc3 / and #2 / bpl vc4
vc3: and #$80
vc4: beq vno / ldy bf / lda bd-1,y / ora bd-2,y / ora bd-3,y / bmi vno
vc5: stx dc / lda side / eor #$40 / sta by / lda bf / sta kq / jsr ATT / bcs vnj / lda bf / clc / adc dc / sta kq / jsr ATT / bcs vnj / jmp vyes
vnj: jmp vno
