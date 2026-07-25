[org 0x7c00]
[bits 16]

%define endl 0x0d, 0x0a


start:
	jmp main


puts:
	push si
	push ax


.loop:
	lodsb
	or al, al
	jz .done

	mov ah, 0x0e
	int 0x10

	jmp .loop


.done:
	pop ax
	pop si
	ret



main:

	xor ax, ax
	mov ds, ax
	mov es, ax



	mov ss, ax
	mov sp, 0x7c00



	mov si, hello
	call puts


	hlt

.halt:
	jmp .halt



hello: db "Welecome to Menouf OS.", endl, 0



times 510 - ($ - $$) db 0
dw 0xaa55
