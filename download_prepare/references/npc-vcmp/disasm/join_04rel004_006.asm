In archive libs/x64/libnpc_static.a:

main.cpp.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)>:
   0:	f3 0f 1e fa          	endbr64
   4:	55                   	push   %rbp
   5:	48 89 e5             	mov    %rsp,%rbp
   8:	41 57                	push   %r15
   a:	41 56                	push   %r14
   c:	4c 8d bd 30 fe ff ff 	lea    -0x1d0(%rbp),%r15
  13:	49 89 f6             	mov    %rsi,%r14
  16:	41 55                	push   %r13
  18:	49 89 fd             	mov    %rdi,%r13
  1b:	4c 89 ff             	mov    %r15,%rdi
  1e:	41 54                	push   %r12
  20:	41 89 cc             	mov    %ecx,%r12d
  23:	53                   	push   %rbx
  24:	89 d3                	mov    %edx,%ebx
  26:	48 81 ec e8 01 00 00 	sub    $0x1e8,%rsp
  2d:	64 48 8b 04 25 28 00 00 00 	mov    %fs:0x28,%rax
  36:	48 89 45 c8          	mov    %rax,-0x38(%rbp)
  3a:	31 c0                	xor    %eax,%eax
  3c:	e8 00 00 00 00       	call   41 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x41>	3d: R_X86_64_PLT32	RakNet::BitStream::BitStream()-0x4
  41:	48 8d b5 ff fd ff ff 	lea    -0x201(%rbp),%rsi
  48:	b9 01 00 00 00       	mov    $0x1,%ecx
  4d:	4c 89 ff             	mov    %r15,%rdi
  50:	ba 08 00 00 00       	mov    $0x8,%edx
  55:	c6 85 ff fd ff ff 98 	movb   $0x98,-0x201(%rbp)
  5c:	e8 00 00 00 00       	call   61 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x61>	5d: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
  61:	44 89 e0             	mov    %r12d,%eax
  64:	48 8d b5 57 ff ff ff 	lea    -0xa9(%rbp),%rsi
  6b:	ba 09 00 00 00       	mov    $0x9,%edx
  70:	4c 89 ff             	mov    %r15,%rdi
  73:	c1 e8 10             	shr    $0x10,%eax
  76:	c6 85 5b ff ff ff 00 	movb   $0x0,-0xa5(%rbp)
  7d:	88 85 5c ff ff ff    	mov    %al,-0xa4(%rbp)
  83:	44 89 e0             	mov    %r12d,%eax
  86:	66 c1 c0 08          	rol    $0x8,%ax
  8a:	88 9d 5f ff ff ff    	mov    %bl,-0xa1(%rbp)
  90:	c7 85 57 ff ff ff 03 0d c5 32 	movl   $0x32c50d03,-0xa9(%rbp)
  9a:	66 89 85 5d ff ff ff 	mov    %ax,-0xa3(%rbp)
  a1:	e8 00 00 00 00       	call   a6 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0xa6>	a2: R_X86_64_PLT32	RakNet::BitStream::WriteAlignedBytes(unsigned char const*, unsigned int)-0x4
  a6:	0f b6 d3             	movzbl %bl,%edx
  a9:	4c 89 f6             	mov    %r14,%rsi
  ac:	4c 89 ff             	mov    %r15,%rdi
  af:	e8 00 00 00 00       	call   b4 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0xb4>	b0: R_X86_64_PLT32	RakNet::BitStream::WriteAlignedBytes(unsigned char const*, unsigned int)-0x4
  b4:	4c 89 ff             	mov    %r15,%rdi
  b7:	e8 00 00 00 00       	call   bc <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0xbc>	b8: R_X86_64_PLT32	RakNet::BitStream::Write0()-0x4
  bc:	66 0f 6f 05 00 00 00 00 	movdqa 0x0(%rip),%xmm0        # c4 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0xc4>	c0: R_X86_64_PC32	.LC0-0x4
  c4:	31 c9                	xor    %ecx,%ecx
  c6:	c6 45 ba 00          	movb   $0x0,-0x46(%rbp)
  ca:	48 8d b5 60 ff ff ff 	lea    -0xa0(%rbp),%rsi
  d1:	48 c7 45 b0 0c 0c 00 00 	movq   $0xc0c,-0x50(%rbp)
  d9:	0f 29 85 60 ff ff ff 	movaps %xmm0,-0xa0(%rbp)
  e0:	66 0f 6f 05 00 00 00 00 	movdqa 0x0(%rip),%xmm0        # e8 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0xe8>	e4: R_X86_64_PC32	.LC1-0x4
  e8:	66 89 4d b8          	mov    %cx,-0x48(%rbp)
  ec:	0f 29 85 70 ff ff ff 	movaps %xmm0,-0x90(%rbp)
  f3:	66 0f 6f 05 00 00 00 00 	movdqa 0x0(%rip),%xmm0        # fb <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0xfb>	f7: R_X86_64_PC32	.LC2-0x4
  fb:	0f 29 45 80          	movaps %xmm0,-0x80(%rbp)
  ff:	66 0f 6f 05 00 00 00 00 	movdqa 0x0(%rip),%xmm0        # 107 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x107>	103: R_X86_64_PC32	.LC3-0x4
 107:	0f 29 45 90          	movaps %xmm0,-0x70(%rbp)
 10b:	0f 29 45 a0          	movaps %xmm0,-0x60(%rbp)
 10f:	41 81 fc 47 07 01 00 	cmp    $0x10747,%r12d
 116:	0f 86 ac 00 00 00    	jbe    1c8 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x1c8>
 11c:	ba 5b 00 00 00       	mov    $0x5b,%edx
 121:	4c 89 ff             	mov    %r15,%rdi
 124:	e8 00 00 00 00       	call   129 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x129>	125: R_X86_64_PLT32	RakNet::BitStream::WriteAlignedBytes(unsigned char const*, unsigned int)-0x4
 129:	49 8b 45 00          	mov    0x0(%r13),%rax
 12d:	48 8d 9d 00 fe ff ff 	lea    -0x200(%rbp),%rbx
 134:	48 89 df             	mov    %rbx,%rdi
 137:	4c 8b b0 b0 00 00 00 	mov    0xb0(%rax),%r14
 13e:	e8 00 00 00 00       	call   143 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x143>	13f: R_X86_64_PLT32	RakNet::RakNetGUID::RakNetGUID()-0x4
 143:	4c 8d a5 10 fe ff ff 	lea    -0x1f0(%rbp),%r12
 14a:	4c 89 e7             	mov    %r12,%rdi
 14d:	e8 00 00 00 00       	call   152 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x152>	14e: R_X86_64_PLT32	RakNet::SystemAddress::SystemAddress()-0x4
 152:	48 8b 05 00 00 00 00 	mov    0x0(%rip),%rax        # 159 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x159>	155: R_X86_64_PC32	.bss-0x4
 159:	48 8d 75 10          	lea    0x10(%rbp),%rsi
 15d:	4c 89 e7             	mov    %r12,%rdi
 160:	48 89 85 00 fe ff ff 	mov    %rax,-0x200(%rbp)
 167:	0f b7 05 00 00 00 00 	movzwl 0x0(%rip),%eax        # 16e <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x16e>	16a: R_X86_64_PC32	.bss+0x4
 16e:	66 89 85 08 fe ff ff 	mov    %ax,-0x1f8(%rbp)
 175:	e8 00 00 00 00       	call   17a <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x17a>	176: R_X86_64_PLT32	RakNet::SystemAddress::operator=(RakNet::SystemAddress const&)-0x4
 17a:	6a 00                	push   $0x0
 17c:	49 89 d9             	mov    %rbx,%r9
 17f:	45 31 c0             	xor    %r8d,%r8d
 182:	b9 02 00 00 00       	mov    $0x2,%ecx
 187:	6a 00                	push   $0x0
 189:	ba 01 00 00 00       	mov    $0x1,%edx
 18e:	4c 89 fe             	mov    %r15,%rsi
 191:	4c 89 ef             	mov    %r13,%rdi
 194:	41 ff d6             	call   *%r14
 197:	41 89 c4             	mov    %eax,%r12d
 19a:	4c 89 ff             	mov    %r15,%rdi
 19d:	58                   	pop    %rax
 19e:	5a                   	pop    %rdx
 19f:	e8 00 00 00 00       	call   1a4 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x1a4>	1a0: R_X86_64_PLT32	RakNet::BitStream::~BitStream()-0x4
 1a4:	48 8b 45 c8          	mov    -0x38(%rbp),%rax
 1a8:	64 48 33 04 25 28 00 00 00 	xor    %fs:0x28,%rax
 1b1:	75 27                	jne    1da <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x1da>
 1b3:	48 8d 65 d8          	lea    -0x28(%rbp),%rsp
 1b7:	44 89 e0             	mov    %r12d,%eax
 1ba:	5b                   	pop    %rbx
 1bb:	41 5c                	pop    %r12
 1bd:	41 5d                	pop    %r13
 1bf:	41 5e                	pop    %r14
 1c1:	41 5f                	pop    %r15
 1c3:	5d                   	pop    %rbp
 1c4:	c3                   	ret
 1c5:	0f 1f 00             	nopl   (%rax)
 1c8:	ba 53 00 00 00       	mov    $0x53,%edx
 1cd:	4c 89 ff             	mov    %r15,%rdi
 1d0:	e8 00 00 00 00       	call   1d5 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x1d5>	1d1: R_X86_64_PLT32	RakNet::BitStream::WriteAlignedBytes(unsigned char const*, unsigned int)-0x4
 1d5:	e9 4f ff ff ff       	jmp    129 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x129>
 1da:	e8 00 00 00 00       	call   1df <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int)+0x1df>	1db: R_X86_64_PLT32	__stack_chk_fail-0x4
 1df:	f3 0f 1e fa          	endbr64
 1e3:	49 89 c4             	mov    %rax,%r12
 1e6:	e9 00 00 00 00       	jmp    1eb <.LC3+0x1bb>	1e7: R_X86_64_PC32	.text.unlikely-0x4

Disassembly of section .text.unlikely:

0000000000000000 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int) [clone .cold]>:
   0:	4c 89 ff             	mov    %r15,%rdi
   3:	e8 00 00 00 00       	call   8 <ConnectAsVCMPClient(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int) [clone .cold]+0x8>	4: R_X86_64_PLT32	RakNet::BitStream::~BitStream()-0x4
   8:	4c 89 e7             	mov    %r12,%rdi
   b:	e8 00 00 00 00       	call   10 <RakNet::UNASSIGNED_SYSTEM_ADDRESS>	c: R_X86_64_PLT32	_Unwind_Resume-0x4

Disassembly of section .text.startup:

0000000000000000 <_GLOBAL__sub_I__Z19ConnectAsVCMPClientPN6RakNet16RakPeerInterfaceEPKchNS_13SystemAddressEj>:
   0:	f3 0f 1e fa          	endbr64
   4:	48 83 ec 08          	sub    $0x8,%rsp
   8:	48 8d 3d 00 00 00 00 	lea    0x0(%rip),%rdi        # f <_GLOBAL__sub_I__Z19ConnectAsVCMPClientPN6RakNet16RakPeerInterfaceEPKchNS_13SystemAddressEj+0xf>	b: R_X86_64_PC32	.bss+0xc
   f:	e8 00 00 00 00       	call   14 <_GLOBAL__sub_I__Z19ConnectAsVCMPClientPN6RakNet16RakPeerInterfaceEPKchNS_13SystemAddressEj+0x14>	10: R_X86_64_PLT32	RakNet::SystemAddress::SystemAddress()-0x4
  14:	b8 ff ff ff ff       	mov    $0xffffffff,%eax
  19:	48 c7 05 00 00 00 00 ff ff ff ff 	movq   $0xffffffffffffffff,0x0(%rip)        # 24 <_GLOBAL__sub_I__Z19ConnectAsVCMPClientPN6RakNet16RakPeerInterfaceEPKchNS_13SystemAddressEj+0x24>	1c: R_X86_64_PC32	.bss-0x8
  24:	66 89 05 00 00 00 00 	mov    %ax,0x0(%rip)        # 2b <_GLOBAL__sub_I__Z19ConnectAsVCMPClientPN6RakNet16RakPeerInterfaceEPKchNS_13SystemAddressEj+0x2b>	27: R_X86_64_PC32	.bss+0x4
  2b:	48 83 c4 08          	add    $0x8,%rsp
  2f:	c3                   	ret
