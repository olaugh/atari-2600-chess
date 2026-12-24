; the console: picture, joystick, the rules around the search. Variables in the search's records, apart from those
; of ply 0 (which a move uses): they are rebuilt after every search
RESET: sei / cld / ldx #$FF / txs / inx / txa
rs1: sta 0,x / inx / bne rs1
 ldx #7
rs2: lda BACK,x / ora #$80 / sta bd,x / lda BACK,x / ora #$C0 / sta bd+56,x / lda #$88 / sta bd+8,x / lda #$C8 / sta bd+48,x / dex / bpl rs2
 lda #$87 / sta castle / lda #4 / sta ks / lda #60 / sta ks+1 / lda #12 / sta cur
 lda #$FF / sta sel / sta hl / sta hf / sta joy / sta fire
FRAME: lda #2 / sta VBLANK / sta WSYNC / sta VSYNC / sta WSYNC / sta WSYNC / lda #0 / sta WSYNC / sta VSYNC / lda #44 / sta TIM64T
 inc fr
 ldx hf / bmi mm0 / lda bd,x / bmi mm0 / and #7 / sta bd,x        ; the dot is on the board only while the picture is drawn
mm0: jsr INPUT
; the cursor's square and that of the last move (or the piece picked up), as the picture has them: rank as in bd, file from the left
 lda cur / and #$38 / sta crb / lda cur / eor hum / and #7 / ldy hum / beq fr1 / eor #7
fr1: asl / sta cc / asl / asl / adc #XCUR / ldx #2 / jsr SETX
 lda #$1E / sta hcol / lda sel / bpl fr2
; nothing picked up: the last move. An empty square with 8 (Black) or 16 (White) in it is drawn as a dot
 ldx hl / bmi mm2 / ldy #16 / lda #LASTW / sta hcol / lda bd,x / asl / bpl mm1 / ldy #8 / lda #LASTB / sta hcol
mm1: ldx hf / bmi mm2 / lda bd,x / bmi mm2 / sty tmp / ora tmp / sta bd,x
mm2: lda hl
fr2: tay / and #$38 / sta hrb / tya / bpl fr3 / lda #$FF / sta hrb
fr3: and #7 / ldy hum / beq fr4 / eor #7
fr4: sta hc
 lda #XP0 / ldx #0 / jsr SETX / lda #XP0+16 / ldx #1 / jsr SETX / lda #XBL / ldx #4 / jsr SETX / sta WSYNC / sta HMOVE
 lda #$32 / sta NUSIZ0 / lda #2 / sta NUSIZ1 / lda #$31 / sta CTRLPF / lda #1 / sta VDELP1
 lda #0 / sta HMP0 / sta HMP1 / sta VDELP0 / sta PF0 / sta PF1 / sta PF2 / sta GRP0 / sta GRP1 / sta GRP0 / sta ENAM0 / sta ENABL / sta eb
 lda #$C0 / sta HMM0 / lda #$80 / sta HMBL / lda #$98 / sta pf
 lda #LIGHT / sta COLUPF
 ldx #7 / lda #>GLY
fr5: ldy PTH,x / sta pt,y / dex / bpl fr5
 lda #56 / bit hum / bvc fr6 / lda #0
fr6: sta base
fr7: lda INTIM / bne fr7 / sta WSYNC / sta VBLANK
 ldx #14
fr8: sta WSYNC / dex / bne fr8 / lda #DARK / sta COLUBK
 ldx #4
fr9: sta WSYNC / dex / bne fr9
 bit hum / bvs fr10 / jmp GAPw
fr10: jmp GAPb
@KERNEL@
 bit hum / bvs kx / jmp GAPw
kx: jmp GAPb
; object x (0,1 sprites, 2 missile 0) to column a
SETX: sta WSYNC / sec
sx1: sbc #15 / bcs sx1 / eor #7 / asl / asl / asl / asl / sta HMP0,x / sta RESP0,x / rts

INPUT: lda SWCHB / lsr / bcs in1 / jmp RESET
in1: tay / lda msg / and #7 / cmp #3 / bcs in9 / tya / lsr / bcs in2 / ldx #3                 ; the player takes the other side: whose last move was whose, too
sw1: lda bd+16,x / eor bd+24,x / and #7 / sta tmp / eor bd+16,x / sta bd+16,x / lda tmp / eor bd+24,x / sta bd+24,x / dex / bpl sw1
 lda side / eor #$40 / sta hum
sw2: lda SWCHB / and #2 / beq sw2 / jmp THINK            ; once for each press
in2: lda side / cmp hum / beq in3 / jmp THINK
in3: lda SWCHA / and #$F0 / cmp joy / beq in5 / sta joy / tax / lda cur / bit hum / bvc in4 / eor #$3F
in4: sta tmp / txa / asl / bcs j1 / jsr JR
j1: asl / bcs j2 / jsr JL
j2: asl / bcs j3 / jsr JD
j3: asl / bcs j4 / jsr JU
j4: lda tmp / bit hum / bvc j5 / eor #$3F
j5: sta cur
in5: lda INPT4 / and #$80 / cmp fire / beq in9 / sta fire / cmp #0 / bne in9
 ldx cur / lda sel / bmi in6 / cmp cur / beq in7 / tay / lda bd,x / bpl in10 / eor side / and #$40 / beq in11   ; another piece of ours instead
in10: tya / sta bf / stx bt / ldx #$FF / txs / jmp G_VMOVE
in6: lda bd,x / bpl in9 / eor side / and #$40 / bne in9
in11: stx sel / lda msg / and #$BF / sta msg / rts
in7: lda #$FF / sta sel
in9: rts
JR: pha / lda tmp / and #7 / cmp #7 / beq jx / inc tmp
jx: pla / rts
JL: pha / lda tmp / and #7 / beq jx / dec tmp / pla / rts
JD: pha / lda tmp / sec / sbc #8 / bcc jx / sta tmp / pla / rts
JU: pha / lda tmp / clc / adc #8 / cmp #64 / bcs jx / sta tmp / pla / rts

; a move of the player: if its shape is right, make it and see whether it leaves the king in check
VRET: ldx #$FF / txs / ldx co+3 / inx / beq vrbook / inx / beq prv / bcs vr1 / jmp REFUSE
; a move of the book's (co+3 is 255): if the board allows it, it is played as if the search had found it
vrbook: bcs vrb1
vrb2: jmp START2
vrb1: ldx bf / lda bd,x / eor side / and #$40 / bne vrb2      ; a false match may name a piece of the opponent's
 lda bf / ldy #20 / jsr UPAK / lda bt / ldy #22 / jsr UPAK / jmp FIN
vr1: lda bf / sta FR / lda bt / sta TO
DOMOVE: lda #1 / sta mode
CHKROOT: lda #0 / sta ply / jmp G_ATT
ATTRET: lda #0 / ror / lsr / sta CAP / ldx co+3 / cpx #254 / beq prb0 / lda mode / beq START / lda #$C0 / sta ST / jmp G_MAKE
; only the book can give the machine a move that leaves its king in check (a false match): set up again, without the book (slot 31)
UIILL: ldx co+3 / cpx #254 / beq pnt / inx / inx / inx / beq pfound / lda side / cmp hum / beq REFUSE / inc bd+31 / jmp THINK
REFUSE: lda #$FF / sta sel / lda msg / ora #$40 / sta msg / jmp FRAME
UILEG: ldx #$FF / txs / ldy co+3 / cpy #254 / bne ul1 / dec co+3 / lda #2 / sta V / jmp G_UNMAKE
ul1: stx sel / lda FR / and #$3F / sta FR / sta hf / lda TO / and #$3F / sta TO / sta hl
 lda side / cmp hum / beq ourmove
; the player has moved: does that undo the move before? then our undoing ours would repeat the position
 ldy #24 / jsr UUNP / sta tmp / ldy #26 / jsr UUNP / cmp FR / bne nor / lda tmp / cmp TO / bne nor / lda CAP / and #$38 / bne nor
 ldy #18 / jsr UUNP / ldy #32 / jsr UPAK / ldy #16 / jsr UUNP / jmp nor1
nor: lda #0 / ldy #32 / jsr UPAK
nor1: ldy #34 / jsr UPAK / lda FR / ldy #24 / jsr UPAK / lda TO / ldy #26 / jsr UPAK / jmp PROBE
; the machine has moved
ourmove: lda CAP / and #$38 / beq om1 / lda #0 / sta FR / sta TO
om1: lda FR / ldy #16 / jsr UPAK / lda TO / ldy #18 / jsr UPAK / lda hl / sta cur
; after every move: has the other side one? Every pair of squares is tried like a move of the player's, until one is legal.
; co+3 = 254 meanwhile (253: found one), co = in check, co+1, co+2 the squares
PROBE: ldx #$FF / txs / lda #2 / sta VBLANK / lda #254 / sta co+3 / jmp CHKROOT
prb0: lda CAP / sta co / lda #0 / sta co+1 / sta co+2
prf: ldx co+1 / lda bd,x / bpl pnf / eor side / and #$40 / bne pnf
prt: lda co+1 / sta bf / lda co+2 / sta bt / jmp G_VMOVE
prv: bcc pnt / lda co+1 / sta FR / lda co+2 / sta TO / lda co / sta CAP / lda #$C0 / sta ST / jmp G_MAKE
pnt: ldx #$FF / txs / inc co+2 / lda co+2 / cmp #64 / bcc prt / lda #0 / sta co+2
pnf: inc co+1 / lda co+1 / cmp #64 / bcc prf
 lda #3 / ldx co / bne pmsg / lda #4 / bne pmsg
pfound: ldx #$FF / txs / lda co / beq pmsg / lda #1
pmsg: sta msg / jmp FRAME

; ready the search: phase, king zones, files of passed pawns and for rooks, value of a draw
THINK: ldx #$FF / txs / inx / stx co+3 / lda fr / sta co / lda #2 / sta VBLANK / lda #0 / sta COLUBK / sta COLUPF / sta GRP0 / sta GRP1
SETUP: lda #0 / sta passm / sta passm+1 / sta rookm / sta rookm+1 / sta setw / sta setb / sta tph
 ldx #7
st1: lda #$FF / sta wmax,x / sta bmax,x / lda #8 / sta wmin,x / sta bmin,x / dex / bpl st1
 ldx #63
st2: lda bd,x / bpl st5 / lsr / lsr / lsr / and #7 / tay / lda INC,y / clc / adc tph / sta tph
 cpy #3 / beq st4 / cpy #1 / bne st5
 txa / and #7 / tay / txa / lsr / lsr / lsr / sta trk / lda bd,x / asl / bmi st3
 lda trk / sta wmin,y / lda wmax,y / bpl st5 / lda trk / sta wmax,y / bpl st5       ; squares come from the top
st3: lda trk / sta bmin,y / lda bmax,y / bpl st5 / lda trk / sta bmax,y / bpl st5
st4: lda bd,x / asl / bmi st4b / inc setw / bne st5
st4b: inc setb
st5: dex / bpl st2
 ldy #0 / ldx tph / cpx #21 / bcs st6 / iny / cpx #15 / bcs st6 / iny / cpx #9 / bcs st6 / iny / cpx #4 / bcs st6 / iny
st6: sty phase
 lda ks / jsr ZONE / sta trk / lda ks+1 / jsr ZONE / sta tph
 ldx setw / lda trk / asl / clc / adc trk / adc tph / jsr SIX / sta setw
 ldx setb / lda tph / asl / clc / adc tph / adc trk / jsr SIX / sta setb
; files
 ldx #7
st7: lda wmax,x / bpl st8 / lda BITS,x / ora rookm / sta rookm / bne st9
st8: jsr WOK / bcs st9 / lda BITS,x / ora passm / sta passm
st9: lda bmin,x / cmp #8 / bne st10 / lda BITS,x / ora rookm+1 / sta rookm+1 / bne st11
st10: jsr BOK / bcs st11 / lda BITS,x / ora passm+1 / sta passm+1
st11: dex / bpl st7
 jmp G_SUM
; carry clear if no black pawn on files x-1..x+1 is above rank wmax[x]
WOK: sta trk / ldy bmax,x / jsr WC / bcs wk9 / cpx #0 / beq wk1 / ldy bmax-1,x / jsr WC / bcs wk9
wk1: cpx #7 / beq wk8 / ldy bmax+1,x
WC: tya / bmi wk8 / cmp trk / beq wk8 / bcs wk9
wk8: clc
wk9: rts
; the same for black: no white pawn below rank bmin[x]
BOK: sta trk / lda wmin,x / cmp trk / bcc bk9 / cpx #0 / beq bk1 / lda wmin-1,x / cmp trk / bcc bk9
bk1: cpx #7 / beq bk8 / lda wmin+1,x / cmp trk / bcc bk9
bk8: clc / rts
bk9: sec / rts
ZONE: and #7 / cmp #3 / bcc zn0 / cmp #5 / bcs zn2 / lda #1 / rts
zn0: lda #0 / rts
zn2: lda #2 / rts
; six times a, bit 7 set when x > 1 (two bishops)
SIX: sta six / asl / clc / adc six / asl / cpx #2 / bcc sxx / ora #$80
sxx: rts
SUMRET: lda #0 / sec / sbc slo / sta tph / lda #0 / sbc shi / cmp #$80 / ror / ror tph / tay / beq dr1 / iny / bne dr3
 lda tph / cmp #136 / bcs dr2
dr3: lda #8 / cpy #0 / bmi dr4 / cpy #$01 / bne dr5
dr5: lda shi / bmi dr6 / lda #8 / bne dr4
dr6: lda #248 / bne dr4
dr1: lda tph / cmp #121 / bcc dr2 / lda #248 / bne dr4
dr2: lda tph / eor #$80
dr4: ldy #28 / jsr UPK8
SETDONE: lda #0 / sta slo / sta shi / sta mode / jmp CHKROOT
; the opening book first. Its key, four bytes: for every square from h8 down, then eight times 0, the oldest byte goes
; and a mix of it comes in. co (a count of frames: chance), co+1, co+2 the move found, co+3 = 255 are safe from all that is called
START: lda bd+31 / and #7 / beq kb9 / dec bd+31 / jmp START2
kb9: lda #$FF / sta co+3 / ldx #0 / stx co+1 / stx co+2 / stx hk+1 / stx hk+2 / stx hk+3 / lda side / sta hk / ldx #63
kb1: lda bd,x / bmi kb2
kb0: lda #0
kb2: and #$78 / clc / adc hk / asl / adc #0 / eor hk+1 / ldy hk+1 / sty hk / ldy hk+2 / sty hk+1 / ldy hk+3 / sty hk+2 / sta hk+3
 dex / bpl kb1 / cpx #$F7 / bne kb0
 lda hk+2 / sec
kb3: cmp #26 / bcc kb4 / sbc #26 / bcs kb3
kb4: cmp #13 / bcc kb5 / sbc #13 / jmp G_BK1
kb5: jmp G_BK0
; no book move: think
START2: lda #LIMIT / bit SWCHB / bvc sth1 / lda #LIMITA
sth1: sta ticks / lda #$90 / sta COLUBK / lda #0 / sta VBLANK / lda #255 / sta TIM1024T / jmp G_GO
; the search is over: slot 20 has its move, or slot 16 that of the iteration before
FIN: ldx #0 / stx msg / stx co+3 / dex / txs / stx sel / stx hl / stx joy / stx fire / lda side / eor #$40 / sta hum / lda #0 / sta fr / lda bd+31 / and #$F8 / sta bd+31
 ldy #20 / jsr UUNP / sta FR / ldy #22 / jsr UUNP / sta TO / cmp FR / bne fn1
 ldy #16 / jsr UUNP / sta FR / ldy #18 / jsr UUNP / sta TO / cmp FR / bne fn1
 lda #30 / sta cur
over: lda side / sta hum / jmp FRAME          ; mate or stalemate: nothing to play
fn1: jmp DOMOVE
UPAK: sta tmp+0 / lda bd+1,y / eor tmp / and #$F8 / eor tmp / sta bd+1,y / lda tmp / lsr / lsr / lsr / sta tmp / lda bd,y / eor tmp / and #$F8 / eor tmp / sta bd,y / rts
UPK8: pha / lsr / lsr / jsr UPAK / pla / and #3 / sta tmp / lda bd+2,y / and #$F8 / ora tmp / sta bd+2,y / rts
UUNP: lda bd,y / and #7 / asl / asl / asl / sta t2 / lda bd+1,y / and #7 / ora t2 / rts
BACK: .byte $20,$10,$18,$28,$30,$18,$10,$20
INC: .byte 0,0,1,1,2,4,0
BITS: .byte 1,2,4,8,16,32,64,128
PTH: .byte 1,3,5,7,9,11,13,15
