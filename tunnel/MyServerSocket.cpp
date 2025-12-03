#include "MyServerSocket.h"

CMyServerSocket::CMyServerSocket(void)
{
	m_listening=false;
	m_bound=false;
}

CMyServerSocket::~CMyServerSocket(void)
{
	stopListen();
}

bool CMyServerSocket::bind(int family, unsigned short int port, const char * const address)
{
	if (!isCreated())
		return false;
	if (isBound()) 
		return false;
	

	struct sockaddr_in sockaddr_server;
	sockaddr_server.sin_family = family;
	sockaddr_server.sin_port = htons(port);
	sockaddr_server.sin_addr.s_addr = inet_addr(address);
	
	if(::bind(m_socket, (struct sockaddr*)&sockaddr_server, sizeof(sockaddr_server)) < 0)
		return false;

	m_bound=true;
	onBound();
	return true;
}

void printWSAE()
{
	switch(WSAGetLastError())
	{
	case WSANOTINITIALISED:
		fprintf(stderr," WSA ERROR 1\n");
		break;
	case WSAECONNRESET:
		fprintf(stderr," WSA ERROR 2\n");
		break;
	case WSAEFAULT:
		fprintf(stderr," WSA ERROR 3\n");
		break;
	case WSAEINTR:
		fprintf(stderr," WSA ERROR 4\n");
		break;
	case WSAEINVAL:
		fprintf(stderr," WSA ERROR 5\n");
		break;
	case WSAEINPROGRESS:
		fprintf(stderr," WSA ERROR 6\n");
		break;
	case WSAEMFILE:
		fprintf(stderr," WSA ERROR 7\n");
		break;
	case WSAENETDOWN:
		fprintf(stderr," WSA ERROR 8\n");
		break;
	case WSAENOBUFS:
		fprintf(stderr," WSA ERROR 9\n");
		break;
	case WSAENOTSOCK:
		fprintf(stderr," WSA ERROR 10\n");
		break;
	case WSAEOPNOTSUPP:
		fprintf(stderr," WSA ERROR 11\n");
		break;
	case WSAEWOULDBLOCK:
		fprintf(stderr," WSA ERROR 12\n");
		break;
	default:
		fprintf(stderr," WSA ERROR other\n");
	}
}


THREAD_RETURN listen_thread_routine(void * arg)
{
	if (arg==0)	
		THREAD_RETURN_INSTR;
	CMyServerSocket * boss=(CMyServerSocket*)arg;

	if(listen(boss->m_socket, 10) < 0)
	{
		boss->onListenThreadExit();
		printWSAE();
		fprintf(stderr,"on listen th exit\n");
		THREAD_RETURN_INSTR;
	}

	while(1)
	{
		struct sockaddr_in sockaddr_client;
		int client_len=sizeof(sockaddr_client);
		int socket_client = accept(boss->m_socket, (struct sockaddr*)&sockaddr_client, &client_len);
		if (socket_client<0)
		{
			boss->onListenThreadExit();
			printWSAE();
			fprintf(stderr,"on listen thread exit\n");
			THREAD_RETURN_INSTR;
		}
		else
			boss->onListenThreadAccepted(socket_client,sockaddr_client);
	}

	THREAD_RETURN_INSTR;
}

void CMyServerSocket::onListenThreadAccepted(int _socket,struct sockaddr_in _ain)
{
	CMyClientSocket*s=m_socketFactory->getNewSocket();	
	s->attachSocket(_socket,_ain,true,true);
	onConnexionReceived(s);
}

bool CMyServerSocket::startListen(CMySocketFactory * socketFactory)
{
	if (!isCreated())
		return false;
	if (!isBound())
		return false;
	if (socketFactory==0) 
		return false;
	if (isListening())
	{
		m_socketFactory=socketFactory;
		return true;
	}
	stopListen();

#ifdef WIN32
	if ((m_listening_thread = CreateThread(0,0,listen_thread_routine,this,CREATE_SUSPENDED,&m_threadID))==0)
		return false;
#else
	if (pthread_create(&m_listening_thread,0,listen_thread_routine,this)<0)
		return false;
#endif

	m_socketFactory=socketFactory;
	m_listening=true;
	onStartListen();
#ifdef WIN32
	ResumeThread(m_listening_thread);
#endif

	return true;
}
bool CMyServerSocket::stopListen()
{
	if (!isListening())
		return true;

#ifdef WIN32
	if (GetCurrentThreadId()!=m_threadID) // GetThreadId(m_listening_thread))
		TerminateThread(m_listening_thread,0);
	CloseHandle(m_listening_thread);
#else
	if (pthread_self != m_listening_thread)
		pthread_kill(m_listening_thread,SIGKILL);
#endif
	m_listening_thread=0;
	m_listening=false;
	onStopListen();
	return true;
}


void CMyServerSocket::onBeforeDestroy()
{
	stopListen();
	m_bound=false;
}

