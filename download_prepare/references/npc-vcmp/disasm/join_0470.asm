0000000000000000 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)>:
   0:	55                   	push   %rbp
   1:	48 89 e5             	mov    %rsp,%rbp
   4:	41 57                	push   %r15
   6:	41 56                	push   %r14
   8:	41 55                	push   %r13
   a:	41 54                	push   %r12
   c:	49 89 fd             	mov    %rdi,%r13
   f:	53                   	push   %rbx
  10:	49 89 f6             	mov    %rsi,%r14
  13:	89 cb                	mov    %ecx,%ebx
  15:	48 81 ec 88 01 00 00 	sub    $0x188,%rsp
  1c:	88 95 5c fe ff ff    	mov    %dl,-0x1a4(%rbp)
  22:	44 88 85 58 fe ff ff 	mov    %r8b,-0x1a8(%rbp)
  29:	64 48 8b 04 25 28 00 00 00 	mov    %fs:0x28,%rax
  32:	48 89 45 c8          	mov    %rax,-0x38(%rbp)
  36:	31 c0                	xor    %eax,%eax
  38:	48 8d 85 a0 fe ff ff 	lea    -0x160(%rbp),%rax
  3f:	48 89 c7             	mov    %rax,%rdi
  42:	49 89 c7             	mov    %rax,%r15
  45:	e8 00 00 00 00       	call   4a <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x4a>	46: R_X86_64_PLT32	RakNet::BitStream::BitStream()-0x4
  4a:	48 8d b5 58 fe ff ff 	lea    -0x1a8(%rbp),%rsi
  51:	b9 01 00 00 00       	mov    $0x1,%ecx
  56:	ba 08 00 00 00       	mov    $0x8,%edx
  5b:	4c 89 ff             	mov    %r15,%rdi
  5e:	4c 89 bd 50 fe ff ff 	mov    %r15,-0x1b0(%rbp)
  65:	e8 00 00 00 00       	call   6a <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x6a>	66: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
  6a:	c7 85 6c fe ff ff 32 c5 0d 03 	movl   $0x30dc532,-0x194(%rbp)
  74:	e8 00 00 00 00       	call   79 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x79>	75: R_X86_64_PLT32	RakNet::BitStream::IsNetworkOrderInternal()-0x4
  79:	84 c0                	test   %al,%al
  7b:	0f 84 2f 02 00 00    	je     2b0 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x2b0>
  81:	4c 8d a5 6c fe ff ff 	lea    -0x194(%rbp),%r12
  88:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
  8f:	b9 01 00 00 00       	mov    $0x1,%ecx
  94:	ba 20 00 00 00       	mov    $0x20,%edx
  99:	4c 89 e6             	mov    %r12,%rsi
  9c:	e8 00 00 00 00       	call   a1 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0xa1>	9d: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
  a1:	89 9d 6c fe ff ff    	mov    %ebx,-0x194(%rbp)
  a7:	e8 00 00 00 00       	call   ac <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0xac>	a8: R_X86_64_PLT32	RakNet::BitStream::IsNetworkOrderInternal()-0x4
  ac:	84 c0                	test   %al,%al
  ae:	0f 84 3c 02 00 00    	je     2f0 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x2f0>
  b4:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
  bb:	b9 01 00 00 00       	mov    $0x1,%ecx
  c0:	ba 20 00 00 00       	mov    $0x20,%edx
  c5:	4c 89 e6             	mov    %r12,%rsi
  c8:	e8 00 00 00 00       	call   cd <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0xcd>	c9: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
  cd:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
  d4:	48 8d b5 5c fe ff ff 	lea    -0x1a4(%rbp),%rsi
  db:	b9 01 00 00 00       	mov    $0x1,%ecx
  e0:	ba 08 00 00 00       	mov    $0x8,%edx
  e5:	e8 00 00 00 00       	call   ea <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0xea>	e6: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
  ea:	80 bd 5c fe ff ff 00 	cmpb   $0x0,-0x1a4(%rbp)
  f1:	74 2c                	je     11f <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x11f>
  f3:	31 db                	xor    %ebx,%ebx
  f5:	0f 1f 00             	nopl   (%rax)
  f8:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
  ff:	0f b6 f3             	movzbl %bl,%esi
 102:	b9 01 00 00 00       	mov    $0x1,%ecx
 107:	4c 01 f6             	add    %r14,%rsi
 10a:	ba 08 00 00 00       	mov    $0x8,%edx
 10f:	e8 00 00 00 00       	call   114 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x114>	110: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 114:	83 c3 01             	add    $0x1,%ebx
 117:	38 9d 5c fe ff ff    	cmp    %bl,-0x1a4(%rbp)
 11d:	77 d9                	ja     f8 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0xf8>
 11f:	48 8b 9d 50 fe ff ff 	mov    -0x1b0(%rbp),%rbx
 126:	b9 01 00 00 00       	mov    $0x1,%ecx
 12b:	ba 08 00 00 00       	mov    $0x8,%edx
 130:	4c 89 e6             	mov    %r12,%rsi
 133:	c6 85 6c fe ff ff 00 	movb   $0x0,-0x194(%rbp)
 13a:	48 89 df             	mov    %rbx,%rdi
 13d:	e8 00 00 00 00       	call   142 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x142>	13e: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 142:	b9 01 00 00 00       	mov    $0x1,%ecx
 147:	ba 08 00 00 00       	mov    $0x8,%edx
 14c:	4c 89 e6             	mov    %r12,%rsi
 14f:	48 89 df             	mov    %rbx,%rdi
 152:	c6 85 6c fe ff ff 94 	movb   $0x94,-0x194(%rbp)
 159:	e8 00 00 00 00       	call   15e <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x15e>	15a: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 15e:	bb 28 00 00 00       	mov    $0x28,%ebx
 163:	0f 1f 44 00 00       	nopl   0x0(%rax,%rax,1)
 168:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
 16f:	b9 01 00 00 00       	mov    $0x1,%ecx
 174:	ba 08 00 00 00       	mov    $0x8,%edx
 179:	4c 89 e6             	mov    %r12,%rsi
 17c:	c6 85 6c fe ff ff 18 	movb   $0x18,-0x194(%rbp)
 183:	e8 00 00 00 00       	call   188 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x188>	184: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 188:	80 eb 01             	sub    $0x1,%bl
 18b:	75 db                	jne    168 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x168>
 18d:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
 194:	b9 01 00 00 00       	mov    $0x1,%ecx
 199:	ba 08 00 00 00       	mov    $0x8,%edx
 19e:	4c 89 e6             	mov    %r12,%rsi
 1a1:	c6 85 6c fe ff ff ca 	movb   $0xca,-0x194(%rbp)
 1a8:	e8 00 00 00 00       	call   1ad <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x1ad>	1a9: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 1ad:	bb 28 00 00 00       	mov    $0x28,%ebx
 1b2:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
 1b8:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
 1bf:	b9 01 00 00 00       	mov    $0x1,%ecx
 1c4:	ba 08 00 00 00       	mov    $0x8,%edx
 1c9:	4c 89 e6             	mov    %r12,%rsi
 1cc:	c6 85 6c fe ff ff 0c 	movb   $0xc,-0x194(%rbp)
 1d3:	e8 00 00 00 00       	call   1d8 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x1d8>	1d4: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 1d8:	80 eb 01             	sub    $0x1,%bl
 1db:	75 db                	jne    1b8 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x1b8>
 1dd:	bb 09 00 00 00       	mov    $0x9,%ebx
 1e2:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
 1e8:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
 1ef:	b9 01 00 00 00       	mov    $0x1,%ecx
 1f4:	ba 08 00 00 00       	mov    $0x8,%edx
 1f9:	4c 89 e6             	mov    %r12,%rsi
 1fc:	c6 85 6c fe ff ff 00 	movb   $0x0,-0x194(%rbp)
 203:	e8 00 00 00 00       	call   208 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x208>	204: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 208:	80 eb 01             	sub    $0x1,%bl
 20b:	75 db                	jne    1e8 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x1e8>
 20d:	49 8b 45 00          	mov    0x0(%r13),%rax
 211:	48 8d 9d 70 fe ff ff 	lea    -0x190(%rbp),%rbx
 218:	48 89 df             	mov    %rbx,%rdi
 21b:	4c 8b a0 b0 00 00 00 	mov    0xb0(%rax),%r12
 222:	e8 00 00 00 00       	call   227 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x227>	223: R_X86_64_PLT32	RakNet::RakNetGUID::RakNetGUID()-0x4
 227:	48 8d 7b 10          	lea    0x10(%rbx),%rdi
 22b:	e8 00 00 00 00       	call   230 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x230>	22c: R_X86_64_PLT32	RakNet::SystemAddress::SystemAddress()-0x4
 230:	48 8b 05 00 00 00 00 	mov    0x0(%rip),%rax        # 237 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x237>	233: R_X86_64_PC32	.bss-0x4
 237:	48 8d 7b 10          	lea    0x10(%rbx),%rdi
 23b:	48 8d 75 10          	lea    0x10(%rbp),%rsi
 23f:	48 89 85 70 fe ff ff 	mov    %rax,-0x190(%rbp)
 246:	0f b7 05 00 00 00 00 	movzwl 0x0(%rip),%eax        # 24d <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x24d>	249: R_X86_64_PC32	.bss+0x4
 24d:	66 89 85 78 fe ff ff 	mov    %ax,-0x188(%rbp)
 254:	e8 00 00 00 00       	call   259 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x259>	255: R_X86_64_PLT32	RakNet::SystemAddress::operator=(RakNet::SystemAddress const&)-0x4
 259:	4c 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%r15
 260:	6a 00                	push   $0x0
 262:	49 89 d9             	mov    %rbx,%r9
 265:	6a 00                	push   $0x0
 267:	45 31 c0             	xor    %r8d,%r8d
 26a:	b9 02 00 00 00       	mov    $0x2,%ecx
 26f:	31 d2                	xor    %edx,%edx
 271:	4c 89 ef             	mov    %r13,%rdi
 274:	4c 89 fe             	mov    %r15,%rsi
 277:	41 ff d4             	call   *%r12
 27a:	89 c3                	mov    %eax,%ebx
 27c:	4c 89 ff             	mov    %r15,%rdi
 27f:	58                   	pop    %rax
 280:	5a                   	pop    %rdx
 281:	e8 00 00 00 00       	call   286 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x286>	282: R_X86_64_PLT32	RakNet::BitStream::~BitStream()-0x4
 286:	48 8b 4d c8          	mov    -0x38(%rbp),%rcx
 28a:	64 48 33 0c 25 28 00 00 00 	xor    %fs:0x28,%rcx
 293:	89 d8                	mov    %ebx,%eax
 295:	0f 85 9e 00 00 00    	jne    339 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x339>
 29b:	48 8d 65 d8          	lea    -0x28(%rbp),%rsp
 29f:	5b                   	pop    %rbx
 2a0:	41 5c                	pop    %r12
 2a2:	41 5d                	pop    %r13
 2a4:	41 5e                	pop    %r14
 2a6:	41 5f                	pop    %r15
 2a8:	5d                   	pop    %rbp
 2a9:	c3                   	ret
 2aa:	66 0f 1f 44 00 00    	nopw   0x0(%rax,%rax,1)
 2b0:	4c 8d 7d c0          	lea    -0x40(%rbp),%r15
 2b4:	4c 8d a5 6c fe ff ff 	lea    -0x194(%rbp),%r12
 2bb:	ba 04 00 00 00       	mov    $0x4,%edx
 2c0:	4c 89 fe             	mov    %r15,%rsi
 2c3:	4c 89 e7             	mov    %r12,%rdi
 2c6:	e8 00 00 00 00       	call   2cb <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x2cb>	2c7: R_X86_64_PLT32	RakNet::BitStream::ReverseBytes(unsigned char*, unsigned char*, unsigned int)-0x4
 2cb:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
 2d2:	b9 01 00 00 00       	mov    $0x1,%ecx
 2d7:	ba 20 00 00 00       	mov    $0x20,%edx
 2dc:	4c 89 fe             	mov    %r15,%rsi
 2df:	e8 00 00 00 00       	call   2e4 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x2e4>	2e0: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 2e4:	e9 b8 fd ff ff       	jmp    a1 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0xa1>
 2e9:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
 2f0:	48 8d 5d c4          	lea    -0x3c(%rbp),%rbx
 2f4:	ba 04 00 00 00       	mov    $0x4,%edx
 2f9:	4c 89 e7             	mov    %r12,%rdi
 2fc:	48 89 de             	mov    %rbx,%rsi
 2ff:	e8 00 00 00 00       	call   304 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x304>	300: R_X86_64_PLT32	RakNet::BitStream::ReverseBytes(unsigned char*, unsigned char*, unsigned int)-0x4
 304:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
 30b:	b9 01 00 00 00       	mov    $0x1,%ecx
 310:	ba 20 00 00 00       	mov    $0x20,%edx
 315:	48 89 de             	mov    %rbx,%rsi
 318:	e8 00 00 00 00       	call   31d <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x31d>	319: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 31d:	e9 ab fd ff ff       	jmp    cd <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0xcd>
 322:	48 8b bd 50 fe ff ff 	mov    -0x1b0(%rbp),%rdi
 329:	48 89 c3             	mov    %rax,%rbx
 32c:	e8 00 00 00 00       	call   331 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x331>	32d: R_X86_64_PLT32	RakNet::BitStream::~BitStream()-0x4
 331:	48 89 df             	mov    %rbx,%rdi
 334:	e8 00 00 00 00       	call   339 <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x339>	335: R_X86_64_PLT32	_Unwind_Resume-0x4
 339:	e8 00 00 00 00       	call   33e <ConnectAsVCMPClient2(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char)+0x33e>	33a: R_X86_64_PLT32	__stack_chk_fail-0x4
 33e:	66 90                	xchg   %ax,%ax

