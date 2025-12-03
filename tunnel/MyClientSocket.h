#pragma once
#include "MySocket.h"

#ifdef WIN32

#define THREAD_RETURN DWORD __stdcall
#define THREAD_RETURN_INSTR return 0;
#include <process.h>

#else

#define THREAD_RETURN void
#define THREAD_RETURN_INSTR return;
#include <pthread.h>

#endif

class CMyClientSocket :
	public CMySocket
{
	bool m_connected;
	struct sockaddr_in m_sockaddr_connect;

protected:
	virtual void onBeforeDestroy();
#ifdef WIN32
	HANDLE m_reading_thread;
	DWORD   m_threadID;
#else
	pthreat_t m_reading_thread;
#endif

	friend THREAD_RETURN reading_thread_routine(void * arg);
	void onReadingThreadExit(); // meaning, disconnected, just onDisconnect

public:
	CMyClientSocket(void);
	~CMyClientSocket(void);

	bool isConnected() { return m_connected; }
	struct sockaddr_in getSockAddrConnect() { return m_sockaddr_connect;}

	// will call destroy socket
	bool attachSocket(int _socket, struct sockaddr_in _ain, bool connected,bool thread_suspended);

	// will call destroy socket
	bool connect(int socket_family, int socket_port, int protocol,char * const addr,bool thread_suspended);
	void resumeYourReadingThread();
	bool disconnect();

	// utility
	//void assignFromSocket(CMyClientSocket * s) ;
	int send(const char * buf,int size);

	virtual void onConnect() {};
	virtual void onDisconnect() {};
	virtual void onDataRead(size_t size,void * data) {};
};
