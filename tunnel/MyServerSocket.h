#pragma once
#include "MyClientSocket.h"

#ifdef WIN32

#define THREAD_RETURN DWORD __stdcall
#define THREAD_RETURN_INSTR return 0;
#include <process.h>

#else

#define THREAD_RETURN void
#define THREAD_RETURN_INSTR return;
#include <pthread.h>

#endif

class CMySocketFactory
{
public:
	CMySocketFactory() {};
	~CMySocketFactory(){};
	
	virtual CMyClientSocket * getNewSocket()=0;
	// is the reading thread of the client is to be suspended by default ??
	// that is when attaching a socket to a MyClientSocket object
	virtual bool getDefaultClientSocket_readingThreadSuspended() { return false; }
};

class CMyServerSocket :
	public CMySocket
{	
	bool m_bound;
	bool m_listening;
#ifdef WIN32
	HANDLE m_listening_thread;
	DWORD   m_threadID;
#else
	pthreat_t m_listening_thread;
#endif

	CMySocketFactory * m_socketFactory;

	friend THREAD_RETURN listen_thread_routine(void * arg);
	void onListenThreadExit() { m_listening=false; onStopListen();};
	void onListenThreadAccepted(int socket,struct sockaddr_in);

protected:
	// handling events from parent
	virtual void onBeforeDestroy();

public:
	CMyServerSocket(void);
	~CMyServerSocket(void);

	// binding
	bool isBound() { return m_bound;}
	virtual void onBound() {};

	bool bind(int family, unsigned short int port, const char * const address);

	// listening
	bool isListening() { return m_listening; }
	virtual void onStartListen() {};
	virtual void onStopListen()  {};

	bool startListen(CMySocketFactory * socketFactory);
	bool stopListen();

	// receiving connexions
	virtual void onConnexionReceived(CMyClientSocket * received) { delete received; }
};
