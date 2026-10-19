bits 32
global sys_call_isr

;;; System call interrupt handler (R3)
;;; The CPU already pushed eflags, cs and eip. We push the rest in the
;;; opposite order of struct context, so esp ends up pointing at a
;;; struct context that we hand to sys_call().
extern sys_call			; The C function that sys_call_isr will call
sys_call_isr:
	pushad			; eax, ecx, edx, ebx, esp, ebp, esi, edi
	push ss
	push gs
	push fs
	push es
	push ds

	push esp		; argument: pointer to the context
	call sys_call
	add esp, 4		; not really needed since we load esp next

	mov esp, eax		; switch to the context sys_call gave back

	pop ds
	pop es
	pop fs
	pop gs
	pop ss
	popad			; eax here is the return value for sys_req
	iret
