#pragma once

#include "MyServerSocket.h"
#include "MyWorkingClientSocket.h"
#include "MyWorkingServerSocket.h"

#ifdef WIN32
#else

#include <pthread.h>

#endif

/*

incoming : the source of the tunnel : the host that want to connect to another
outgoing : the target of the tunnel : the one that the incoming wants to connect to

*/

class CMyTunnel
	:public CMyDataHandler,public CMySocketFactory,public CMyConnectionsHandler
{
	char m_incoming_address[1024];
	char m_outgoing_address[1024];
	unsigned short m_incoming_port;
	unsigned short m_outgoing_port;
	bool m_started;
	CMyWorkingServerSocket * m_server;
	int m_clientsC;	
	CMyWorkingClientSocket ** m_clients;
	CMyWorkingClientSocket ** m_clientsOutgoing;

	bool m_dirtyClients;
	void processDirtyClients(int do_not_touch_this);

	int m_mutex_count; // just to be sure
	void getMutex();
	void freeMutex();

	int getIndex(CMyClientSocket * s,int * k=0,bool *outgoing=0);

#ifdef WIN32
	CRITICAL_SECTION m_mutex;
#else
	pthread_mutex_t m_mutex;
#endif

public:
	CMyTunnel(void);
	~CMyTunnel(void);

	bool isStated() { return m_started;}
	bool start(	char * incoming_address, unsigned short incoming_port,
				char * outgoing_address, unsigned short outgoing_port);

	void stop();
	virtual CMyClientSocket * getNewSocket();

	void onDataRead(CMyClientSocket * s,size_t size,void * data);
	virtual void onConnect(CMyClientSocket * s);
	virtual void onDisconnect(CMyClientSocket * s);
	virtual void onConnexionReceived(CMyClientSocket * received);

	// called when data is received from one socket, and before sending it to the other
	// if any processing of the data is to be done, here is the place
	virtual void onProcessDataFromIncomingHost(const int size,const void * data,int * osize,void * odata,CMyClientSocket * incoming,CMyClientSocket * outgoing);
	virtual void onProcessDataFromOutgoingHost(const int size,const void * data,int * osize,void * odata);

	int getClientC() { return m_clientsC;}

	// is the reading thread of the client is to be suspended by default ??
	// that is when attaching a socket to a MyClientSocket object
	virtual bool getDefaultClientSocket_readingThreadSuspended() { return true; }
};
