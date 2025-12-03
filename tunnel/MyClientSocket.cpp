#include "MyClientSocket.h"

CMyClientSocket::CMyClientSocket(void)
{
	m_connected=false;
}

CMyClientSocket::~CMyClientSocket(void)
{
	this->destroySocket();
}

THREAD_RETURN reading_thread_routine(void * arg)
{
	if (arg==0)	
		THREAD_RETURN_INSTR
	CMyClientSocket * boss=(CMyClientSocket*)arg;

	char buffer[65530];
	size_t s;
#ifdef WIN32
	while ( (s=recv(boss->m_socket,buffer,65500,0))>0)
#else
	while ( (s=read(boss->m_socket,buffer,65500))>0)
#endif
		boss->onDataRead(s,buffer);
	boss->onReadingThreadExit();

	THREAD_RETURN_INSTR;
}

void CMyClientSocket::onBeforeDestroy()
{
	// destroy the reader thread
	if (m_connected)
	{
#ifdef WIN32
		if (GetCurrentThreadId()!=m_threadID) //GetThreadId(m_reading_thread))
			TerminateThread(m_reading_thread,0);
		CloseHandle(m_reading_thread); 
#else
		if (pthread_self != m_reading_thread)
			pthread_kill(m_reading_thread,SIGKILL);
#endif
		m_reading_thread=0;
		m_connected=false;
		onDisconnect();	
	}
	
}



// will call destroy socket
bool CMyClientSocket::attachSocket(int _socket, struct sockaddr_in _ain, bool connected,bool thread_suspended)
{
	destroySocket();

	this->m_socket=_socket;
	this->m_sockaddr_connect=_ain;
	this->m_connected=connected;
	
	onCreate();
	// create the data reader thread
	if (connected)
	{
#ifdef WIN32
		if ((m_reading_thread = CreateThread(0,0,reading_thread_routine,this,CREATE_SUSPENDED,&m_threadID))==0)
#else
		!TODO : handle the create_suspended status
		if (pthread_create(&m_reading_thread,0,reading_thread_routine,this)<0)
#endif
		{
			this->m_socket=-1;
			this->m_connected=false;
			return false;
		}
		onConnect();
#ifdef WIN32
		if (!thread_suspended)
			ResumeThread(m_reading_thread);
#else
		!TODO : handle the create_suspended status
#endif
	}
	return true;
}


// will call destroy socket
bool CMyClientSocket::connect(int socket_family, int socket_port, int protocol, char * const addr,bool thread_suspended)
{
	struct sockaddr_in sockaddr_connect;
	sockaddr_connect.sin_family = socket_family;
	sockaddr_connect.sin_addr.s_addr = *(u_long*)this->getHostAddressByName(addr);
	sockaddr_connect.sin_port = htons(socket_port);

	this->m_connected=false;
	this->onDisconnect();

	if(::connect(m_socket, (struct sockaddr *)&sockaddr_connect, sizeof(sockaddr_connect)) < 0)
		return false;
	
#ifdef WIN32
	if ((m_reading_thread = CreateThread(0,0,reading_thread_routine,this,CREATE_SUSPENDED,&m_threadID))==0)
#else
	!TODO : handle the create_suspended status
	if (pthread_create(&m_reading_thread,0,reading_thread_routine,this)<0)
#endif
		return false;

	this->m_sockaddr_connect=sockaddr_connect;
	this->m_connected=true;
	this->onConnect();
#ifdef WIN32
	if (!thread_suspended)
		ResumeThread(m_reading_thread);
#else
	!TODO : handle the create_suspended status
#endif
	return true;
}

void CMyClientSocket::resumeYourReadingThread()
{
	if (!isConnected())
		return;
	ResumeThread(m_reading_thread);
}


bool CMyClientSocket::disconnect()
{
	if (!isConnected())
		return true;

	if (m_connected)
	{
#ifdef WIN32
		if (GetCurrentThreadId()!=m_threadID) //GetThreadId(m_reading_thread))
			TerminateThread(m_reading_thread,0);
		CloseHandle(m_reading_thread);
#else
		if (pthread_self != m_reading_thread)
			pthread_kill(m_reading_thread,SIGKILL);
#endif
		m_reading_thread=0;
		m_connected=false;
		onDisconnect();	
		this->destroySocket();
	}
	return true;
}


void CMyClientSocket::onReadingThreadExit()
{
	disconnect();
}

/*
void CMyClientSocket::assignFromSocket(CMyClientSocket * s) ;
{ 
	this->m_connected=s->m_connected;s->m_connected=false;
	this->m_sockaddr=s->m_sockaddr;
	this->m_sockaddr_connect=s->m_sockaddr_connect;
	this->m_socket=s->m_socket;s->m_socket=-1;

	if (m_connected)
	{
#ifdef WIN32
		CloseHandle(s->m_reading_thread);
		m_reading_thread=CreateThread(0,0,reading_thread_routine,this,CREATE_SUSPENDED,&m_threadID);
#else
		pthread_kill(m_reading_thread,SIGKILL);
		pthread_create(&m_reading_thread,0,reading_thread_routine,this);
#endif
	}
}
*/

int CMyClientSocket::send(const char * buf,int size)
{
	if (!m_connected)
		return false;
	return ::send(m_socket,buf,size,0);
}
