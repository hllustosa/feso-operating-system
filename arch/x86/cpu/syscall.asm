[BITS 32]

; Stubs de chamada ao sistema usados pela biblioteca de usuário.
; Convenção: eax leva o número da chamada; ebx, ecx, edx e esi levam os
; parâmetros na ordem em que foram empilhados; o retorno vem em eax.
;
; O vetor 80 (decimal) é a porta de entrada das chamadas ao sistema na IDT:
; ver o rótulo systemcall em arch/x86/boot/start.asm.
%define VETOR_SYSCALL 80

; Números das chamadas ao sistema (ver tratar_systemcall no kernel).
%define SYS_SBK               0x00
%define SYS_INFO_KERNEL       0x01
%define SYS_ENVIAR_MSG        0x02
%define SYS_ENVIAR_MSG_PID    0x03
%define SYS_RECEBER_MSG       0x04
%define SYS_ESCUTAR_PORTA     0x05
%define SYS_ABRIR             0x06
%define SYS_LER               0x07
%define SYS_ESCREVER          0x08
%define SYS_BUSCAR            0x09
%define SYS_EXCLUIR           0x0A
%define SYS_FECHAR            0x0B
%define SYS_EXECUTAR          0x0C
%define SYS_SAIR              0x0D
%define SYS_OBTER_PID         0x0E
%define SYS_OBTER_INFO_ARQ    0x0F
%define SYS_ADICIONAR_NO      0x10
%define SYS_MONTAR_NO         0x11
%define SYS_REMOVER_NO        0x12
%define SYS_FINALIZAR_PROC    0x13
%define SYS_CRIAR_THREAD      0x14

; enviar_msg usa edx para escolher entre envio assíncrono e síncrono.
%define MSG_NAO_BLOQUEANTE 1
%define MSG_BLOQUEANTE     0

global sbk
sbk:
	push  ebp           ; salvando ebp
	mov   ebp, esp

	mov  eax, SYS_SBK
	mov  ebx, [ebp + 8] ; obtendo primeiro parâmetro
	int  VETOR_SYSCALL

	mov esp, ebp        ; restaurando ebp
	pop ebp
	ret


global obter_info_kernel
obter_info_kernel:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_INFO_KERNEL
	mov  ebx, [ebp + 8]
	mov  ecx, [ebp + 12]
	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global enviar_msg
enviar_msg:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_ENVIAR_MSG
	mov  ecx, [ebp + 8]
	mov  ebx, [ebp + 12]
	mov  edx, MSG_NAO_BLOQUEANTE
	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global enviar_receber_msg
enviar_receber_msg:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_ENVIAR_MSG
	mov  ecx, [ebp + 8]
	mov  ebx, [ebp + 12]
	mov  edx, MSG_BLOQUEANTE
	int  VETOR_SYSCALL

obter_msg:
	mov  eax, SYS_RECEBER_MSG
	mov  ecx, [ebp + 8]
	mov  ebx, [ebp + 12]
	int  VETOR_SYSCALL

	cmp eax, 0x00 ; retorno 0 significa que a resposta ainda não chegou
	je obter_msg

	mov esp, ebp
	pop ebp
	ret


global enviar_msg_pid
enviar_msg_pid:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_ENVIAR_MSG_PID
	mov  ecx, [ebp + 8]
	mov  ebx, [ebp + 12]
	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global receber_msg
receber_msg:
	push  ebp
	mov   ebp, esp

verificar_msg:
	mov  eax, SYS_RECEBER_MSG
	mov  ebx, [ebp + 8]
	mov  ecx, [ebp + 12]
	int  VETOR_SYSCALL

	cmp eax, 0x00 ; retorno 0 significa que não havia mensagem
	je verificar_msg

	mov esp, ebp
	pop ebp
	ret


global escutar_porta
escutar_porta:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_ESCUTAR_PORTA
	mov  ebx, [ebp + 8]
	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _abrir
_abrir:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_ABRIR
	mov  ebx, [ebp + 8]
	mov  ecx, [ebp + 12]
	mov  edx, [ebp + 16]
	int  VETOR_SYSCALL

	mov eax, ebx ; o kernel devolve o descritor em ebx
	mov esp, ebp
	pop ebp
	ret


global _ler
_ler:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_LER
	mov  ebx, [ebp + 8]
	mov  ecx, [ebp + 12]
	mov  edx, [ebp + 16]
	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _escrever
_escrever:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_ESCREVER
	mov  ebx, [ebp + 8]
	mov  ecx, [ebp + 12]
	mov  edx, [ebp + 16]
	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _buscar
_buscar:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_BUSCAR
	mov  ebx, [ebp + 8]
	mov  ecx, [ebp + 12]

	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _excluir
_excluir:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_EXCLUIR
	mov  ebx, [ebp + 8]

	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _fechar
_fechar:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_FECHAR
	mov  ebx, [ebp + 8]

	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _executar
_executar:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_EXECUTAR
	mov  ebx, [ebp + 8]
	mov  ecx, [ebp + 12]
	mov  edx, [ebp + 16]
	mov  esi, [ebp + 20]

	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global sair
sair:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_SAIR
	int  VETOR_SYSCALL

; o kernel não devolve o controle: o laço só existe para o caso de devolver
lsair:
	jmp lsair


global _obter_pid
_obter_pid:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_OBTER_PID
	mov  ebx, [ebp + 8]
	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global finalizar_proceso
finalizar_proceso:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_FINALIZAR_PROC
	mov  ebx, [ebp + 8]
	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global criar_thread
criar_thread:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_CRIAR_THREAD
	mov  ebx, [ebp + 8]
	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _obter_info_arq
_obter_info_arq:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_OBTER_INFO_ARQ
	mov  ebx, [ebp + 8]
	mov  ecx, [ebp + 12]

	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _adicionar_no
_adicionar_no:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_ADICIONAR_NO
	mov  ebx, [ebp + 8]
	mov  ecx, [ebp + 12]
	mov  edx, [ebp + 16]
	mov  esi, [ebp + 20]

	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _montar_no
_montar_no:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_MONTAR_NO
	mov  ebx, [ebp + 8]

	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret


global _remover_no
_remover_no:
	push  ebp
	mov   ebp, esp

	mov  eax, SYS_REMOVER_NO
	mov  ebx, [ebp + 8]

	int  VETOR_SYSCALL

	mov esp, ebp
	pop ebp
	ret
