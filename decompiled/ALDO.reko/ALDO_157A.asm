;;; Segment 157A (157A:0000)
157A:0000 00 00                                           ..              

;; entry: 157A:0002
entry proc
	mov	ax,810h
	mov	ds,ax
	mov	al,es:[0080h]
	cmp	al,0h
	jz	0021h

l157A_000F:
	mov	al,es:[0082h]
	cmp	al,37h
	ja	0021h

l157A_0017:
	cmp	al,31h
	jc	0021h

l157A_001B:
	and	al,0Fh
	mov	cs:[1287h],al

l157A_0021:
	mov	ax,0A000h
	mov	es,ax
	pusha
	call	0079h

l157A_002A:
	call	018Eh
	call	04C9h
	call	0E88h
	test	byte ptr [002Dh],1h
	jz	002Ah

l157A_003A:
	cmp	word ptr [0016h],0h
	jz	0052h

l157A_0041:
	mov	ax,5196h
	mov	si,ax
	call	12F0h
	mov	cx,[0016h]

l157A_004D:
	call	13F0h
	loop	004Dh

l157A_0052:
	push	ds
	mov	al,9h
	lds	dx,[0033h]
	mov	ah,25h
	int	21h
	pop	ds
	cmp	word ptr [0016h],0h
	jz	006Bh

l157A_0065:
	mov	al,8h
	mov	ah,0Ch
	int	21h

l157A_006B:
	mov	ah,0h
	mov	al,[001Eh]
	int	10h
	popa
	xor	al,al
	mov	ah,4Ch
	int	21h

;; init: 157A:0079
;;   Called from:
;;     157A:0027 (in entry)
init proc
	pusha
	mov	ax,0F00h
	int	10h
	mov	[001Eh],al
	mov	ax,10h
	int	10h
	mov	byte ptr [002Dh],0h
	mov	byte ptr [002Eh],0FFh
	mov	bx,1339h
	mov	ax,cs:[bx]
	mov	[001Ch],ax
	mov	ax,3EBh
	mov	cs:[bx],ax
	push	bx
	mov	ax,54A0h
	mov	si,ax
	call	12F0h
	mov	ax,8AA0h
	mov	si,ax
	call	12F0h
	mov	ax,0C420h
	mov	si,ax
	call	12F0h
	mov	ax,0CA1Fh
	mov	si,ax
	call	12F0h
	mov	ax,0CC2Dh
	mov	si,ax
	call	12F0h
	pop	bx
	mov	ax,[001Ch]
	mov	cs:[bx],ax
	mov	ah,8h
	int	21h
	mov	ax,10h
	int	10h
	mov	dx,3720h
	mov	ah,9h
	int	21h
	mov	dx,3724h
	mov	ah,9h
	int	21h
	mov	dx,374Dh
	mov	ah,9h
	int	21h
	mov	dx,3751h
	mov	ah,9h
	int	21h
	mov	dx,3797h
	mov	ah,9h
	int	21h
	mov	dx,37DCh
	mov	ah,9h
	int	21h
	mov	dx,381Ch
	mov	ah,9h
	int	21h
	mov	dx,3820h
	mov	ah,9h
	int	21h
	mov	dx,385Eh
	mov	ah,9h
	int	21h
	mov	dx,389Dh
	mov	ah,9h
	int	21h
	mov	dx,38DBh
	mov	ah,9h
	int	21h
	mov	dx,391Eh
	mov	ah,9h
	int	21h
	mov	dx,3922h
	mov	ah,9h
	int	21h
	mov	dx,3966h
	mov	ah,9h
	int	21h
	mov	dx,39A7h
	mov	ah,9h
	int	21h
	mov	dx,39E5h
	mov	ah,9h
	int	21h
	mov	dx,3A10h
	mov	ah,9h
	int	21h
	mov	dx,3A2Ah
	mov	ah,9h
	int	21h
	mov	dx,3A6Ch
	mov	ah,9h
	int	21h
	mov	ah,8h
	int	21h
	mov	ax,10h
	int	10h
	call	0F46h
	mov	byte ptr [0001h],96h
	push	es
	mov	al,9h
	mov	ah,35h
	int	21h
	mov	[0033h],bx
	mov	ax,es
	mov	[0035h],ax
	pop	es
	push	ds
	mov	al,9h
	lds	dx,[002Fh]
	mov	ah,25h
	int	21h
	pop	ds
	popa
	ret

;; fn157A_018E: 157A:018E
;;   Called from:
;;     157A:002A (in entry)
fn157A_018E proc
	pusha
	mov	al,[0001h]
	sub	al,[0002h]
	das
	mov	[0001h],al
	mov	[0000h],al
	mov	byte ptr [001Fh],0h
	mov	byte ptr [002Ch],0h
	mov	byte ptr [0028h],2h
	mov	word ptr [03A6h],0h
	mov	ax,10h
	int	10h
	call	0F46h
	mov	al,[002Eh]
	inc	al
	cmp	al,[3A70h]
	jnz	01E1h

l157A_01C5:
	xor	al,al
	inc	byte ptr [003Bh]
	mov	bl,[003Bh]
	cmp	bl,1h
	jnz	01D4h

l157A_01D4:
	mov	byte ptr [0039h],0h
	mov	byte ptr [003Ah],7h
	call	0F46h

l157A_01E1:
	mov	[002Eh],al
	lea	bx,[3A71h]
	shl	al,1h
	xor	ah,ah
	add	bx,ax
	mov	ax,[bx]
	push	ax
	pop	si
	lodsb
	mov	cl,al
	mov	ch,0h

l157A_01F7:
	push	cx
	lodsb
	mov	cl,al
	xor	ch,ch
	lodsw
	mov	dx,ax
	lodsw
	mov	bx,ax
	push	si
	lea	si,[2D61h]

l157A_0208:
	push	cx
	call	1302h
	add	bx,28h
	pop	cx
	loop	0208h

l157A_0212:
	pop	si
	pop	cx
	loop	01F7h

l157A_0216:
	lodsb
	mov	cl,al
	mov	ch,0h
	mov	[0086h],al
	mov	ax,0h
	mov	di,ax

l157A_0223:
	push	cx
	lodsb
	mov	cl,al
	xor	ch,ch
	lodsw
	mov	dx,ax
	mov	[di+87h],ax
	inc	di
	inc	di
	push	cx
	imul	cx,cx,0Ch
	inc	cx
	inc	cx
	inc	cx
	add	ax,cx
	mov	[di+87h],ax
	inc	di
	inc	di
	pop	cx
	lodsw
	mov	bx,ax
	add	ax,5h
	mov	[di+87h],ax
	inc	di
	inc	di
	add	ax,0Eh
	mov	[di+87h],ax
	inc	di
	inc	di
	push	si
	lea	si,[2D85h]

l157A_025C:
	push	cx
	call	1302h
	add	dx,0Ch
	pop	cx
	loop	025Ch

l157A_0266:
	pop	si
	pop	cx
	loop	0223h

l157A_026A:
	lodsb
	mov	cl,al
	mov	ch,0h
	mov	[02B9h],al
	mov	ax,0h
	mov	di,ax

l157A_0277:
	push	cx
	lodsw
	mov	dx,ax
	lodsw
	mov	bx,ax
	push	si
	lea	si,[25B0h]
	call	1302h
	pop	si
	mov	[di+2BAh],dx
	inc	di
	inc	di
	add	dx,14h
	mov	[di+2BAh],dx
	inc	di
	inc	di
	mov	[di+2BAh],bx
	inc	di
	inc	di
	add	bx,18h
	mov	[di+2BAh],bx
	inc	di
	inc	di
	pop	cx
	loop	0277h

l157A_02A8:
	lodsb
	mov	cl,al
	mov	ch,0h
	mov	[030Ah],al
	mov	ax,0h
	mov	di,ax

l157A_02B5:
	push	cx
	lodsw
	mov	dx,ax
	lodsw
	mov	bx,ax
	push	si
	lea	si,[269Dh]
	call	1302h
	pop	si
	mov	[di+30Bh],dx
	inc	di
	inc	di
	add	dx,14h
	mov	[di+30Bh],dx
	inc	di
	inc	di
	mov	[di+30Bh],bx
	inc	di
	inc	di
	add	bx,18h
	mov	[di+30Bh],bx
	inc	di
	inc	di
	pop	cx
	loop	02B5h

l157A_02E6:
	lodsb
	mov	cl,al
	mov	ch,0h
	mov	[0323h],al
	mov	ax,0h
	mov	di,ax

l157A_02F3:
	push	cx
	lodsw
	mov	dx,ax
	lodsw
	mov	bx,ax
	push	si
	lea	si,[26D6h]
	call	1302h
	pop	si
	mov	[di+324h],dx
	inc	di
	inc	di
	add	dx,14h
	mov	[di+324h],dx
	inc	di
	inc	di
	mov	[di+324h],bx
	inc	di
	inc	di
	add	bx,18h
	mov	[di+324h],bx
	inc	di
	inc	di
	pop	cx
	loop	02F3h

l157A_0324:
	mov	ah,2Ch
	int	21h
	mov	[001Ah],dx
	lodsb
	mov	cl,al
	mov	ch,0h
	mov	[0268h],al
	mov	ax,0h
	mov	di,ax

l157A_0339:
	push	cx
	lodsw
	mov	dx,ax
	lodsw
	mov	bx,ax
	push	si
	push	dx
	xor	ax,ax
	mov	dx,[001Ah]
	ror	dx,1h
	rcl	ax,1h
	ror	dx,1h
	rcl	ax,1h
	mov	[001Ah],dx
	cmp	ax,0h
	jnz	035Fh

l157A_0359:
	lea	si,[2BE1h]
	jmp	0379h

l157A_035F:
	cmp	ax,1h
	jnz	036Ah

l157A_0364:
	lea	si,[2C1Ah]
	jmp	0379h

l157A_036A:
	cmp	ax,2h
	jnz	0375h

l157A_036F:
	lea	si,[2CF4h]
	jmp	0379h

l157A_0375:
	lea	si,[2C53h]

l157A_0379:
	pop	dx
	call	1302h
	pop	si
	mov	[di+269h],dx
	inc	di
	inc	di
	add	dx,18h
	mov	[di+269h],dx
	inc	di
	inc	di
	mov	[di+269h],bx
	inc	di
	inc	di
	add	bx,18h
	mov	[di+269h],bx
	inc	di
	inc	di
	pop	cx
	loop	0339h

l157A_039F:
	lodsb
	cmp	al,0h
	jz	03CBh

l157A_03A4:
	mov	cl,al
	mov	ch,0h

l157A_03A8:
	push	cx
	lodsw
	push	si
	mov	si,ax
	mov	bx,1339h
	mov	ax,cs:[bx]
	mov	[001Ch],ax
	mov	ax,3EBh
	mov	cs:[bx],ax
	push	bx
	call	12F0h
	pop	bx
	mov	ax,[001Ch]
	mov	cs:[bx],ax
	pop	si
	pop	cx
	loop	03A8h

l157A_03CB:
	lodsb
	cmp	al,0h
	jz	03E7h

l157A_03D0:
	mov	cl,al
	mov	ch,0h

l157A_03D4:
	push	cx
	lodsw
	mov	dx,ax
	lodsw
	mov	bx,ax
	push	si
	lea	si,[2B19h]
	call	1302h
	pop	si
	pop	cx
	loop	03D4h

l157A_03E7:
	lodsb
	mov	[0177h],al
	cmp	al,0h
	jz	043Ch

l157A_03EF:
	mov	cl,al
	mov	ch,0h
	mov	ax,0h
	mov	di,ax

l157A_03F8:
	push	cx
	lodsb
	mov	cl,al
	xor	ch,ch
	lodsw
	mov	dx,ax
	add	ax,3h
	mov	[di+178h],ax
	inc	di
	inc	di
	add	ax,5h
	mov	[di+178h],ax
	inc	di
	inc	di
	lodsw
	mov	bx,ax
	mov	[di+178h],ax
	inc	di
	inc	di
	push	cx
	imul	cx,cx,20h
	add	ax,cx
	mov	[di+178h],ax
	inc	di
	inc	di
	pop	cx
	push	si
	lea	si,[2B40h]

l157A_042E:
	push	cx
	call	1302h
	add	bx,20h
	pop	cx
	loop	042Eh

l157A_0438:
	pop	si
	pop	cx
	loop	03F8h

l157A_043C:
	lodsb
	cmp	al,0h
	jz	0466h

l157A_0441:
	mov	cl,al
	mov	ch,0h

l157A_0445:
	push	cx
	lodsb
	push	ax
	lodsw
	mov	cx,ax
	lodsw
	mov	dx,ax
	lodsw
	mov	bx,ax
	pop	ax
	push	cx
	push	bx

l157A_0454:
	call	1360h
	inc	bx
	loop	0454h

l157A_045A:
	pop	bx
	pop	cx
	inc	dx

l157A_045D:
	call	1360h
	inc	bx
	loop	045Dh

l157A_0463:
	pop	cx
	loop	0445h

l157A_0466:
	lodsw
	mov	[0020h],ax
	lodsw
	mov	[0022h],ax
	mov	al,4h
	mov	[0024h],al
	mov	al,[0000h]
	mov	bx,7h
	call	13D2h
	mov	ax,[0013h]
	mov	bx,0Dh
	call	139Ch
	mov	ah,20h
	mov	al,[000Dh]
	cmp	al,30h
	jnz	04A8h

l157A_048E:
	mov	[000Dh],ah
	mov	al,[000Eh]
	cmp	al,30h
	jnz	04A8h

l157A_0499:
	mov	[000Eh],ah
	mov	al,[000Fh]
	cmp	al,30h
	jnz	04A8h

l157A_04A4:
	mov	[000Fh],ah

l157A_04A8:
	mov	dx,7h
	mov	ah,9h
	int	21h
	mov	cl,[0015h]
	mov	ch,0h
	mov	dx,1h
	mov	bx,64h
	lea	si,[36D0h]

l157A_04BF:
	add	bx,18h
	call	1302h
	loop	04BFh

l157A_04C7:
	popa
	ret

;; fn157A_04C9: 157A:04C9
;;   Called from:
;;     157A:002D (in entry)
fn157A_04C9 proc
	xor	byte ptr [001Fh],1h
	test	byte ptr [001Fh],1h
	jz	04D8h

l157A_04D5:
	jmp	0AD5h

l157A_04D8:
	mov	ah,2Ch
	int	21h
	mov	[0018h],cx
	cmp	dh,[001Bh]
	mov	[001Ah],dx
	jz	0511h

l157A_04EA:
	mov	al,[0000h]
	sub	al,1h
	das
	mov	[0000h],al
	cmp	al,0h
	jnz	0504h

l157A_04F7:
	mov	byte ptr [002Ch],1h
	dec	byte ptr [002Eh]
	dec	byte ptr [0015h]

l157A_0504:
	mov	bx,3h
	call	13D2h
	mov	dx,3h
	mov	ah,9h
	int	21h

l157A_0511:
	inc	byte ptr [0027h]
	mov	al,[0024h]
	mov	[0025h],al
	test	al,4h
	jz	0527h

l157A_051F:
	call	0625h
	call	08DDh
	jmp	0555h

l157A_0527:
	test	al,8h
	jz	0533h

l157A_052B:
	call	06FEh
	call	0A0Ch
	jmp	0555h

l157A_0533:
	test	al,20h
	jz	054Bh

l157A_0537:
	call	07C8h
	cmp	byte ptr [0038h],3h
	ja	0546h

l157A_0541:
	call	0A0Ch
	jmp	0549h

l157A_0546:
	call	0A1Dh

l157A_0549:
	jmp	0555h

l157A_054B:
	test	al,10h
	jz	0555h

l157A_054F:
	call	0816h
	call	0A22h

l157A_0555:
	test	byte ptr [0024h],0Ch
	jz	05C2h

l157A_055C:
	cmp	word ptr [0020h],0h
	jg	056Bh

l157A_0563:
	mov	word ptr [0020h],2h
	jmp	0579h

l157A_056B:
	cmp	word ptr [0020h],264h
	jnz	0579h

l157A_0573:
	mov	word ptr [0020h],262h

l157A_0579:
	mov	dx,[0022h]
	add	dx,19h
	mov	cx,[0020h]
	add	cx,18h
	call	125Bh
	and	al,3h
	cmp	al,1h
	jz	05B0h

l157A_0590:
	inc	cx
	call	125Bh
	and	al,3h
	cmp	al,1h
	jz	05B0h

l157A_059A:
	sub	cx,15h
	call	125Bh
	and	al,3h
	cmp	al,1h
	jz	05BAh

l157A_05A6:
	dec	cx
	call	125Bh
	and	al,3h
	cmp	al,1h
	jnz	05C2h

l157A_05B0:
	dec	word ptr [0020h]
	dec	word ptr [0020h]
	jmp	05C2h

l157A_05BA:
	inc	word ptr [0020h]
	inc	word ptr [0020h]

l157A_05C2:
	call	0867h
	call	11FBh
	call	10DAh
	call	1074h
	jnc	05D5h

l157A_05D0:
	mov	byte ptr [002Ch],1h

l157A_05D5:
	test	byte ptr [002Ah],80h
	jz	05ECh

l157A_05DC:
	mov	word ptr [0016h],0h
	mov	byte ptr [002Ch],1h
	mov	byte ptr [002Dh],1h

l157A_05EC:
	call	0A6Fh
	jnc	0603h

l157A_05F1:
	mov	byte ptr [002Ch],1h
	dec	byte ptr [002Eh]
	dec	byte ptr [0015h]
	mov	byte ptr [0000h],0h

l157A_0603:
	call	1190h
	jnc	061Ah

l157A_0608:
	mov	byte ptr [002Ch],1h
	dec	byte ptr [002Eh]
	dec	byte ptr [0015h]
	mov	byte ptr [0000h],0h

l157A_061A:
	test	byte ptr [002Ch],1h
	jnz	0624h

l157A_0621:
	jmp	04C9h

l157A_0624:
	ret

;; fn157A_0625: 157A:0625
;;   Called from:
;;     157A:051F (in fn157A_04C9)
fn157A_0625 proc
	test	byte ptr [002Ah],40h
	jz	0644h

l157A_062C:
	mov	byte ptr [0037h],0FFh
	test	byte ptr [002Ah],1h
	jz	063Eh

l157A_0638:
	mov	byte ptr [0024h],88h
	ret

l157A_063E:
	mov	byte ptr [0024h],9h
	ret

l157A_0644:
	mov	dx,[0022h]
	add	dx,1Eh
	mov	cx,[0020h]
	add	cx,0Fh
	call	125Bh
	and	al,3h
	cmp	al,3h
	jnz	0660h

l157A_065B:
	call	1037h
	jmp	067Eh

l157A_0660:
	cmp	al,0h
	jnz	067Eh

l157A_0664:
	sub	cx,2h
	call	125Bh
	test	al,3h
	jnz	067Eh

l157A_066E:
	add	cx,4h
	call	125Bh
	test	al,3h
	jnz	067Eh

l157A_0678:
	mov	byte ptr [0024h],20h
	ret

l157A_067E:
	test	byte ptr [002Ah],4h
	jz	06A8h

l157A_0685:
	dec	word ptr [0022h]
	dec	word ptr [0022h]
	call	0FCBh
	inc	word ptr [0022h]
	inc	word ptr [0022h]
	jnc	06A8h

l157A_069A:
	mov	byte ptr [0024h],12h
	dec	word ptr [0022h]
	dec	word ptr [0022h]
	ret

l157A_06A8:
	test	byte ptr [002Ah],8h
	jz	06D2h

l157A_06AF:
	inc	word ptr [0022h]
	inc	word ptr [0022h]
	call	0FCBh
	dec	word ptr [0022h]
	dec	word ptr [0022h]
	jnc	06D2h

l157A_06C4:
	mov	byte ptr [0024h],50h
	inc	word ptr [0022h]
	inc	word ptr [0022h]
	ret

l157A_06D2:
	test	byte ptr [002Ah],1h
	jz	06E9h

l157A_06D9:
	mov	ax,[0020h]
	inc	ax
	inc	ax
	mov	[0020h],ax
	mov	byte ptr [0024h],84h
	jmp	06FDh
157A:06E8                         90                              .       

l157A_06E9:
	test	byte ptr [002Ah],2h
	jz	06FDh

l157A_06F0:
	mov	ax,[0020h]
	dec	ax
	dec	ax
	mov	[0020h],ax
	mov	byte ptr [0024h],5h

l157A_06FD:
	ret

;; fn157A_06FE: 157A:06FE
;;   Called from:
;;     157A:052B (in fn157A_04C9)
fn157A_06FE proc
	test	byte ptr [002Ah],1h
	jz	0714h

l157A_0705:
	mov	byte ptr [0024h],88h
	inc	word ptr [0020h]
	inc	word ptr [0020h]
	jmp	073Eh

l157A_0714:
	test	byte ptr [002Ah],2h
	jz	072Ah

l157A_071B:
	mov	byte ptr [0024h],9h
	dec	word ptr [0020h]
	dec	word ptr [0020h]
	jmp	073Eh

l157A_072A:
	call	0FCBh
	jnc	0739h

l157A_072F:
	cmp	byte ptr [0037h],0Fh
	jle	0739h

l157A_0736:
	jmp	07BDh

l157A_0739:
	mov	byte ptr [0024h],8h

l157A_073E:
	mov	bl,[0037h]
	inc	bl
	cmp	bl,1Fh
	jz	07BDh

l157A_0749:
	mov	[0037h],bl
	shl	bl,1h
	mov	bh,0h
	mov	ax,[bx+40h]
	cmp	ax,0h
	jz	07B1h

l157A_075A:
	jg	078Ch

l157A_075C:
	push	ax
	mov	cx,ax
	neg	cx
	mov	dx,[0022h]
	inc	dx

l157A_0766:
	push	cx
	mov	cx,[0020h]
	add	cx,0Fh
	call	125Bh
	cmp	al,1h
	jz	077Dh

l157A_0775:
	dec	dx
	pop	cx
	loop	0766h

l157A_0779:
	pop	ax
	jmp	07B1h
157A:077C                                     90                      .   

l157A_077D:
	pop	cx
	pop	ax
	mov	bl,1Fh
	sub	bl,[0037h]
	mov	[0037h],bl
	jmp	07B1h
157A:078B                                  90                        .    

l157A_078C:
	test	byte ptr [0024h],81h
	jnz	07B1h

l157A_0793:
	push	ax
	mov	cx,ax
	mov	dx,[0022h]
	add	dx,1Eh

l157A_079D:
	push	cx
	mov	cx,[0020h]
	add	cx,0Fh
	call	125Bh
	test	al,3h
	jnz	07BBh

l157A_07AC:
	inc	dx
	pop	cx
	loop	079Dh

l157A_07B0:
	pop	ax

l157A_07B1:
	mov	bx,[0022h]
	add	ax,bx
	mov	[0022h],ax
	ret

l157A_07BB:
	pop	cx
	pop	ax

l157A_07BD:
	xor	byte ptr [0024h],8h
	or	byte ptr [0024h],20h
	ret

;; fn157A_07C8: 157A:07C8
;;   Called from:
;;     157A:0537 (in fn157A_04C9)
fn157A_07C8 proc
	inc	byte ptr [0038h]
	mov	dx,[0022h]
	add	dx,1Eh
	mov	cx,[0020h]
	add	cx,0Dh
	call	125Bh
	test	al,3h
	jnz	07FEh

l157A_07E1:
	add	cx,2h
	call	125Bh
	test	al,3h
	jnz	07FEh

l157A_07EB:
	add	cx,2h
	call	125Bh
	test	al,3h
	jnz	07FEh

l157A_07F5:
	inc	word ptr [0022h]
	inc	word ptr [0022h]
	ret

l157A_07FE:
	mov	byte ptr [0038h],0h
	test	byte ptr [002Ah],1h
	jz	0810h

l157A_080A:
	mov	byte ptr [0024h],84h
	ret

l157A_0810:
	mov	byte ptr [0024h],5h
	ret

;; fn157A_0816: 157A:0816
;;   Called from:
;;     157A:054F (in fn157A_04C9)
fn157A_0816 proc
	test	byte ptr [002Ah],4h
	jz	0830h

l157A_081D:
	call	0FCBh
	jnc	0852h

l157A_0822:
	dec	word ptr [0022h]
	dec	word ptr [0022h]
	mov	byte ptr [0024h],12h
	ret

l157A_0830:
	test	byte ptr [002Ah],8h
	jz	0852h

l157A_0837:
	inc	word ptr [0022h]
	inc	word ptr [0022h]
	call	0FCBh
	jnc	084Ah

l157A_0844:
	mov	byte ptr [0024h],50h
	ret

l157A_084A:
	dec	word ptr [0022h]
	dec	word ptr [0022h]

l157A_0852:
	mov	byte ptr [0024h],4h
	ret
157A:0858                         51 B9 2C 01 51 B9 E8 03         Q.,.Q...
157A:0860 E2 FE 59 E2 F7 59 C3                            ..Y..Y.         

;; fn157A_0867: 157A:0867
;;   Called from:
;;     157A:05C2 (in fn157A_04C9)
fn157A_0867 proc
	mov	dx,3C4h
	mov	al,2h
	out	dx,al
	inc	dx
	mov	al,8h
	out	dx,al
	mov	dx,3DAh

l157A_0874:
	in	al,dx
	test	al,8h
	jnz	0874h

l157A_0879:
	in	al,dx
	test	al,8h
	jz	0879h

l157A_087E:
	call	088Fh
	mov	dx,3C4h
	mov	al,2h
	out	dx,al
	inc	dx
	mov	al,4h
	out	dx,al
	call	088Fh
	ret

;; fn157A_088F: 157A:088F
;;   Called from:
;;     157A:087E (in fn157A_0867)
;;     157A:088B (in fn157A_0867)
fn157A_088F proc
	mov	cx,20h
	mov	bp,[0022h]
	imul	bp,bp,50h
	mov	ax,[0020h]
	shr	ax,3h
	add	bp,ax

l157A_08A1:
	push	cx
	mov	ax,[bx]
	inc	bx
	inc	bx
	mov	dx,[bx]
	inc	bx
	inc	bx
	push	bx
	xor	bl,bl
	mov	cx,[0020h]
	and	cx,7h
	cmp	cx,0h
	jz	08C6h

l157A_08BA:
	shr	al,1h
	rcr	ah,1h
	rcr	dl,1h
	rcr	dh,1h
	rcr	bl,1h
	loop	08BAh

l157A_08C6:
	mov	es:[bp+0h],ax
	mov	es:[bp+2h],dx
	mov	es:[bp+4h],bl
	add	bp,50h
	pop	bx
	pop	cx
	loop	08A1h

l157A_08DC:
	ret

;; fn157A_08DD: 157A:08DD
;;   Called from:
;;     157A:0522 (in fn157A_04C9)
fn157A_08DD proc
	mov	al,[0024h]
	test	byte ptr [0024h],80h
	jz	08EAh

l157A_08E7:
	jmp	0980h

l157A_08EA:
	mov	ax,[0020h]
	and	al,1Fh
	cmp	al,0h
	jz	0930h

l157A_08F3:
	cmp	al,2h
	jz	0935h

l157A_08F7:
	cmp	al,4h
	jz	093Ah

l157A_08FB:
	cmp	al,6h
	jz	093Fh

l157A_08FF:
	cmp	al,8h
	jz	0944h

l157A_0903:
	cmp	al,0Ah
	jz	0949h

l157A_0907:
	cmp	al,0Ch
	jz	094Eh

l157A_090B:
	cmp	al,0Eh
	jz	0953h

l157A_090F:
	cmp	al,10h
	jz	0958h

l157A_0913:
	cmp	al,12h
	jz	095Dh

l157A_0917:
	cmp	al,14h
	jz	0962h

l157A_091B:
	cmp	al,16h
	jz	0967h

l157A_091F:
	cmp	al,18h
	jz	096Ch

l157A_0923:
	cmp	al,1Ah
	jz	0971h

l157A_0927:
	cmp	al,1Ch
	jz	0976h

l157A_092B:
	lea	bx,[13A8h]
	ret

l157A_0930:
	lea	bx,[14A8h]
	ret

l157A_0935:
	lea	bx,[15A8h]
	ret

l157A_093A:
	lea	bx,[16A8h]
	ret

l157A_093F:
	lea	bx,[17A8h]
	ret

l157A_0944:
	lea	bx,[18A8h]
	ret

l157A_0949:
	lea	bx,[19A8h]
	ret

l157A_094E:
	lea	bx,[1AA8h]
	ret

l157A_0953:
	lea	bx,[1BA8h]
	ret

l157A_0958:
	lea	bx,[1CA8h]
	ret

l157A_095D:
	lea	bx,[1DA8h]
	ret

l157A_0962:
	lea	bx,[1EA8h]
	ret

l157A_0967:
	lea	bx,[1FA8h]
	ret

l157A_096C:
	lea	bx,[20A8h]
	ret

l157A_0971:
	lea	bx,[21A8h]
	ret

l157A_0976:
	lea	bx,[22A8h]
	ret
157A:097B                                  8D 1E B0 03 C3            .....

l157A_0980:
	mov	ax,[0020h]
	and	al,1Fh
	cmp	al,0h
	jz	09C1h

l157A_0989:
	cmp	al,2h
	jz	09C6h

l157A_098D:
	cmp	al,4h
	jz	09CBh

l157A_0991:
	cmp	al,6h
	jz	09D0h

l157A_0995:
	cmp	al,8h
	jz	09D5h

l157A_0999:
	cmp	al,0Ah
	jz	09DAh

l157A_099D:
	cmp	al,0Ch
	jz	09DFh

l157A_09A1:
	cmp	al,0Eh
	jz	09E4h

l157A_09A5:
	cmp	al,10h
	jz	09E9h

l157A_09A9:
	cmp	al,12h
	jz	09EEh

l157A_09AD:
	cmp	al,14h
	jz	09F3h

l157A_09B1:
	cmp	al,16h
	jz	09F8h

l157A_09B5:
	cmp	al,18h
	jz	09FDh

l157A_09B9:
	cmp	al,1Ah
	jz	0A02h

l157A_09BD:
	cmp	al,1Ch
	jz	0A07h

l157A_09C1:
	lea	bx,[04B0h]
	ret

l157A_09C6:
	lea	bx,[05B0h]
	ret

l157A_09CB:
	lea	bx,[06B0h]
	ret

l157A_09D0:
	lea	bx,[07B0h]
	ret

l157A_09D5:
	lea	bx,[08B0h]
	ret

l157A_09DA:
	lea	bx,[09B0h]
	ret

l157A_09DF:
	lea	bx,[0AB0h]
	ret

l157A_09E4:
	lea	bx,[0BB0h]
	ret

l157A_09E9:
	lea	bx,[0CA8h]
	ret

l157A_09EE:
	lea	bx,[0DA8h]
	ret

l157A_09F3:
	lea	bx,[0EA8h]
	ret

l157A_09F8:
	lea	bx,[0FA8h]
	ret

l157A_09FD:
	lea	bx,[10A8h]
	ret

l157A_0A02:
	lea	bx,[11A8h]
	ret

l157A_0A07:
	lea	bx,[12A8h]
	ret

;; fn157A_0A0C: 157A:0A0C
;;   Called from:
;;     157A:052E (in fn157A_04C9)
;;     157A:0541 (in fn157A_04C9)
fn157A_0A0C proc
	test	byte ptr [0024h],80h
	jz	0A18h

l157A_0A13:
	lea	bx,[23A8h]
	ret

l157A_0A18:
	lea	bx,[24A8h]
	ret

;; fn157A_0A1D: 157A:0A1D
;;   Called from:
;;     157A:0546 (in fn157A_04C9)
fn157A_0A1D proc
	lea	bx,[2DC8h]
	ret

;; fn157A_0A22: 157A:0A22
;;   Called from:
;;     157A:0552 (in fn157A_04C9)
fn157A_0A22 proc
	mov	ax,[0022h]
	and	al,0Fh
	cmp	al,2h
	jle	0A47h

l157A_0A2B:
	cmp	al,4h
	jle	0A4Ch

l157A_0A2F:
	cmp	al,6h
	jle	0A51h

l157A_0A33:
	cmp	al,8h
	jle	0A56h

l157A_0A37:
	cmp	al,0Ah
	jle	0A5Bh

l157A_0A3B:
	cmp	al,0Ch
	jle	0A60h

l157A_0A3F:
	cmp	al,0Eh
	jle	0A65h

l157A_0A43:
	cmp	al,10h
	jle	0A6Ah

l157A_0A47:
	lea	bx,[2ED0h]
	ret

l157A_0A4C:
	lea	bx,[2FD0h]
	ret

l157A_0A51:
	lea	bx,[30D0h]
	ret

l157A_0A56:
	lea	bx,[31D0h]
	ret

l157A_0A5B:
	lea	bx,[32D0h]
	ret

l157A_0A60:
	lea	bx,[33D0h]
	ret

l157A_0A65:
	lea	bx,[34D0h]
	ret

l157A_0A6A:
	lea	bx,[35D0h]
	ret

;; fn157A_0A6F: 157A:0A6F
;;   Called from:
;;     157A:05EC (in fn157A_04C9)
fn157A_0A6F proc
	pusha
	mov	byte ptr cs:[0AD4h],0h
	nop
	mov	cx,[03A6h]
	cmp	cl,0h
	jz	0AD2h

l157A_0A80:
	mov	di,0h

l157A_0A83:
	mov	dx,[0020h]
	add	dx,0Eh
	mov	bx,[0022h]
	add	bx,4h
	mov	ax,[di+376h]
	add	ax,0Dh
	cmp	bx,ax
	ja	0AC1h

l157A_0A9C:
	sub	ax,0Bh
	add	bx,17h
	cmp	bx,ax
	jc	0AC1h

l157A_0AA6:
	mov	ax,[di+374h]
	add	ax,14h
	cmp	dx,ax
	ja	0AC1h

l157A_0AB1:
	sub	ax,0Fh
	add	dx,0Ah
	cmp	dx,ax
	jc	0AC1h

l157A_0ABB:
	mov	byte ptr cs:[0AD4h],1h

l157A_0AC1:
	add	di,5h
	loop	0A83h

l157A_0AC6:
	cmp	byte ptr cs:[0AD4h],0h
	jz	0AD1h

l157A_0ACE:
	stc
	jmp	0AD2h

l157A_0AD1:
	clc

l157A_0AD2:
	popa
	ret
157A:0AD4             00                                      .           

l157A_0AD5:
	test	byte ptr [0028h],1h
	jnz	0AF0h

l157A_0ADC:
	test	byte ptr [0028h],2h
	jz	0B06h

l157A_0AE3:
	call	1283h
	cmp	word ptr [03A6h],0h
	jnz	0B06h

l157A_0AED:
	jmp	0D39h

l157A_0AF0:
	dec	byte ptr [002Bh]
	cmp	byte ptr [002Bh],0h
	jz	0AFEh

l157A_0AFB:
	jmp	0D39h

l157A_0AFE:
	mov	byte ptr [0028h],2h
	jmp	0D39h

l157A_0B06:
	lea	si,[0374h]
	mov	word ptr [03A8h],0h

l157A_0B10:
	mov	bx,[03A8h]
	imul	bx,bx,5h
	mov	al,[bx+si+4h]
	mov	[0029h],al
	test	byte ptr [0029h],1h
	jz	0B26h

l157A_0B24:
	jmp	0B33h

l157A_0B26:
	test	byte ptr [0029h],2h
	jz	0B30h

l157A_0B2D:
	jmp	0BE6h

l157A_0B30:
	jmp	0C3Ah

l157A_0B33:
	mov	dx,[bx+si]
	add	dx,0Bh
	push	bx
	mov	bx,[bx+si+2h]
	add	bx,0Dh
	call	0FDFh
	mov	cx,dx
	dec	cx
	dec	cx
	mov	dx,bx
	pop	bx
	jnc	0B60h

l157A_0B4B:
	test	byte ptr [001Ah],8h
	jz	0B60h

l157A_0B52:
	test	byte ptr [001Ah],4h
	jz	0B60h

l157A_0B59:
	mov	byte ptr [bx+si+4h],4h
	jmp	0C84h

l157A_0B60:
	call	125Bh
	and	al,3h
	cmp	al,1h
	jz	0B94h

l157A_0B69:
	cmp	al,3h
	jz	0B94h

l157A_0B6D:
	add	cx,2h
	call	125Bh
	and	al,3h
	cmp	al,1h
	jz	0B94h

l157A_0B79:
	cmp	al,3h
	jz	0B94h

l157A_0B7D:
	add	cx,2h
	call	125Bh
	and	al,3h
	cmp	al,1h
	jz	0B94h

l157A_0B89:
	cmp	al,3h
	jz	0B94h

l157A_0B8D:
	mov	byte ptr [bx+si+4h],2h
	jmp	0C84h

l157A_0B94:
	mov	dx,[bx+si+2h]
	add	dx,8h
	mov	cx,[bx+si]
	test	byte ptr [0029h],80h
	jz	0BC2h

l157A_0BA3:
	call	125Bh
	cmp	al,1h
	jz	0BB7h

l157A_0BAA:
	dec	cx
	call	125Bh
	cmp	al,1h
	jz	0BB7h

l157A_0BB2:
	cmp	word ptr [bx+si],4h
	jnz	0BBBh

l157A_0BB7:
	xor	byte ptr [bx+si+4h],0C0h

l157A_0BBB:
	dec	word ptr [bx+si]
	dec	word ptr [bx+si]
	jmp	0C84h

l157A_0BC2:
	add	cx,14h
	call	125Bh
	cmp	al,1h
	jz	0BDAh

l157A_0BCC:
	inc	cx
	call	125Bh
	cmp	al,1h
	jz	0BDAh

l157A_0BD4:
	cmp	word ptr [bx+si],268h
	jnz	0BDFh

l157A_0BDA:
	xor	word ptr [bx+si+4h],0C0h

l157A_0BDF:
	inc	word ptr [bx+si]
	inc	word ptr [bx+si]
	jmp	0C84h

l157A_0BE6:
	mov	dx,[bx+si+2h]
	add	dx,0Dh
	mov	cx,[bx+si]
	add	cx,9h
	call	125Bh
	and	al,3h
	cmp	al,1h
	jz	0C26h

l157A_0BFA:
	cmp	al,3h
	jz	0C26h

l157A_0BFE:
	add	cx,2h
	call	125Bh
	and	al,3h
	cmp	al,1h
	jz	0C26h

l157A_0C0A:
	cmp	al,3h
	jz	0C26h

l157A_0C0E:
	add	cx,2h
	call	125Bh
	and	al,3h
	cmp	al,1h
	jz	0C26h

l157A_0C1A:
	cmp	al,3h
	jz	0C26h

l157A_0C1E:
	inc	word ptr [bx+si+2h]
	inc	word ptr [bx+si+2h]
	jmp	0C84h

l157A_0C26:
	mov	ah,2Ch
	int	21h
	test	dl,1h
	jz	0C33h

l157A_0C2F:
	mov	al,51h
	jmp	0C35h

l157A_0C33:
	mov	al,91h

l157A_0C35:
	mov	[bx+si+4h],al
	jmp	0C84h

l157A_0C3A:
	inc	word ptr [bx+si+2h]
	inc	word ptr [bx+si+2h]
	mov	dx,[bx+si]
	add	dx,0Bh
	push	bx
	mov	bx,[bx+si+2h]
	add	bx,0Bh
	call	0FDFh
	pop	bx
	jc	0C84h

l157A_0C52:
	dec	word ptr [bx+si+2h]
	dec	word ptr [bx+si+2h]
	mov	dx,[bx+si+2h]
	add	dx,0Bh
	mov	cx,[bx+si]
	add	cx,0Bh
	call	125Bh
	cmp	al,1h
	jz	0C70h

l157A_0C6A:
	mov	byte ptr [bx+si+4h],22h
	jmp	0C84h

l157A_0C70:
	mov	ah,2Ch
	int	21h
	test	dl,1h
	jz	0C7Dh

l157A_0C79:
	mov	al,51h
	jmp	0C7Fh

l157A_0C7D:
	mov	al,91h

l157A_0C7F:
	mov	[bx+si+4h],al
	jmp	0C84h

l157A_0C84:
	mov	ax,[bx+si]
	add	ax,0Ch
	mov	[003Ch],ax
	mov	ax,[bx+si+2h]
	add	ax,0Ah
	mov	[003Eh],ax
	mov	di,0h
	mov	cl,[0323h]
	xor	ch,ch

l157A_0C9E:
	push	cx
	mov	ax,[di+324h]
	mov	[007Eh],ax
	mov	ax,[di+326h]
	mov	[0080h],ax
	mov	ax,[di+328h]
	mov	[0082h],ax
	mov	ax,[di+32Ah]
	mov	[0084h],ax
	mov	cx,[003Ch]
	mov	dx,[003Eh]
	call	1051h
	jnc	0D1Dh

l157A_0CC8:
	sub	word ptr [003Ch],0Ch
	sub	word ptr [003Eh],0Ah
	lea	bx,[2AB1h]
	call	0D80h
	mov	cx,23h
	mov	dx,[03A8h]
	imul	dx,dx,5h
	sub	cx,dx
	push	di
	push	si
	lea	di,[0374h]
	add	di,dx
	mov	si,di
	add	si,5h
	push	es
	push	ds
	pop	es
	cmp	cx,0h
	jz	0CFCh

l157A_0CFA:
	rep movsb

l157A_0CFC:
	pop	es
	pop	si
	pop	di
	dec	word ptr [03A6h]
	dec	word ptr [03A8h]
	cmp	word ptr [03A6h],0h
	jnz	0D1Dh

l157A_0D0E:
	mov	byte ptr [0028h],1h
	mov	byte ptr [002Bh],64h
	pop	cx
	mov	cx,1h
	push	cx

l157A_0D1D:
	add	di,8h
	pop	cx
	loop	0D26h

l157A_0D23:
	jmp	0D29h
157A:0D25                90                                    .          

l157A_0D26:
	jmp	0C9Eh

l157A_0D29:
	inc	word ptr [03A8h]
	mov	ax,[03A8h]
	cmp	ax,[03A6h]
	jz	0D39h

l157A_0D36:
	jmp	0B10h

l157A_0D39:
	mov	dx,3DAh

l157A_0D3C:
	in	al,dx
	test	al,8h
	jnz	0D3Ch

l157A_0D41:
	in	al,dx
	test	al,8h
	jz	0D41h

l157A_0D46:
	lea	si,[0374h]
	mov	cx,[03A6h]
	cmp	cl,0h
	jz	0D7Ah

l157A_0D53:
	mov	bx,cx
	dec	bx
	imul	bx,bx,5h

l157A_0D59:
	mov	al,[bx+si+4h]
	mov	[0029h],al
	mov	ax,[bx+si]
	mov	[003Ch],ax
	mov	ax,[bx+si+2h]
	mov	[003Eh],ax
	push	bx
	push	cx
	call	0D7Dh
	pop	cx
	pop	bx
	and	byte ptr [bx+si+4h],0EFh
	sub	bx,5h
	loop	0D59h

l157A_0D7A:
	jmp	04C9h

;; fn157A_0D7D: 157A:0D7D
;;   Called from:
;;     157A:0D6C (in fn157A_04C9)
;;     157A:1250 (in fn157A_11FB)
fn157A_0D7D proc
	call	0E14h

;; fn157A_0D80: 157A:0D80
;;   Called from:
;;     157A:0CD6 (in fn157A_04C9)
fn157A_0D80 proc
	mov	dx,3C4h
	mov	al,2h
	out	dx,al
	inc	dx
	mov	al,4h
	out	dx,al
	call	0D8Eh
	ret

;; fn157A_0D8E: 157A:0D8E
;;   Called from:
;;     157A:0D8A (in fn157A_0D7D)
;;     157A:0D8A (in fn157A_0D80)
fn157A_0D8E proc
	mov	cx,0Dh
	mov	bp,[003Eh]
	imul	bp,bp,50h
	mov	ax,[003Ch]
	shr	ax,3h
	add	bp,ax

l157A_0DA0:
	push	cx
	mov	dx,3CEh
	mov	al,8h
	out	dx,al
	inc	dx
	mov	al,[bx+34h]
	out	dx,al
	mov	al,es:[bp+0h]
	mov	al,[bx]
	mov	es:[bp+0h],al
	mov	dx,3CEh
	mov	al,8h
	out	dx,al
	inc	dx
	mov	al,[bx+35h]
	out	dx,al
	mov	al,es:[bp+1h]
	mov	al,[bx+1h]
	mov	es:[bp+1h],al
	mov	dx,3CEh
	mov	al,8h
	out	dx,al
	inc	dx
	mov	al,[bx+36h]
	out	dx,al
	mov	al,es:[bp+2h]
	mov	al,[bx+2h]
	mov	es:[bp+2h],al
	mov	dx,3CEh
	mov	al,8h
	out	dx,al
	inc	dx
	mov	al,[bx+37h]
	out	dx,al
	mov	al,es:[bp+3h]
	mov	al,[bx+3h]
	mov	es:[bp+3h],al
	add	bx,4h
	add	bp,50h
	pop	cx
	loop	0DA0h

l157A_0E09:
	mov	dx,3CEh
	mov	al,8h
	out	dx,al
	inc	dx
	mov	al,0FFh
	out	dx,al
	ret

;; fn157A_0E14: 157A:0E14
;;   Called from:
;;     157A:0D7D (in fn157A_0D7D)
fn157A_0E14 proc
	test	byte ptr [0029h],10h
	jz	0E20h

l157A_0E1B:
	lea	bx,[2AB1h]
	ret

l157A_0E20:
	test	byte ptr [0029h],2h
	jz	0E33h

l157A_0E27:
	test	byte ptr [0029h],20h
	jz	0E33h

l157A_0E2E:
	lea	bx,[2A49h]
	ret

l157A_0E33:
	test	byte ptr [0029h],4h
	jz	0E3Fh

l157A_0E3A:
	lea	bx,[2A49h]
	ret

l157A_0E3F:
	mov	ax,[003Ch]
	and	al,0Fh
	cmp	al,0h
	jz	0E65h

l157A_0E48:
	cmp	al,2h
	jz	0E6Ah

l157A_0E4C:
	cmp	al,4h
	jz	0E6Fh

l157A_0E50:
	cmp	al,6h
	jz	0E74h

l157A_0E54:
	cmp	al,8h
	jz	0E79h

l157A_0E58:
	cmp	al,0Ah
	jz	0E7Eh

l157A_0E5C:
	cmp	al,0Ch
	jz	0E83h

l157A_0E60:
	lea	bx,[29E1h]
	ret

l157A_0E65:
	lea	bx,[2709h]
	ret

l157A_0E6A:
	lea	bx,[2771h]
	ret

l157A_0E6F:
	lea	bx,[27D9h]
	ret

l157A_0E74:
	lea	bx,[2841h]
	ret

l157A_0E79:
	lea	bx,[28A9h]
	ret

l157A_0E7E:
	lea	bx,[2911h]
	ret

l157A_0E83:
	lea	bx,[2979h]
	ret

;; fn157A_0E88: 157A:0E88
;;   Called from:
;;     157A:0030 (in entry)
fn157A_0E88 proc
	mov	al,[0013h]
	add	al,[0000h]
	daa
	mov	[0013h],al
	jnc	0E9Eh

l157A_0E95:
	mov	al,[0014h]
	add	al,1h
	daa
	mov	[0014h],al

l157A_0E9E:
	mov	al,[0015h]
	cmp	al,0h
	jnz	0EABh

l157A_0EA5:
	mov	byte ptr [002Dh],1h
	ret

l157A_0EAB:
	mov	cx,1Eh
	cmp	word ptr [0016h],0h
	jnz	0EB6h

l157A_0EB5:
	ret

l157A_0EB6:
	call	13F0h
	loop	0EB6h

l157A_0EBB:
	ret
157A:0EBC                                     FB 55 50 53             .UPS
157A:0EC0 51 52 56 57 1E 06 B8 10 08 8E D8 B0 AD E8 67 00 QRVW..........g.
157A:0ED0 FA 2B C9 E4 64 A8 02 E0 FA E4 60 50 24 7F 3C 48 .+..d.....`P$.<H
157A:0EE0 74 18 3C 50 74 18 3C 4B 74 18 3C 4D 74 18 3C 39 t.<Pt.<Kt.<Mt.<9
157A:0EF0 74 18 3C 01 74 18 B7 00 EB 16 B7 04 EB 12 B7 08 t.<.t...........
157A:0F00 EB 0E B7 02 EB 0A B7 01 EB 06 B7 40 EB 02 B7 80 ...........@....
157A:0F10 58 A8 80 74 09 80 F7 FF 20 3E 2A 00 EB 04 08 3E X..t.... >*....>
157A:0F20 2A 00 FA B0 20 E6 20 B0 AE E8 0B 00 FA 07 1F 5F *... . ........_
157A:0F30 5E 5A 59 5B 58 5D CF 50 FA 2B C9 E4 64 A8 02 E0 ^ZY[X].P.+..d...
157A:0F40 FA 58 E6 64 FB C3                               .X.d..          

;; fn157A_0F46: 157A:0F46
;;   Called from:
;;     157A:0167 (in init)
;;     157A:01B7 (in fn157A_018E)
;;     157A:01DE (in fn157A_018E)
fn157A_0F46 proc
	pusha
	mov	bh,[0039h]
	mov	bl,0h
	call	0FC3h
	mov	bh,2h
	mov	bl,1h
	call	0FC3h
	mov	bh,1h
	mov	bl,2h
	call	0FC3h
	mov	bh,3Dh
	mov	bl,3h
	call	0FC3h
	mov	bh,[003Ah]
	mov	bl,4h
	call	0FC3h
	mov	bh,[003Ah]
	mov	bl,5h
	call	0FC3h
	mov	bh,[003Ah]
	mov	bl,6h
	call	0FC3h
	mov	bh,[003Ah]
	mov	bl,7h
	call	0FC3h
	mov	bh,14h
	mov	bl,8h
	call	0FC3h
	mov	bh,14h
	mov	bl,9h
	call	0FC3h
	mov	bh,14h
	mov	bl,0Ah
	call	0FC3h
	mov	bh,14h
	mov	bl,0Bh
	call	0FC3h
	mov	bh,4h
	mov	bl,0Ch
	call	0FC3h
	mov	bh,4h
	mov	bl,0Dh
	call	0FC3h
	mov	bh,4h
	mov	bl,0Eh
	call	0FC3h
	mov	bh,4h
	mov	bl,0Fh
	call	0FC3h
	popa
	ret

;; fn157A_0FC3: 157A:0FC3
;;   Called from:
;;     157A:0F4D (in fn157A_0F46)
;;     157A:0F54 (in fn157A_0F46)
;;     157A:0F5B (in fn157A_0F46)
;;     157A:0F62 (in fn157A_0F46)
;;     157A:0F6B (in fn157A_0F46)
;;     157A:0F74 (in fn157A_0F46)
;;     157A:0F7D (in fn157A_0F46)
;;     157A:0F86 (in fn157A_0F46)
;;     157A:0F8D (in fn157A_0F46)
;;     157A:0F94 (in fn157A_0F46)
;;     157A:0F9B (in fn157A_0F46)
;;     157A:0FA2 (in fn157A_0F46)
;;     157A:0FA9 (in fn157A_0F46)
;;     157A:0FB0 (in fn157A_0F46)
;;     157A:0FB7 (in fn157A_0F46)
;;     157A:0FBE (in fn157A_0F46)
fn157A_0FC3 proc
	push	ax
	mov	ax,1000h
	int	10h
	pop	ax
	ret

;; fn157A_0FCB: 157A:0FCB
;;   Called from:
;;     157A:068D (in fn157A_0625)
;;     157A:06B7 (in fn157A_0625)
;;     157A:072A (in fn157A_06FE)
;;     157A:081D (in fn157A_0816)
;;     157A:083F (in fn157A_0816)
fn157A_0FCB proc
	pusha
	mov	dx,[0020h]
	add	dx,10h
	mov	bx,[0022h]
	add	bx,1Eh
	call	0FDFh
	popa
	ret

;; fn157A_0FDF: 157A:0FDF
;;   Called from:
;;     157A:0B3F (in fn157A_04C9)
;;     157A:0C4C (in fn157A_04C9)
;;     157A:0FDA (in fn157A_0FCB)
fn157A_0FDF proc
	pusha
	mov	byte ptr cs:[1036h],0h
	nop
	mov	cl,[0086h]
	mov	ch,0h
	mov	di,0h

l157A_0FF0:
	mov	ax,[di+87h]
	inc	di
	inc	di
	cmp	bx,ax
	jc	1020h

l157A_0FFA:
	mov	ax,[di+87h]
	inc	di
	inc	di
	cmp	bx,ax
	ja	1022h

l157A_1004:
	mov	ax,[di+87h]
	inc	di
	inc	di
	cmp	dx,ax
	jc	1024h

l157A_100E:
	mov	ax,[di+87h]
	inc	di
	inc	di
	cmp	dx,ax
	ja	1026h

l157A_1018:
	mov	al,1h
	mov	cs:[1036h],al
	jmp	1026h

l157A_1020:
	inc	di
	inc	di

l157A_1022:
	inc	di
	inc	di

l157A_1024:
	inc	di
	inc	di

l157A_1026:
	loop	0FF0h

l157A_1028:
	cmp	byte ptr cs:[1036h],0h
	jz	1033h

l157A_1030:
	stc
	jmp	1034h

l157A_1033:
	clc

l157A_1034:
	popa
	ret
157A:1036                   00                                  .         

;; fn157A_1037: 157A:1037
;;   Called from:
;;     157A:065B (in fn157A_0625)
fn157A_1037 proc
	pusha
	mov	bx,[0020h]
	add	bx,0Fh
	mov	dx,[0022h]
	add	dx,1Eh
	xor	al,al
	call	1360h
	inc	dx
	call	1360h
	popa
	ret

;; fn157A_1051: 157A:1051
;;   Called from:
;;     157A:0CC3 (in fn157A_04C9)
fn157A_1051 proc
	pusha
	mov	ax,[007Eh]
	cmp	dx,ax
	jc	1071h

l157A_1059:
	mov	ax,[0080h]
	cmp	dx,ax
	ja	1071h

l157A_1060:
	mov	ax,[0082h]
	cmp	cx,ax
	jc	1071h

l157A_1067:
	mov	ax,[0084h]
	cmp	cx,ax
	ja	1071h

l157A_106E:
	stc
	popa
	ret

l157A_1071:
	clc
	popa
	ret

;; fn157A_1074: 157A:1074
;;   Called from:
;;     157A:05CB (in fn157A_04C9)
fn157A_1074 proc
	pusha
	mov	byte ptr cs:[10D9h],0h
	nop
	mov	cl,[02B9h]
	mov	ch,0h
	mov	di,0h
	mov	dx,[0020h]
	add	dx,10h
	mov	bx,[0022h]
	add	bx,0Fh

l157A_1093:
	mov	ax,[di+2BAh]
	inc	di
	inc	di
	cmp	bx,ax
	jc	10C3h

l157A_109D:
	mov	ax,[di+2BAh]
	inc	di
	inc	di
	cmp	bx,ax
	ja	10C5h

l157A_10A7:
	mov	ax,[di+2BAh]
	inc	di
	inc	di
	cmp	dx,ax
	jc	10C7h

l157A_10B1:
	mov	ax,[di+2BAh]
	inc	di
	inc	di
	cmp	dx,ax
	ja	10C9h

l157A_10BB:
	mov	al,1h
	mov	cs:[10D9h],al
	jmp	10C9h

l157A_10C3:
	inc	di
	inc	di

l157A_10C5:
	inc	di
	inc	di

l157A_10C7:
	inc	di
	inc	di

l157A_10C9:
	loop	1093h

l157A_10CB:
	cmp	byte ptr cs:[10D9h],0h
	jz	10D6h

l157A_10D3:
	stc
	jmp	10D7h

l157A_10D6:
	clc

l157A_10D7:
	popa
	ret
157A:10D9                            00                            .      

;; fn157A_10DA: 157A:10DA
;;   Called from:
;;     157A:05C8 (in fn157A_04C9)
fn157A_10DA proc
	pusha
	mov	cl,[0268h]
	mov	ch,0h
	mov	di,0h
	mov	dx,[0020h]
	add	dx,10h
	mov	bx,[0022h]
	add	bx,0Fh

l157A_10F2:
	mov	ax,[di+269h]
	inc	di
	inc	di
	cmp	bx,ax
	jc	111Eh

l157A_10FC:
	mov	ax,[di+269h]
	inc	di
	inc	di
	cmp	bx,ax
	ja	1120h

l157A_1106:
	mov	ax,[di+269h]
	inc	di
	inc	di
	cmp	dx,ax
	jc	1122h

l157A_1110:
	mov	ax,[di+269h]
	inc	di
	inc	di
	cmp	dx,ax
	ja	1124h

l157A_111A:
	mov	al,1h
	jmp	1129h

l157A_111E:
	inc	di
	inc	di

l157A_1120:
	inc	di
	inc	di

l157A_1122:
	inc	di
	inc	di

l157A_1124:
	loop	10F2h

l157A_1126:
	clc
	jmp	118Eh

l157A_1129:
	mov	bx,132Bh
	inc	bx
	mov	ax,cs:[bx]
	mov	[001Ch],ax
	dec	bx
	push	bx
	mov	byte ptr cs:[bx],90h
	inc	bx
	mov	byte ptr cs:[bx],90h
	inc	bx
	mov	byte ptr cs:[bx],90h
	mov	al,[0000h]
	add	al,16h
	daa
	jnc	114Dh

l157A_114B:
	mov	al,99h

l157A_114D:
	mov	[0000h],al
	sub	di,8h
	mov	dx,[di+269h]
	mov	word ptr [di+269h],0h
	inc	di
	inc	di
	mov	word ptr [di+269h],0h
	inc	di
	inc	di
	mov	bx,[di+269h]
	lea	si,[2BA8h]
	call	1302h
	pop	bx
	mov	byte ptr cs:[bx],0E8h
	inc	bx
	mov	ax,[001Ch]
	mov	cs:[bx],ax
	mov	word ptr [di+269h],0h
	inc	di
	inc	di
	mov	word ptr [di+269h],0h
	inc	di
	inc	di

l157A_118E:
	popa
	ret

;; fn157A_1190: 157A:1190
;;   Called from:
;;     157A:0603 (in fn157A_04C9)
fn157A_1190 proc
	pusha
	mov	byte ptr cs:[11FAh],0h
	nop
	mov	cl,[0177h]
	mov	ch,0h
	cmp	cx,0h
	jz	11F7h

l157A_11A3:
	mov	di,0h
	mov	dx,[0020h]
	add	dx,10h
	mov	bx,[0022h]
	add	bx,1Ah

l157A_11B4:
	mov	ax,[di+178h]
	inc	di
	inc	di
	cmp	bx,ax
	jc	11E4h

l157A_11BE:
	mov	ax,[di+178h]
	inc	di
	inc	di
	cmp	bx,ax
	ja	11E6h

l157A_11C8:
	mov	ax,[di+178h]
	inc	di
	inc	di
	cmp	dx,ax
	jc	11E8h

l157A_11D2:
	mov	ax,[di+178h]
	inc	di
	inc	di
	cmp	dx,ax
	ja	11EAh

l157A_11DC:
	mov	al,1h
	mov	cs:[11FAh],al
	jmp	11EAh

l157A_11E4:
	inc	di
	inc	di

l157A_11E6:
	inc	di
	inc	di

l157A_11E8:
	inc	di
	inc	di

l157A_11EA:
	loop	11B4h

l157A_11EC:
	cmp	byte ptr cs:[11FAh],0h
	jz	11F7h

l157A_11F4:
	stc
	jmp	11F8h

l157A_11F7:
	clc

l157A_11F8:
	popa
	ret
157A:11FA                               00                          .     

;; fn157A_11FB: 157A:11FB
;;   Called from:
;;     157A:05C5 (in fn157A_04C9)
fn157A_11FB proc
	pusha
	mov	cx,[03A6h]
	cmp	cl,0h
	jz	1259h

l157A_1205:
	mov	di,0h

l157A_1208:
	mov	dx,[0020h]
	mov	bx,[0022h]
	mov	ax,[di+376h]
	add	ax,0Fh
	cmp	bx,ax
	ja	1254h

l157A_121B:
	sub	ax,0Fh
	add	bx,1Fh
	cmp	bx,ax
	jc	1254h

l157A_1225:
	mov	ax,[di+374h]
	add	ax,17h
	cmp	dx,ax
	ja	1254h

l157A_1230:
	sub	ax,17h
	add	dx,27h
	cmp	dx,ax
	jc	1254h

l157A_123A:
	mov	ax,[di+376h]
	mov	[003Eh],ax
	mov	ax,[di+374h]
	mov	[003Ch],ax
	mov	al,[di+378h]
	mov	[0029h],al
	pusha
	call	0D7Dh
	popa

l157A_1254:
	add	di,5h
	loop	1208h

l157A_1259:
	popa
	ret

;; readPixel: 157A:125B
;;   Called from:
;;     157A:0587 (in fn157A_04C9)
;;     157A:0591 (in fn157A_04C9)
;;     157A:059D (in fn157A_04C9)
;;     157A:05A7 (in fn157A_04C9)
;;     157A:0652 (in fn157A_0625)
;;     157A:0667 (in fn157A_0625)
;;     157A:0671 (in fn157A_0625)
;;     157A:076E (in fn157A_06FE)
;;     157A:07A5 (in fn157A_06FE)
;;     157A:07DA (in fn157A_07C8)
;;     157A:07E4 (in fn157A_07C8)
;;     157A:07EE (in fn157A_07C8)
;;     157A:0B60 (in fn157A_04C9)
;;     157A:0B70 (in fn157A_04C9)
;;     157A:0B80 (in fn157A_04C9)
;;     157A:0BA3 (in fn157A_04C9)
;;     157A:0BAB (in fn157A_04C9)
;;     157A:0BC5 (in fn157A_04C9)
;;     157A:0BCD (in fn157A_04C9)
;;     157A:0BF1 (in fn157A_04C9)
;;     157A:0C01 (in fn157A_04C9)
;;     157A:0C11 (in fn157A_04C9)
;;     157A:0C63 (in fn157A_04C9)
readPixel proc
	push	dx
	push	cx
	push	bx
	mov	bh,0h
	mov	ax,0D00h
	int	10h
	pop	bx
	pop	cx
	pop	dx
	ret

;; fn157A_1269: 157A:1269
;;   Called from:
;;     157A:132B (in fn157A_1302)
;;     157A:135A (in fn157A_1302)
;;     157A:137B (in fn157A_1360)
;;     157A:1397 (in fn157A_1360)
fn157A_1269 proc
	push	dx
	push	ax
	mov	dx,3CEh
	mov	al,8h
	out	dx,al
	pop	ax
	inc	dx
	out	dx,al
	pop	dx
	ret

;; fn157A_1276: 157A:1276
;;   Called from:
;;     157A:1331 (in fn157A_1302)
;;     157A:1342 (in fn157A_1302)
;;     157A:1380 (in fn157A_1360)
;;     157A:138E (in fn157A_1360)
fn157A_1276 proc
	push	dx
	push	ax
	mov	dx,3C4h
	mov	al,2h
	out	dx,al
	pop	ax
	inc	dx
	out	dx,al
	pop	dx
	ret

;; fn157A_1283: 157A:1283
;;   Called from:
;;     157A:0AE3 (in fn157A_04C9)
fn157A_1283 proc
	cmp	word ptr [03A6h],8h
	jnz	1290h

l157A_128A:
	mov	byte ptr [0028h],8h
	ret

l157A_1290:
	mov	ah,2Ch
	int	21h
	cmp	dh,[0026h]
	mov	[0026h],dh
	jnz	129Fh

l157A_129E:
	ret

l157A_129F:
	test	byte ptr [0027h],1h
	jz	12A7h

l157A_12A6:
	ret

l157A_12A7:
	inc	word ptr [03A6h]
	mov	bx,[03A6h]
	dec	bx
	imul	bx,bx,5h
	mov	bp,0h
	cmp	byte ptr [030Ah],1h
	jz	12D8h

l157A_12BD:
	test	byte ptr [0026h],2h
	jz	12D8h

l157A_12C4:
	add	bp,8h
	cmp	byte ptr [030Ah],2h
	jz	12D8h

l157A_12CE:
	test	byte ptr [0027h],2h
	jz	12D8h

l157A_12D5:
	add	bp,8h

l157A_12D8:
	mov	ax,ds:[bp+30Fh]
	mov	[bx+374h],ax
	mov	ax,ds:[bp+30Bh]
	mov	[bx+376h],ax
	mov	byte ptr [bx+378h],2h
	ret

;; fn157A_12F0: 157A:12F0
;;   Called from:
;;     157A:0046 (in entry)
;;     157A:00A6 (in init)
;;     157A:00AE (in init)
;;     157A:00B6 (in init)
;;     157A:00BE (in init)
;;     157A:00C6 (in init)
;;     157A:03BD (in fn157A_018E)
fn157A_12F0 proc
	push	si
	push	bx
	push	dx
	push	ax
	lodsw
	mov	bx,ax
	lodsw
	mov	dx,ax
	call	1302h
	pop	ax
	pop	dx
	pop	bx
	pop	si
	ret

;; fn157A_1302: 157A:1302
;;   Called from:
;;     157A:0209 (in fn157A_018E)
;;     157A:025D (in fn157A_018E)
;;     157A:0283 (in fn157A_018E)
;;     157A:02C1 (in fn157A_018E)
;;     157A:02FF (in fn157A_018E)
;;     157A:037A (in fn157A_018E)
;;     157A:03E0 (in fn157A_018E)
;;     157A:042F (in fn157A_018E)
;;     157A:04C2 (in fn157A_018E)
;;     157A:116F (in fn157A_10DA)
;;     157A:12FA (in fn157A_12F0)
fn157A_1302 proc
	pusha
	push	dx
	pop	bp
	push	bx
	pop	ax
	imul	bp,bp,50h
	shr	ax,3h
	add	bp,ax
	lodsw
	mov	bx,ax
	lodsw
	mov	dx,ax
	lodsb
	mov	cl,al
	mov	ch,0h

l157A_131A:
	push	cx
	push	dx
	lodsb
	mov	cs:[135Fh],al
	pop	dx
	push	bp
	mov	cx,bx

l157A_1325:
	push	cx
	push	bp
	mov	cx,dx

l157A_1329:
	push	cx
	lodsb
	call	1269h
	push	ax
	mov	al,0FFh
	call	1276h
	push	bp
	pop	di
	mov	al,es:[di]
	mov	al,0h
	mov	es:[di],al
	mov	al,cs:[135Fh]
	call	1276h
	pop	ax
	mov	es:[di],al
	inc	bp
	pop	cx
	loop	1329h

l157A_134D:
	pop	bp
	add	bp,50h
	pop	cx
	loop	1325h

l157A_1354:
	pop	bp
	pop	cx
	loop	131Ah

l157A_1358:
	mov	al,0FFh
	call	1269h
	popa
	ret
157A:135F                                              00                .

;; fn157A_1360: 157A:1360
;;   Called from:
;;     157A:0454 (in fn157A_018E)
;;     157A:045D (in fn157A_018E)
;;     157A:1048 (in fn157A_1037)
;;     157A:104C (in fn157A_1037)
fn157A_1360 proc
	pusha
	push	dx
	pop	bp
	mov	cx,bx
	imul	bp,bp,50h
	shr	bx,3h
	add	bp,bx
	mov	dl,1h
	and	cx,7h
	inc	cx

l157A_1374:
	ror	dl,1h
	loop	1374h

l157A_1378:
	push	ax
	mov	al,dl
	call	1269h
	mov	al,0FFh
	call	1276h
	mov	al,es:[bp+0h]
	mov	al,0h
	mov	es:[bp+0h],al
	pop	ax
	call	1276h
	mov	es:[bp+0h],dl
	mov	al,0FFh
	call	1269h
	popa
	ret

;; fn157A_139C: 157A:139C
;;   Called from:
;;     157A:0482 (in fn157A_018E)
fn157A_139C proc
	push	bx
	push	si
	push	ax
	mov	si,bx
	mov	bx,2DB8h
	shr	ax,0Ch
	xlat
	mov	[si],al
	pop	ax
	push	ax
	inc	si
	shl	ax,4h
	shr	ax,0Ch
	xlat
	mov	[si],al
	pop	ax
	push	ax
	inc	si
	shl	ax,8h
	shr	ax,0Ch
	xlat
	mov	[si],al
	pop	ax
	push	ax
	inc	si
	shl	ax,0Ch
	shr	ax,0Ch
	xlat
	mov	[si],al
	pop	ax
	pop	si
	pop	bx
	ret

;; fn157A_13D2: 157A:13D2
;;   Called from:
;;     157A:0479 (in fn157A_018E)
;;     157A:0507 (in fn157A_04C9)
fn157A_13D2 proc
	push	bx
	push	si
	push	ax
	mov	si,bx
	mov	bx,2DB8h
	shr	al,4h
	xlat
	mov	[si],al
	pop	ax
	push	ax
	inc	si
	shl	al,4h
	shr	al,4h
	xlat
	mov	[si],al
	pop	ax
	pop	si
	pop	bx
	ret

;; fn157A_13F0: 157A:13F0
;;   Called from:
;;     157A:004D (in entry)
;;     157A:0EB6 (in fn157A_0E88)
fn157A_13F0 proc
	push	cx
	mov	cx,7777h

l157A_13F4:
	loop	13F4h

l157A_13F6:
	pop	cx
	ret
157A:13F8                         00 00 00 00 00 00 00 00         ........
157A:1400 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 ................
; ...
