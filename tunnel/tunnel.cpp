// tunnel.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"
#include "MyTunnel.h"

#ifndef WIN32
#define _tmain main
#endif


int parseInt(_TCHAR* s)
{
	while(*s<=' ') s++;
	if (!*s) return 0;

	int i=0;
	int sign=1;

	while (*s=='-' || *s=='+') { if (*s=='-') sign=-1; s++; }
	while (*s>='0' && *s<='9') { i+=i*10+(*s-'0'); }

	return i*sign;
}

char * _TCHAR_2_char(_TCHAR* s)
{
	int l=0;
	{
		_TCHAR * ss=s;
		while (*ss!=0) { ss++; l++;}
	}

	char * res=(char*)malloc(1+l);
	
	{
		char * ss=res;
		while (*s!=0) { *ss=(char)*s; s++;ss++;}
	}
	return res;
}

int _tmain(int argc, _TCHAR* argv[])
{
	CMyTunnel * t=new CMyTunnel();
	if (argc!=5)
	{
		printf("Usage: Tunnel <listeningAdress> <listeningPort> <remoteAddress> <remotePort>\n");
		printf("   \n");
		printf("    makes a socket tunnel from the host <listeningAdress>:<listeningPort>\n");
		printf("    to the host <remoteAddress>:<remotePort>\n");
		printf("    The adress can be an IP adress or a hostname, ex. 127.0.0.1 or www.google.fr\n");
		printf("		don't put HTTP:// with the host\n");
		exit(-1);
	}
	int p1=parseInt((argv[2]));
	if (p1<0 ||p1>65535)
	{
		printf("Invalid port %i\n");
		exit(-1);
	}
	int p2=parseInt((argv[2]));
	if (p2<0 ||p2>65535)
	{
		printf("Invalid port %i\n");
		exit(-1);
	}

	bool b=t->start(_TCHAR_2_char(argv[1]),p1,_TCHAR_2_char(argv[3]),p2);
	while(1)
	{
		Sleep(65000);
	}
	return 0;
}

