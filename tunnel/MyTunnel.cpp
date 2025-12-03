#include "MyTunnel.h"

CMyTunnel::CMyTunnel(void)
{
#ifdef WIN32
	InitializeCriticalSection(&m_mutex);
#else
	 m_mutex = PTHREAD_MUTEX_INITIALIZER;
#endif
	 m_server=0;
	 m_clientsC=0;
	 m_clients=0;
	 m_clientsOutgoing=0;
	 m_dirtyClients=false;
	 m_mutex_count=0;
}

CMyTunnel::~CMyTunnel(void)
{
	stop();
}


bool CMyTunnel::start(	char * incoming_address, unsigned short incoming_port,
			char * outgoing_address, unsigned short outgoing_port)
{
	stop();

	this->getMutex();
	m_server=new CMyWorkingServerSocket();
	if (!m_server->createSocket()) {
		delete m_server;
		m_server=0;
		this->freeMutex();
		return false;
	}

	if (!m_server->bind(AF_INET,incoming_port,incoming_address ) ) {
		delete m_server;
		m_server=0;
		this->freeMutex();
		return false;
	}
	m_server->setHandler(this);
	if (!m_server->startListen( this )){
		delete m_server;
		m_server=0;
		this->freeMutex();
		return false;
	}

	m_clientsOutgoing=0;
	m_clients=0;
	m_clientsC=0;
	m_started=true;

	strcpy(m_incoming_address,incoming_address);
	m_incoming_port=incoming_port;
	strcpy(m_outgoing_address,outgoing_address);
	m_outgoing_port=outgoing_port;

	this->freeMutex();
	return true;
}

void CMyTunnel::stop()
{
	this->getMutex();

	delete m_server;
	if (m_clients)
	{
		for (int i=0;i<m_clientsC;i++)
			if (m_clients[i]) delete m_clients[i];
		free(m_clients);		
	}
	if (m_clientsOutgoing)
	{
		for (int i=0;i<m_clientsC;i++)
			if (m_clientsOutgoing[i]) delete m_clientsOutgoing[i];
		free(m_clientsOutgoing);
	}

	m_clientsOutgoing=0;
	m_clients=0;
	m_clientsC=0;
	m_server=0;
	m_started=0;
	this->freeMutex();	
}

int CMyTunnel::getIndex(CMyClientSocket * s,int * k,bool * outgoing)
{
	int kk=-1;
	if (k) *k=-1;
	getMutex();
	for (int i=0;i<m_clientsC;i++)
	{
		if (s==m_clients[i])
		{
			kk=i;
			if (k) *k=i;
			if (outgoing) *outgoing=false;
			break;
		}
		if (s==m_clientsOutgoing[i])
		{
			kk=i;
			if (k) *k=i;
			if (outgoing) *outgoing=true;
			break;
		}
	}
	freeMutex();
	return kk;
}

void CMyTunnel::onDataRead(CMyClientSocket * s,size_t size,void * data)
{	
	if (m_dirtyClients)	processDirtyClients(getIndex(s));

	getMutex();
	char odata[65550];
	int osize;
	bool found=false;
	
	for (int i=0;i<m_clientsC;i++)
	{
		if (s==m_clients[i]) 
		{
			this->onProcessDataFromIncomingHost(size,data,&osize,odata,s,m_clientsOutgoing[i]);
			fprintf(stderr,"on data read from Incoming host\n");
			m_clientsOutgoing[i]->send((char*)odata,osize);

			found =true;
			break;
		}
		if (s==m_clientsOutgoing[i]) 
		{
			this->onProcessDataFromOutgoingHost(size,data,&osize,odata);
			fprintf(stderr,"on data read from Outgoing host\n");
			m_clients[i]->send((char*)data,size);

			found = true;
			break;
		}
	}

	if (found)
	{
		char * ssss=(char*)odata;
		ssss[osize]=0;
		fprintf(stderr,"%s",ssss);
	}
	else
	{
		found=found;
	}

	freeMutex();
}

void CMyTunnel::onConnect(CMyClientSocket * s)
{
	fprintf(stderr,"on connect\n");
	if (m_dirtyClients)	processDirtyClients(getIndex(s));
	// no further processing
}

void CMyTunnel::onDisconnect(CMyClientSocket * s)
{
	fprintf(stderr,"on disconnect %i\n",s);
	int k;
	this->getIndex(s,&k);

	if (k>=0)
	{
		this->getMutex();
		m_clientsOutgoing[k]->destroySocket();
		m_clients[k]->destroySocket();
		this->freeMutex();
	}
	else
	{
		k=k;
	}

	if (m_dirtyClients)	processDirtyClients(k);
	m_dirtyClients=true;
}

CMyClientSocket * CMyTunnel::getNewSocket()
{
	if (m_dirtyClients)	processDirtyClients(-1);
	CMyWorkingClientSocket * s=new CMyWorkingClientSocket();
	s->setHandler(this);
	return s;
}

void CMyTunnel::onConnexionReceived(CMyClientSocket * s)
{
	fprintf(stderr,"got a connexion\n");

	if (m_dirtyClients)	processDirtyClients(getIndex(s));

	this->getMutex();
	// ok, this is the mlain part : do the tunnel
	CMyWorkingClientSocket * s2=new CMyWorkingClientSocket();
	if (!s2->createSocket()) {
		delete s2;
		delete s;
		freeMutex();
		return;
	}
	if (!s2->connect(AF_INET,m_outgoing_port,0,m_outgoing_address,true) ) {
		delete s2;
		delete s;
		freeMutex();
		return;
	}
	s2->setHandler(this);

	m_clientsC++;
	m_clients=(CMyWorkingClientSocket**)realloc(m_clients,m_clientsC*sizeof(CMyWorkingClientSocket*));
	m_clientsOutgoing=(CMyWorkingClientSocket**)realloc(m_clientsOutgoing,m_clientsC*sizeof(CMyWorkingClientSocket*));	
	m_clients[m_clientsC-1]=(CMyWorkingClientSocket*)s;
	m_clientsOutgoing[m_clientsC-1]=s2;

	s->resumeYourReadingThread();
	s2->resumeYourReadingThread();

	this->freeMutex();
}

void CMyTunnel::processDirtyClients(int do_not_touch_this)
{
	getMutex();
	int ssss=0;
	for (int i=0;i<m_clientsC;i++)
	{
		if (i!=do_not_touch_this)
		{
			if (!m_clients[i]->isConnected() && !m_clientsOutgoing[i]->isConnected())
			{
				delete m_clients[i];
				delete m_clientsOutgoing[i];
			}
			else 
			{
				if (!m_clients[i]->isConnected() || !m_clientsOutgoing[i]->isConnected())
				{
					m_clients[i]->destroySocket();
					m_clientsOutgoing[i]->destroySocket();
				}
				m_clients[ssss]=m_clients[i];
				m_clientsOutgoing[ssss]=m_clientsOutgoing[i];
				ssss++;
			}
		}
		else
		{
			m_clients[ssss]=m_clients[i];
			m_clientsOutgoing[ssss]=m_clientsOutgoing[i];
			ssss++;
		}
	}
	m_clientsC=ssss;
	freeMutex();
}

void CMyTunnel::getMutex()
{
	m_mutex_count++;
	fprintf(stderr,"getting Mutex %i\n",m_mutex_count);
#ifdef WIN32
	EnterCriticalSection(&m_mutex);
#else
	pthread_mutex_lock(&m_mutex);
#endif
}
void CMyTunnel::freeMutex()
{
	m_mutex_count--;
	fprintf(stderr,"freeing Mutex %i\n",m_mutex_count);
#ifdef WIN32
	LeaveCriticalSection(&m_mutex);
#else
	pthread_mutex_unlock(&m_mutex);
#endif
}


void CMyTunnel::onProcessDataFromIncomingHost(const int size,const void * data,int * osize,void * odata,
											  CMyClientSocket * incoming,
											  CMyClientSocket * outgoing)
{
	/*
	default behaviour : just copy the data
	*osize=size;
	memcpy(odata,data,size);
	*/
	*osize=0;
	memcpy(odata,data,size);

	char * s=(char*)data;
	s[size]=0;
	char * s1=(char*)odata;
	*osize=0;
	char *accept_encoding="Accept-Encoding:";
	int accept_encodingl=strlen(accept_encoding);
	char *Host="Host:";
	int Hostl=strlen(Host);
	

	
	sockaddr_in addr=outgoing->getSockAddrConnect();
	char newHost[128];
	
	/*
	sprintf(newHost,"Host: %i.%i.%i.%i",
		addr.sin_addr.S_un.S_un_b.s_b1,
		addr.sin_addr.S_un.S_un_b.s_b2,
		addr.sin_addr.S_un.S_un_b.s_b3,
		addr.sin_addr.S_un.S_un_b.s_b4
		);
	*/

	sprintf(newHost,"Host: %s",this->m_outgoing_address);
	
	int pos=0;
	while (pos<size)
	{
		if (strncmp(accept_encoding,&s[pos],accept_encodingl)==0)
		{
			while(pos<size && s[pos]!='\n')
				pos++;
			if (s[pos]==0x0A)
				pos++;
		}
		else if (strncmp(Host,&s[pos],Hostl)==0)
		{
			while(pos<size && s[pos]!='\n')
				pos++;
			if (s[pos]==0x0A)
				pos++;
			memcpy(&s1[*osize],newHost,strlen(newHost));
			*osize+=strlen(newHost);
			s1[*osize]=0x0d;
			s1[(*osize)+1]=0x0a;
			*osize += 2;
		}
		else
		{
			s1[*osize]=s[pos];
			(*osize)++;
			pos++;
		}
	}
	/*
	while (pos<size)
	{
			s1[*osize]=s[pos];
			(*osize)++;
			pos++;
	}
	*/
}

void CMyTunnel::onProcessDataFromOutgoingHost(const int size,const void * data,int * osize,void * odata)
{
	/*
	default behaviour : just copy the data
	*osize=size;
	memcpy(odata,data,size);
	*/
	*osize=size;
	memcpy(odata,data,size);
}
