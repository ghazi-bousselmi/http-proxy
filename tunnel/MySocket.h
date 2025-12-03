#pragma once

#ifdef WIN32
	static int m_WSAStarted = 0;
#endif

#ifdef WIN32

#include <windows.h>
#include <stdlib.h>
#include <stdio.h>
#include <winsock.h>

#else

#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <arpa/inet.h>
#include <string.h>

#endif

class CMySocket
{

protected:
	int m_socket;
	struct sockaddr_in m_sockaddr;

	virtual void onBeforeDestroy() {};

public:
	CMySocket(void);
	virtual ~CMySocket(void);

	int getSocket() {return m_socket;}
	struct sockaddr_in getSockAddr() { return m_sockaddr;}
	
	//bool isConnected() { return m_connected;}
	bool isCreated()   { return m_socket>=0;}

	bool createSocket() {return this->createSocket(AF_INET, SOCK_STREAM, 0);}
	// will call destroySocket
	bool createSocket(int socket_family, int socket_type, int protocol);

	void destroySocket();

	virtual void onCreate()  {};
	virtual void onAfterDestroy() {};

	//utility
	const char * const getHostAddressByName(const char * const name);
};
