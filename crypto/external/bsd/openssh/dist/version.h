/*	$NetBSD: version.h,v 1.56 2026/12/28 17:04:44 christos Exp $	*/
/* $OpenBSD: version.h,v 1.112 2026/12/28 12:28:09 djm Exp $ */

#define __OPENSSH_VERSION	"OpenSSH_10.7"
#define __NETBSDSSH_VERSION	"NetBSD_Secure_Shell-20261228"
#define SSH_HPN         "-hpn13v14"
#define SSH_LPK		"-lpk"
/*
 * it is important to retain OpenSSH version identification part, it is
 * used for bug compatibility operation.  present NetBSD SSH version as comment
 */
#define SSH_VERSION	__OPENSSH_VERSION " " __NETBSDSSH_VERSION SSH_HPN SSH_LPK
#define SSH_RELEASE	SSH_VERSION
