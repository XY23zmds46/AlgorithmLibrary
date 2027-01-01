#define erase_edge_enable
#include <atomic>
#include <barrier>
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <thread>
#include <vector>
#include <graph.h>
struct Payload4
{
	static inline std::atomic <int> live;
	static inline bool fail=false;
	Payload4() {++live;}
	Payload4(const Payload4&)
	{
		if(fail) throw 7;
		++live;
	}
	virtual ~Payload4() {--live;}
};
int main()
{
	std::jthread timeout([](std::stop_token stop)
	{
		std::condition_variable_any event;
		std::mutex sync;
		std::unique_lock lock(sync);
		event.wait_for(lock,stop,std::chrono::seconds(90),[](){return false;});
		if(!stop.stop_requested()) std::abort();
	});
	using Graph=graph<Payload4>;
	Graph g(2);
	Payload4 value;
	g.add_edge(0,1,value);
	Payload4::fail=true;
	try {g.add_edge(0,1,value);assert(false);}
	catch(int) {}
	try {auto copy=*g;assert(false);}
	catch(int) {}
	Payload4::fail=false;
	assert(g.edges_size()==1&&Payload4::live==2);
	g=Graph(2);
	std::barrier gate(5);
	std::vector <Graph::edge_iterator> handles(512);
	std::vector <std::jthread> workers;
	for(int t=0;t<4;++t)
		workers.emplace_back([&,t]()
		{
			for(int pass=0;pass<300;++pass)
			{
				gate.arrive_and_wait();
				for(int i=t;i<512;i+=4)
				{
					auto cur=handles[i];
					handles[i]={};
					if(i&4) ++cur;
				}
				gate.arrive_and_wait();
			}
		});
	for(int pass=0;pass<300;++pass)
	{
		for(int i=0;i<512;++i)
		{
			handles[i]=g.add_edge(0,1,value);
			if(i&8) g.erase_edge(handles[i]);
		}
		gate.arrive_and_wait();
		if(pass&1)
			for(int i=0;i<256;++i)
				g.erase_edge(g.add_edge(1,1,value));
		g=Graph(2);
		gate.arrive_and_wait();
		assert(Payload4::live==1&&g.edges_size()==0);
	}
}
