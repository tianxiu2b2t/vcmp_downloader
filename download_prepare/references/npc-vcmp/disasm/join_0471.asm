0000000000000340 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)>:
 340:	55                   	push   %rbp
 341:	48 89 e5             	mov    %rsp,%rbp
 344:	41 57                	push   %r15
 346:	41 56                	push   %r14
 348:	41 55                	push   %r13
 34a:	41 54                	push   %r12
 34c:	49 89 ff             	mov    %rdi,%r15
 34f:	53                   	push   %rbx
 350:	48 8d 9d 60 fe ff ff 	lea    -0x1a0(%rbp),%rbx
 357:	49 89 f6             	mov    %rsi,%r14
 35a:	41 89 cd             	mov    %ecx,%r13d
 35d:	45 89 cc             	mov    %r9d,%r12d
 360:	48 81 ec 28 02 00 00 	sub    $0x228,%rsp
 367:	48 89 df             	mov    %rbx,%rdi
 36a:	44 88 85 cc fd ff ff 	mov    %r8b,-0x234(%rbp)
 371:	64 48 8b 04 25 28 00 00 00 	mov    %fs:0x28,%rax
 37a:	48 89 45 c8          	mov    %rax,-0x38(%rbp)
 37e:	31 c0                	xor    %eax,%eax
 380:	e8 00 00 00 00       	call   385 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x45>	381: R_X86_64_PLT32	RakNet::BitStream::BitStream()-0x4
 385:	48 8d b5 cc fd ff ff 	lea    -0x234(%rbp),%rsi
 38c:	b9 01 00 00 00       	mov    $0x1,%ecx
 391:	ba 08 00 00 00       	mov    $0x8,%edx
 396:	48 89 df             	mov    %rbx,%rdi
 399:	e8 00 00 00 00       	call   39e <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x5e>	39a: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 39e:	44 89 e8             	mov    %r13d,%eax
 3a1:	d1 e8                	shr    $1,%eax
 3a3:	89 85 10 fe ff ff    	mov    %eax,-0x1f0(%rbp)
 3a9:	e8 00 00 00 00       	call   3ae <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x6e>	3aa: R_X86_64_PLT32	RakNet::BitStream::IsNetworkOrderInternal()-0x4
 3ae:	84 c0                	test   %al,%al
 3b0:	0f 84 82 02 00 00    	je     638 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x2f8>
 3b6:	48 8d 85 10 fe ff ff 	lea    -0x1f0(%rbp),%rax
 3bd:	b9 01 00 00 00       	mov    $0x1,%ecx
 3c2:	ba 20 00 00 00       	mov    $0x20,%edx
 3c7:	48 89 df             	mov    %rbx,%rdi
 3ca:	48 89 c6             	mov    %rax,%rsi
 3cd:	48 89 85 c0 fd ff ff 	mov    %rax,-0x240(%rbp)
 3d4:	e8 00 00 00 00       	call   3d9 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x99>	3d5: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 3d9:	41 83 e5 01          	and    $0x1,%r13d
 3dd:	0f 84 15 02 00 00    	je     5f8 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x2b8>
 3e3:	48 8d 75 82          	lea    -0x7e(%rbp),%rsi
 3e7:	31 c9                	xor    %ecx,%ecx
 3e9:	ba 01 00 00 00       	mov    $0x1,%edx
 3ee:	48 89 df             	mov    %rbx,%rdi
 3f1:	c6 45 82 80          	movb   $0x80,-0x7e(%rbp)
 3f5:	e8 00 00 00 00       	call   3fa <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0xba>	3f6: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 3fa:	44 89 e0             	mov    %r12d,%eax
 3fd:	d1 e8                	shr    $1,%eax
 3ff:	89 85 10 fe ff ff    	mov    %eax,-0x1f0(%rbp)
 405:	e8 00 00 00 00       	call   40a <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0xca>	406: R_X86_64_PLT32	RakNet::BitStream::IsNetworkOrderInternal()-0x4
 40a:	84 c0                	test   %al,%al
 40c:	0f 84 6e 02 00 00    	je     680 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x340>
 412:	48 8b b5 c0 fd ff ff 	mov    -0x240(%rbp),%rsi
 419:	b9 01 00 00 00       	mov    $0x1,%ecx
 41e:	ba 20 00 00 00       	mov    $0x20,%edx
 423:	48 89 df             	mov    %rbx,%rdi
 426:	e8 00 00 00 00       	call   42b <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0xeb>	427: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 42b:	41 83 e4 01          	and    $0x1,%r12d
 42f:	0f 84 e3 01 00 00    	je     618 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x2d8>
 435:	48 8d 75 84          	lea    -0x7c(%rbp),%rsi
 439:	31 c9                	xor    %ecx,%ecx
 43b:	ba 01 00 00 00       	mov    $0x1,%edx
 440:	48 89 df             	mov    %rbx,%rdi
 443:	c6 45 84 80          	movb   $0x80,-0x7c(%rbp)
 447:	e8 00 00 00 00       	call   44c <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x10c>	448: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 44c:	4c 8d ad d0 fd ff ff 	lea    -0x230(%rbp),%r13
 453:	4c 89 ef             	mov    %r13,%rdi
 456:	e8 00 00 00 00       	call   45b <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x11b>	457: R_X86_64_PLT32	RakNet::StringCompressor::StringCompressor()-0x4
 45b:	45 31 c0             	xor    %r8d,%r8d
 45e:	48 89 d9             	mov    %rbx,%rcx
 461:	31 d2                	xor    %edx,%edx
 463:	4c 89 f6             	mov    %r14,%rsi
 466:	4c 89 ef             	mov    %r13,%rdi
 469:	e8 00 00 00 00       	call   46e <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x12e>	46a: R_X86_64_PLT32	RakNet::StringCompressor::EncodeString(char const*, int, RakNet::BitStream*, unsigned char)-0x4
 46e:	48 8b b5 c0 fd ff ff 	mov    -0x240(%rbp),%rsi
 475:	b9 01 00 00 00       	mov    $0x1,%ecx
 47a:	ba 08 00 00 00       	mov    $0x8,%edx
 47f:	48 89 df             	mov    %rbx,%rdi
 482:	c6 85 10 fe ff ff f0 	movb   $0xf0,-0x1f0(%rbp)
 489:	e8 00 00 00 00       	call   48e <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x14e>	48a: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 48e:	48 8d 75 86          	lea    -0x7a(%rbp),%rsi
 492:	31 c9                	xor    %ecx,%ecx
 494:	ba 01 00 00 00       	mov    $0x1,%edx
 499:	48 89 df             	mov    %rbx,%rdi
 49c:	c6 45 86 80          	movb   $0x80,-0x7a(%rbp)
 4a0:	e8 00 00 00 00       	call   4a5 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x165>	4a1: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 4a5:	4c 8d b5 f0 fd ff ff 	lea    -0x210(%rbp),%r14
 4ac:	4c 89 f7             	mov    %r14,%rdi
 4af:	e8 00 00 00 00       	call   4b4 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x174>	4b0: R_X86_64_PLT32	RakNet::StringCompressor::StringCompressor()-0x4
 4b4:	4c 8d 65 90          	lea    -0x70(%rbp),%r12
 4b8:	66 0f 6f 05 00 00 00 00 	movdqa 0x0(%rip),%xmm0        # 4c0 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x180>	4bc: R_X86_64_PC32	.LC0-0x4
 4c0:	48 b8 30 30 30 30 30 30 30 30 	movabs $0x3030303030303030,%rax
 4ca:	45 31 c0             	xor    %r8d,%r8d
 4cd:	48 89 d9             	mov    %rbx,%rcx
 4d0:	31 d2                	xor    %edx,%edx
 4d2:	4c 89 e6             	mov    %r12,%rsi
 4d5:	4c 89 f7             	mov    %r14,%rdi
 4d8:	48 89 45 b0          	mov    %rax,-0x50(%rbp)
 4dc:	c6 45 b8 00          	movb   $0x0,-0x48(%rbp)
 4e0:	0f 29 45 90          	movaps %xmm0,-0x70(%rbp)
 4e4:	c6 45 b7 31          	movb   $0x31,-0x49(%rbp)
 4e8:	0f 29 45 a0          	movaps %xmm0,-0x60(%rbp)
 4ec:	e8 00 00 00 00       	call   4f1 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x1b1>	4ed: R_X86_64_PLT32	RakNet::StringCompressor::EncodeString(char const*, int, RakNet::BitStream*, unsigned char)-0x4
 4f1:	48 8d 75 87          	lea    -0x79(%rbp),%rsi
 4f5:	31 c9                	xor    %ecx,%ecx
 4f7:	ba 01 00 00 00       	mov    $0x1,%edx
 4fc:	48 89 df             	mov    %rbx,%rdi
 4ff:	c6 45 87 80          	movb   $0x80,-0x79(%rbp)
 503:	e8 00 00 00 00       	call   508 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x1c8>	504: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 508:	48 8b bd c0 fd ff ff 	mov    -0x240(%rbp),%rdi
 50f:	c6 45 b7 30          	movb   $0x30,-0x49(%rbp)
 513:	e8 00 00 00 00       	call   518 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x1d8>	514: R_X86_64_PLT32	RakNet::StringCompressor::StringCompressor()-0x4
 518:	48 8b bd c0 fd ff ff 	mov    -0x240(%rbp),%rdi
 51f:	45 31 c0             	xor    %r8d,%r8d
 522:	48 89 d9             	mov    %rbx,%rcx
 525:	31 d2                	xor    %edx,%edx
 527:	4c 89 e6             	mov    %r12,%rsi
 52a:	e8 00 00 00 00       	call   52f <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x1ef>	52b: R_X86_64_PLT32	RakNet::StringCompressor::EncodeString(char const*, int, RakNet::BitStream*, unsigned char)-0x4
 52f:	49 8b 07             	mov    (%r15),%rax
 532:	4c 8d a5 30 fe ff ff 	lea    -0x1d0(%rbp),%r12
 539:	4c 89 e7             	mov    %r12,%rdi
 53c:	48 8b 80 b0 00 00 00 	mov    0xb0(%rax),%rax
 543:	48 89 85 b8 fd ff ff 	mov    %rax,-0x248(%rbp)
 54a:	e8 00 00 00 00       	call   54f <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x20f>	54b: R_X86_64_PLT32	RakNet::RakNetGUID::RakNetGUID()-0x4
 54f:	49 8d 7c 24 10       	lea    0x10(%r12),%rdi
 554:	e8 00 00 00 00       	call   559 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x219>	555: R_X86_64_PLT32	RakNet::SystemAddress::SystemAddress()-0x4
 559:	48 8b 05 00 00 00 00 	mov    0x0(%rip),%rax        # 560 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x220>	55c: R_X86_64_PC32	.bss-0x4
 560:	49 8d 7c 24 10       	lea    0x10(%r12),%rdi
 565:	48 8d 75 10          	lea    0x10(%rbp),%rsi
 569:	48 89 85 30 fe ff ff 	mov    %rax,-0x1d0(%rbp)
 570:	0f b7 05 00 00 00 00 	movzwl 0x0(%rip),%eax        # 577 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x237>	573: R_X86_64_PC32	.bss+0x4
 577:	66 89 85 38 fe ff ff 	mov    %ax,-0x1c8(%rbp)
 57e:	e8 00 00 00 00       	call   583 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x243>	57f: R_X86_64_PLT32	RakNet::SystemAddress::operator=(RakNet::SystemAddress const&)-0x4
 583:	6a 00                	push   $0x0
 585:	4d 89 e1             	mov    %r12,%r9
 588:	6a 00                	push   $0x0
 58a:	45 31 c0             	xor    %r8d,%r8d
 58d:	b9 02 00 00 00       	mov    $0x2,%ecx
 592:	31 d2                	xor    %edx,%edx
 594:	48 89 de             	mov    %rbx,%rsi
 597:	4c 89 ff             	mov    %r15,%rdi
 59a:	48 8b 85 b8 fd ff ff 	mov    -0x248(%rbp),%rax
 5a1:	ff d0                	call   *%rax
 5a3:	41 89 c4             	mov    %eax,%r12d
 5a6:	48 8b bd c0 fd ff ff 	mov    -0x240(%rbp),%rdi
 5ad:	58                   	pop    %rax
 5ae:	5a                   	pop    %rdx
 5af:	e8 00 00 00 00       	call   5b4 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x274>	5b0: R_X86_64_PLT32	RakNet::StringCompressor::~StringCompressor()-0x4
 5b4:	4c 89 f7             	mov    %r14,%rdi
 5b7:	e8 00 00 00 00       	call   5bc <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x27c>	5b8: R_X86_64_PLT32	RakNet::StringCompressor::~StringCompressor()-0x4
 5bc:	4c 89 ef             	mov    %r13,%rdi
 5bf:	e8 00 00 00 00       	call   5c4 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x284>	5c0: R_X86_64_PLT32	RakNet::StringCompressor::~StringCompressor()-0x4
 5c4:	48 89 df             	mov    %rbx,%rdi
 5c7:	e8 00 00 00 00       	call   5cc <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x28c>	5c8: R_X86_64_PLT32	RakNet::BitStream::~BitStream()-0x4
 5cc:	48 8b 55 c8          	mov    -0x38(%rbp),%rdx
 5d0:	64 48 33 14 25 28 00 00 00 	xor    %fs:0x28,%rdx
 5d9:	44 89 e0             	mov    %r12d,%eax
 5dc:	0f 85 d0 00 00 00    	jne    6b2 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x372>
 5e2:	48 8d 65 d8          	lea    -0x28(%rbp),%rsp
 5e6:	5b                   	pop    %rbx
 5e7:	41 5c                	pop    %r12
 5e9:	41 5d                	pop    %r13
 5eb:	41 5e                	pop    %r14
 5ed:	41 5f                	pop    %r15
 5ef:	5d                   	pop    %rbp
 5f0:	c3                   	ret
 5f1:	0f 1f 80 00 00 00 00 	nopl   0x0(%rax)
 5f8:	48 8d 75 83          	lea    -0x7d(%rbp),%rsi
 5fc:	31 c9                	xor    %ecx,%ecx
 5fe:	ba 01 00 00 00       	mov    $0x1,%edx
 603:	48 89 df             	mov    %rbx,%rdi
 606:	c6 45 83 00          	movb   $0x0,-0x7d(%rbp)
 60a:	e8 00 00 00 00       	call   60f <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x2cf>	60b: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 60f:	e9 e6 fd ff ff       	jmp    3fa <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0xba>
 614:	0f 1f 40 00          	nopl   0x0(%rax)
 618:	48 8d 75 85          	lea    -0x7b(%rbp),%rsi
 61c:	31 c9                	xor    %ecx,%ecx
 61e:	ba 01 00 00 00       	mov    $0x1,%edx
 623:	48 89 df             	mov    %rbx,%rdi
 626:	c6 45 85 00          	movb   $0x0,-0x7b(%rbp)
 62a:	e8 00 00 00 00       	call   62f <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x2ef>	62b: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 62f:	e9 18 fe ff ff       	jmp    44c <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x10c>
 634:	0f 1f 40 00          	nopl   0x0(%rax)
 638:	48 8d 45 88          	lea    -0x78(%rbp),%rax
 63c:	48 8d bd 10 fe ff ff 	lea    -0x1f0(%rbp),%rdi
 643:	ba 04 00 00 00       	mov    $0x4,%edx
 648:	48 89 c6             	mov    %rax,%rsi
 64b:	48 89 bd c0 fd ff ff 	mov    %rdi,-0x240(%rbp)
 652:	48 89 85 b8 fd ff ff 	mov    %rax,-0x248(%rbp)
 659:	e8 00 00 00 00       	call   65e <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x31e>	65a: R_X86_64_PLT32	RakNet::BitStream::ReverseBytes(unsigned char*, unsigned char*, unsigned int)-0x4
 65e:	48 8b b5 b8 fd ff ff 	mov    -0x248(%rbp),%rsi
 665:	b9 01 00 00 00       	mov    $0x1,%ecx
 66a:	ba 20 00 00 00       	mov    $0x20,%edx
 66f:	48 89 df             	mov    %rbx,%rdi
 672:	e8 00 00 00 00       	call   677 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x337>	673: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 677:	e9 5d fd ff ff       	jmp    3d9 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x99>
 67c:	0f 1f 40 00          	nopl   0x0(%rax)
 680:	4c 8d 6d 8c          	lea    -0x74(%rbp),%r13
 684:	48 8b bd c0 fd ff ff 	mov    -0x240(%rbp),%rdi
 68b:	ba 04 00 00 00       	mov    $0x4,%edx
 690:	4c 89 ee             	mov    %r13,%rsi
 693:	e8 00 00 00 00       	call   698 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x358>	694: R_X86_64_PLT32	RakNet::BitStream::ReverseBytes(unsigned char*, unsigned char*, unsigned int)-0x4
 698:	b9 01 00 00 00       	mov    $0x1,%ecx
 69d:	ba 20 00 00 00       	mov    $0x20,%edx
 6a2:	4c 89 ee             	mov    %r13,%rsi
 6a5:	48 89 df             	mov    %rbx,%rdi
 6a8:	e8 00 00 00 00       	call   6ad <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x36d>	6a9: R_X86_64_PLT32	RakNet::BitStream::WriteBits(unsigned char const*, unsigned int, bool)-0x4
 6ad:	e9 79 fd ff ff       	jmp    42b <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0xeb>
 6b2:	e8 00 00 00 00       	call   6b7 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x377>	6b3: R_X86_64_PLT32	__stack_chk_fail-0x4
 6b7:	49 89 c7             	mov    %rax,%r15
 6ba:	4c 89 ef             	mov    %r13,%rdi
 6bd:	e8 00 00 00 00       	call   6c2 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x382>	6be: R_X86_64_PLT32	RakNet::StringCompressor::~StringCompressor()-0x4
 6c2:	48 89 df             	mov    %rbx,%rdi
 6c5:	e8 00 00 00 00       	call   6ca <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x38a>	6c6: R_X86_64_PLT32	RakNet::BitStream::~BitStream()-0x4
 6ca:	4c 89 ff             	mov    %r15,%rdi
 6cd:	e8 00 00 00 00       	call   6d2 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x392>	6ce: R_X86_64_PLT32	_Unwind_Resume-0x4
 6d2:	49 89 c7             	mov    %rax,%r15
 6d5:	eb eb                	jmp    6c2 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x382>
 6d7:	48 8b bd c0 fd ff ff 	mov    -0x240(%rbp),%rdi
 6de:	49 89 c4             	mov    %rax,%r12
 6e1:	4d 89 e7             	mov    %r12,%r15
 6e4:	e8 00 00 00 00       	call   6e9 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x3a9>	6e5: R_X86_64_PLT32	RakNet::StringCompressor::~StringCompressor()-0x4
 6e9:	4c 89 f7             	mov    %r14,%rdi
 6ec:	e8 00 00 00 00       	call   6f1 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x3b1>	6ed: R_X86_64_PLT32	RakNet::StringCompressor::~StringCompressor()-0x4
 6f1:	eb c7                	jmp    6ba <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x37a>
 6f3:	49 89 c7             	mov    %rax,%r15
 6f6:	eb f1                	jmp    6e9 <ConnectAsVCMPClient3(RakNet::RakPeerInterface*, char const*, unsigned char, RakNet::SystemAddress, unsigned int, unsigned char, unsigned int)+0x3a9>

