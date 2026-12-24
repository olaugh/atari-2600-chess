; the search: x = ply almost everywhere. Values are 128 + units, so they compare unsigned and negate as 0 - v.
; V: 0 illegal, 1 stopped, 2 "there is a legal quiet move", else a value
; ST: depth 0-2, moves counted 3-4 (up to 3), null window 5, stage 6-7 (captures, killer or old best, quiets, futile quiets)
GO: lda #0 / ldy #16 / jsr PAK0 / lda #1
ITER: sta ST / lda #3 / sta AL / ldx #0 / stx ply / txa / ldy #20 / jsr PAK0
 ldy #16 / jsr UNPK / sta FR / iny / iny / jsr UNPK / sta TO / cmp FR / bne it1 / jmp CSTART
it1: lda ST / ora #$40 / sta ST / jmp G_MAKE
; both squares of the slot = a (0)
PAK0: pha / jsr PAK / pla / iny / iny
; 6 bits into the low bits of squares y, y+1
PAK: sta e0 / lda bd+1,y / eor e0 / and #$F8 / eor e0 / sta bd+1,y / lda e0 / lsr / lsr / lsr / sta e0 / lda bd,y / eor e0 / and #$F8 / eor e0 / sta bd,y / rts
UNPK: lda bd,y / and #7 / asl / asl / asl / sta e0 / lda bd+1,y / and #7 / ora e0 / rts
; is the move of ply x the one in slot y?
MVCMP: jsr UNPK / cmp FR,x / bne mc1 / iny / iny / jsr UNPK / cmp TO,x
mc1: rts
PUTMV: lda FR,x / jsr PAK / iny / iny / lda TO,x / jmp PAK
; 8 bits from squares y..y+2
UNP8: jsr UNPK / asl / asl / sta e0 / lda bd+2,y / and #3 / ora e0 / rts

; static value for the side to move, 8..248
EVAL: ldy phase / bit side / bvs ev1
 clc / lda slo / adc TEMPO,y / sta e0 / lda shi / adc #0 / jmp ev2
ev1: sec / lda TEMPO,y / sbc slo / sta e0 / lda #0 / sbc shi
ev2: cmp #$80 / ror / ror e0 / tay / beq evp / iny / beq evn / bpl evh
 lda #8 / rts
evn: lda e0 / cmp #136 / bcs evx / lda #8 / rts
evp: lda e0 / cmp #121 / bcc evx
evh: lda #248 / rts
evx: eor #$80 / rts

REDQ: cpx #0 / beq rqn / lda ST,x / and #7 / cmp #3 / bcc rqn2 / lda ST,x / and #$18 / cmp #$18 / bne rqn / lda CAP,x / and #$40 / bne rqn / sec / rts
rqn: clc
rqn2: rts
; the move of ply x is legal and on the board
DESCEND: ldx ply / cpx #5 / bcs dfull0
 lda ST,x / and #$18 / cmp #$18 / beq ds1 / lda ST,x / clc / adc #8 / sta ST,x
ds1: lda ST,x / and #$C0 / beq dfull / cmp #$C0 / beq dfut / lda ST,x / and #$18 / cmp #8 / beq dfull
 lda ST,x / ora #$20 / sta ST,x / and #7 / sta nd / dec nd / jsr REDQ / bcc ds2 / dec nd
ds2: lda AL,x / eor #$FF / jmp DOWN
dfut: cpx #0 / bne dfu1 / jmp G_UILEG         ; a move made for the console
dfu1: lda #2 / sta V / jmp G_UNMAKE
REDESC:
dfull: lda ST,x / and #$DF / sta ST,x / and #7 / beq dfull0 / sec / sbc #1
dfull0b: sta nd / lda #3 / cpx #0 / beq DOWN / lda AL-1,x
DOWN: sta AL+1,x / inx / stx ply / cpx #1 / bne ENTER
 dex / ldy #32 / jsr MVCMP / beq REPHIT / ldx #1 / jmp ENTER
REPHIT: ldx #1 / jmp qdraw            ; it would bring back an old position: a draw
dfull0: lda #0 / jmp dfull0b

ENTER: lda INTIM / cmp #16 / bcs en1 / lda #255 / sta TIM1024T
; five times a second: slot 31 counts to eight, for the colour of the screen; at full depth (A) the clock counts only the eights
 lda bd+31 / and #7 / bne tk2 / lda bd+31 / ora #7 / sta bd+31 / bne tk3
tk2: dec bd+31 / bit SWCHB / bvs tk4
tk3: dec ticks / bne tk4 / lda #1 / sta V / jmp RETURN
tk4: lda bd+31 / and #7 / cmp #4 / bcc tk5 / eor #7
tk5: asl / ora #$90 / sta COLUBK
en1: cpx #8 / beq enq / lda chk / sta CAP,x / cpx #5 / bcs enq
 lda nd / bne en2 / lda chk / beq en2 / lda #1
en2: sta ST,x / sta nd / cmp #0 / bne enfull
; stand pat: the plain score, unless it is close enough to the window for the sweep to matter
enq: jsr EVAL / sta ev / sta e1 / clc / adc #XL / cmp AL,x / bcc eq2 / lda #0 / sec / sbc AL-1,x / sta be / lda ev / sec / sbc #XL / cmp be / beq eq1 / bcs eq2
eq1: jmp G_M0
MOBR: ldx ply / cpx #8 / bne mo0 / lda AL+6 / sta AL+8             ; the sweep's total was there; two plies up alpha is the same
mo0: ldy #0 / lda half / bpl mo1 / dey
mo1: sty nd / clc / adc slo / sta slo / tya / adc shi / sta shi / jsr EVAL / sta e1 / lda slo / sec / sbc half / sta slo / lda shi / sbc nd / sta shi
eq2: lda #0 / sec / sbc AL-1,x / cmp e1 / beq cut / bcc cut
 lda e1 / cmp AL,x / bcc en3 / sta AL,x
en3: cpx #8 / beq RETAL / lda #$FF / sta lk / jmp CQ0        ; the score is saved when the first capture turns up
RETAL: lda AL,x
cut: sta V / jmp RETURN
; the score of ply x, 12 bits, into squares 32 + 4 x
SAVE: txa / asl / asl / tay
 lda slo / eor bd+32,y / and #7 / eor bd+32,y / sta bd+32,y
 lda slo / lsr / lsr / lsr / tax / eor bd+33,y / and #7 / eor bd+33,y / sta bd+33,y
 lda shi / lsr / sta e1 / txa / and #$18 / bcc sv1 / ora #$20
sv1: lsr / lsr / lsr / eor bd+34,y / and #7 / eor bd+34,y / sta bd+34,y
 lda e1 / eor bd+35,y / and #7 / eor bd+35,y / sta bd+35,y / ldx ply / rts
efs: jsr SAVE / jmp CSTART
enfull: lda chk / bne efs / lda nd / cmp #3 / bcs efs / jsr EVAL / sta ev / ldy nd / lda #0 / sec / sbc AL-1,x / sta be / clc / adc RFPT,y / bcs efs / cmp ev / beq ef1 / bcs efs
ef1: lda be / jmp cut
CSTART: lda #$FF / sta lk
cs1: lda #$C8 / sta thr / jmp SCAN
; quiescence: the cheapest victim that could still lift alpha
CQ0: lda AL,x / sec / sbc ev / bcs cq0 / lda #0
cq0: sta e0 / ldy phase / lda P8,y / tay / ldx #$C8
cq1: lda PVD,y / cmp e0 / beq cq2 / bcs cq3
cq2: iny / txa / clc / adc #8 / tax / cpx #$F0 / bne cq1
cq3: stx thr / ldx ply
SCAN: lda #0 / sta bk / bit side / bvs sc1 / jmp G_C0
sc1: jmp G_D0

; after the move in FR,TO: the next capture
CAPNEXT: cpx #0 / beq cn0 / lda FR,x / bpl CAPNONE / and #$3F / sta FR,x        ; bit 7: the last scan saw another
cn0: ldy TO,x / lda bd,y / and #$38 / bne cn1 / tya / eor FR,x / and #7 / beq cnp / lda #8 / bne cn1
cnp: lda #$30
cn1: sta lk / ldy FR,x / lda bd,y / lsr / lsr / lsr / and #7 / eor #7 / ora lk / sta lk
 cpx #5 / bcs cnq / lda ST,x / and #7 / bne cs1
cnq: jsr EVAL / sta ev / jmp CQ0

CAPGOT: ldx ply / lda bk / beq CAPNONE / lda bt / sta TO,x / lda bf / sta FR,x
 cpx #0 / bne cg2 / and #$3F / sta FR / ldy #16 / jsr MVCMP / beq CAPNEXT / bne cmk
cg2: cpx #5 / bcs cgq / lda ST,x / and #7 / bne cmk
cgq: lda lk / cmp #$FF / bne cgs / jsr SAVE
cgs: ldy bk / lda SEET,y / beq cmk
 ldy bt / bit side / bvs cgb / cpy #56 / bcs cmk / tya / and #7 / beq cg3 / lda bd+7,y / jsr EPAWN / beq CAPNEXT
cg3: tya / and #7 / cmp #7 / beq cmk / lda bd+9,y / jsr EPAWN / beq CAPNEXT / bne cmk
cgb: cpy #8 / bcc cmk / tya / and #7 / beq cg4 / lda bd-9,y / jsr EPAWN / beq CAPNEXT
cg4: tya / and #7 / cmp #7 / beq cmk / lda bd-7,y / jsr EPAWN / beq CAPNEXT
cmk: jmp G_MAKE
EPAWN: eor side / and #$F8 / cmp #$C8 / rts
CAPNONE: cpx #5 / bcs cret / lda ST,x / and #7 / bne QSTART
cret: jmp RETAL

QSTART: cpx #0 / beq QALL / lda CAP,x / and #$40 / bne QKILL / lda ST,x / and #7 / cmp #3 / bcs QKILL
 jsr EVAL / sta e0 / lda ST,x / and #7 / tay / lda e0 / clc / adc FUTT,y / bcs QKILL / cmp AL,x / beq qfut / bcs QKILL
qfut: lda ST,x / and #$18 / bne cret / lda ST,x / ora #$C0 / sta ST,x / bne QGO
QKILL: lda ST,x / ora #$40 / sta ST,x / cpx #4 / beq QALL / jsr KSLOT
KTRY: sty be / jsr UNPK / sta bf / iny / iny / jsr UNPK / sta bt / jmp G_KILLOK
KSLOT: txa / asl / asl / sec / sbc #4 / tay / rts
KRET: ldx ply / bcs QPUT / cpx #1 / bne QALL / lda be / bne QALL
QKIL2: ldy #12 / bne KTRY              ; ply 1 has a second killer, in slot 12
QALL: lda ST,x / and #$3F / ora #$80 / sta ST,x
QGO: lda #64 / sta bf / jmp G_QUIET
QPUT: lda bf / sta FR,x / lda bt / sta TO,x / jmp G_MAKE
QNEXT: lda FR,x / sta bf / lda TO,x / sta bt / jmp G_QUIET
QGOT: ldx ply / lda bf / bmi QEND / sta FR,x / lda bt / sta TO,x / lda ST,x / cmp #$C0 / bcs cmk
 ldy #16 / cpx #0 / beq qg1 / cpx #4 / beq qg2 / jsr KSLOT
qg1: jsr MVCMP / beq QNEXT / cpx #1 / bne qg2 / ldy #12 / jsr MVCMP / beq QNEXT
qg2: jmp G_MAKE
QEND: lda ST,x / and #$18 / bne cret
 lda CAP,x / and #$40 / beq qdraw / txa / clc / adc #3 / bne qclip
qdraw: ldy #28 / jsr UNP8 / bit side / bvc qclip / eor #$FF / clc / adc #1
qclip: cmp AL,x / bcs qc1 / lda AL,x
qc1: sta V / cpx #0 / beq RETURN / lda #0 / sec / sbc AL-1,x / cmp V / bcs RETURN / sta V

RETURN: ldx ply / bne rt1 / jmp ITDONE
rt1: dex / stx ply / lda V / cmp #1 / beq rtu / eor #$FF / clc / adc #1 / sta V
 cpx #5 / bcs rtu / lda ST,x / and #$20 / beq rtu / lda AL,x / cmp V / bcs rtu
 jsr REDQ / bcs rtr / cpx #0 / beq rtr / lda #0 / sec / sbc AL-1,x / clc / sbc AL,x / beq rtu
rtr: jmp G_CHK
rtu: jmp G_UNMAKE

AFTER: ldx ply / lda FR,x / and #$BF / sta FR,x / lda TO,x / and #$3F / sta TO,x
 lda V / cmp #1 / beq RETURN / cpx #5 / bcs af2 / lda ST,x / cmp #$C0 / bcs NEXTR
af2: lda AL,x / cmp V / bcs NEXTR
 cpx #0 / beq af3 / lda #0 / sec / sbc AL-1,x / cmp V / beq afc / bcc afc
af3: lda V / sta AL,x / cpx #0 / bne NEXTR / ldy #20 / jsr PUTMV / jmp NEXTR
afc: sta V / cpx #4 / bcs afr / lda ST,x / and #$C0 / beq afr / cpx #1 / bne afk / ldy #0 / jsr MVCMP / beq afr / ldy #3
afl: lda bd,y / eor bd+12,y / and #7 / eor bd+12,y / sta bd+12,y / dey / bpl afl
afk: jsr KSLOT / jsr PUTMV
afr: jmp RETURN
; the node goes on: the score as it was before the move
NEXTR: txa / beq nx0 / asl / asl / tay
 lda bd+34,y / lsr / lsr / and #1 / sta shi / lda bd+35,y / and #7 / asl / ora shi / cmp #8 / bcc nx1 / ora #$F0
nx1: sta shi / lda bd+34,y / and #3 / asl / asl / asl / sta e0 / lda bd+33,y / and #7 / ora e0 / asl / asl / asl / sta e0 / lda bd+32,y / and #7 / ora e0 / sta slo / jmp NEXT
nx0: sta slo / sta shi
NEXT: cpx #5 / bcs ncap / lda ST,x / and #$C0 / beq ncap / cmp #$40 / bne nq / cpx #0 / beq npv / cpx #1 / bne nqa / ldy #0 / jsr MVCMP / beq QKIL2
nqa: jmp QALL
nq: cmp #$C0 / bne nq1 / cpx #0 / beq nqu / lda V / cmp #2 / bne nq1 / jmp RETAL
nq1: jmp QNEXT
nqu: jmp G_UIILL
ncap: jmp CAPNEXT
npv: lda ST / and #$3F / sta ST / jmp CSTART

; an iteration is over: slot 20 holds its best move, slot 16 that of the one before
ITDONE: ldy #20 / jsr UNPK / sta FR / iny / iny / jsr UNPK / sta TO / cmp FR / beq itf      ; nothing found
 ldx #0 / ldy #16 / jsr PUTMV
 lda V / cmp #1 / beq itf / lda ST / and #7 / cmp #6 / bcs itf / lda AL / cmp #239 / bcs itf
 bit SWCHB / bvs its                 ; left difficulty switch at A: all six passes, whatever the time
 lda #LIMIT-SOFTT
SOFTB: cmp ticks / bcs itf
its: lda ST / and #7 / clc / adc #1 / jmp ITER
itf: jmp G_FIN
