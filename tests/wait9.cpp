#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <barrier>
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
#include <graph.h>
long long ticks9()
{
	LARGE_INTEGER t;
	QueryPerformanceCounter(&t);
	return t.QuadPart;
}
int main()
{
	LARGE_INTEGER hz;
	if(!QueryPerformanceFrequency(&hz)) std::abort();
	for(int readers:{1,2,4,8,16})
	{
		const int n=800,rounds=101;
		graph <int> g(n);
		for(int i=0;i<n;++i)
			for(int j=1;j<=2;++j)
			{
				g.add_edge(i,(i+j)%n,1);
				g.add_edge((i+j)%n,i,1);
			}
		std::barrier gate(readers+1);
		std::vector <std::jthread> workers;
		for(int i=0;i<readers;++i)
			workers.emplace_back([&,i]()
			{
				for(int j=0;j<rounds;++j)
				{
					gate.arrive_and_wait();
					auto groups=(i+j)&1?VBC(g):EBC(g,true);
					assert(groups.size()==1&&groups[0].size()==n);
					gate.arrive_and_wait();
				}
			});
		std::vector <long long> latency;
		auto start=ticks9();
		for(int j=0;j<rounds;++j)
		{
			gate.arrive_and_wait();
			auto target=ticks9()+hz.QuadPart/100000;
			while(ticks9()<target) std::this_thread::yield();
			auto t=ticks9();
			g.add_edge(0,0,1);
			latency.push_back((ticks9()-t)*1000000000/hz.QuadPart);
			gate.arrive_and_wait();
		}
		double throughput=1.*rounds*readers*hz.QuadPart/(ticks9()-start);
		std::sort(latency.begin(),latency.end());
		std::cout<<readers<<','<<throughput<<','<<latency[50]<<','<<latency[95]<<','<<latency[99]<<std::endl;
	}
}
