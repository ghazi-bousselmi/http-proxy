#include "MySocket.h"

CMySocket::CMySocket(void)
{
#ifdef WIN32
	if (m_WSAStarted == 0)
	{
		WSADATA wsaData;
		WORD wVersionRequested = MAKEWORD(2, 0);
		WSAStartup(wVersionRequested, &wsaData);		
		m_WSAStarted=1;
	}
#endif
	m_socket=-1;
}

CMySocket::~CMySocket(void)
{
	this->destroySocket();
}

	// will call destroySocket
bool CMySocket::createSocket(int socket_family, int socket_type, int protocol)
{
	int socket_;

	if((socket_ = socket(socket_family, socket_type, protocol)) < 0)
		return false;
	destroySocket();
	m_socket=socket_;
	onCreate();
	return true;
}

void CMySocket::destroySocket()
{
	if (m_socket>=0)
	{
		onBeforeDestroy();
#ifdef WIN32
		closesocket(m_socket);
#else
		close(m_socket);
#endif
		m_socket=-1;
		onAfterDestroy();
	}
}

const char * const CMySocket::getHostAddressByName(const char * const name)
{
	struct hostent * x=gethostbyname(name);
	if (x)
		if (x->h_length>0)
			return x->h_addr;
	return 0;
}