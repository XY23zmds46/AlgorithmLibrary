#include <cassert>
#include <thread>
#include <random>
#include <iostream>
#include <graph.h>
#include <inth.h>
#include <heap.h>
#include <sequence.h>
#include <ordered_array.h>
#include <polynomial.h>
int main()
{
	std::cout<<sizeof(graph<int>::edge)<<" "<<sizeof(graph<int>::edge_iterator)<<" "<<sizeof(heap<int>::iterator)<<"\n";
#ifndef SIZES
	std::mt19937 rng(822);
	for(int test=0;test<1200;++test)
	{
		graph <int> g(12);
		bool reach[12][12]={};
		for(int i=0;i<12;++i) reach[i][i]=true;
		for(int i=0;i<test%61;++i)
		{
			int x=rng()%12,y=rng()%12;
			g.add_edge(x,y,i);
			reach[x][y]=true;
		}
		for(int k=0;k<12;++k)
			for(int i=0;i<12;++i)
				for(int j=0;j<12;++j)
					reach[i][j]|=reach[i][k]&&reach[k][j];
		int parts[12]={},id=0;
		for(auto &group:SCC(g))
		{
			++id;
			for(auto x:group) {assert(!parts[x]);parts[x]=id;}
		}
		for(int i=0;i<12;++i)
			for(int j=0;j<12;++j)
				assert(parts[i]&&((parts[i]==parts[j])==(reach[i][j]&&reach[j][i])));
	}
	std::vector <std::jthread> pool;
	for(int id=0;id<6;++id)
		pool.emplace_back([id]()
		{
			std::mt19937 gen(28+id);
			for(int i=0;i<250;++i)
			{
				int n=1+gen()%1200,m=10+gen()%850;
				std::string a(n,'9'),b(m,'9');
				for(auto &x:a) x='1'+gen()%9;
				for(auto &x:b) x='1'+gen()%9;
				auto q=string_conversion(a.c_str()),d=string_conversion(b.c_str());
				inth x=q*d+d-1;
				assert(x/d==q&&x%d==d-1);
			}
		});
#endif
}
