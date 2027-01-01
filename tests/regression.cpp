#include <algorithm>
#include <cassert>
#include <climits>
#include <iostream>
#include <random>
#include <set>
#include <string>
#include <vector>
#include <inth.h>
#include <display.h>
#include <graph.h>
#include <heap.h>
#include <ordered_array.h>
#include <polynomial.h>
#include <sequence.h>
std::mt19937 rng(1234);
void sequences()
{
	for(int i=0;i<3000;++i)
	{
		std::string s(rng()%32,'a'),p(rng()%6,'a');
		for(char &c:s)
			c+=rng()%3;
		for(char &c:p)
			c+=rng()%3;
		std::vector <std::size_t> positions,expected;
		for(std::size_t j=0;j+p.size()<=s.size();++j)
			if(!s.compare(j,p.size(),p)) expected.push_back(j);
		match(s.begin(),s.end(),p.begin(),p.end(),std::back_inserter(positions));
		assert(positions==expected&&match(s.begin(),s.end(),p.begin(),p.end())==positions.size());
		std::size_t best=0;
		positions.clear(),expected.clear();
		for(std::size_t j=0;j<s.size();++j)
			for(std::size_t k=j+1;k<=s.size();++k)
			{
				auto t=s.substr(j,k-j);
				if(!std::equal(t.begin(),t.end(),t.rbegin())) continue;
				if(k-j>best) expected.clear(),best=k-j;
				if(k-j==best) expected.push_back(j);
			}
		assert(LPS(s.begin(),s.end(),std::back_inserter(positions)).first==best);
		assert(positions==expected&&LPS(s.begin(),s.end())==best);
	}
	dictionary <char,int> d;
	auto a=d.insert("a",1),b=d.insert("aa",2);
	auto copy=*d;
	assert(copy.size()==2);
	d.process();
	std::string s="aaaa";
	for(int i=0;i<2;++i)
		d.transfer(s.begin(),s.end());
	assert(d.query(a)==8&&d.query(b)==6);
	d.clear_record();
	d.terminate();
	d.insert("abc",3);
	d.insert("def",4);
	assert(*d.upper_bound("aa")==3&&*d.lower_bound("d")==4);
	assert(d.end()-d.begin()==4);
	assert(*(d.end()-1)==4);
	d.process();
	assert(!d.query(a));
}
void containers()
{
	heap <int> h;
	assert((*h).empty());
	std::vector <heap<int>::iterator> handles;
	ordered_array <int> a;
	std::multiset <int> values;
	for(int i=0;i<5000;++i)
	{
		if(values.empty()||rng()%3)
		{
			int v=rng()%50;
			handles.push_back(h.insert(v));
			a.insert(v);
			values.insert(v);
		}
		else
		{
			int j=rng()%handles.size(),v=*handles[j];
			h.erase(handles[j]);
			assert(!handles[j]);
			handles[j]=handles.back();
			handles.pop_back();
			auto next=values.erase(values.find(v));
			auto it=a.erase(a.lower_bound(v));
			if(next==values.end()) assert(it==a.end());
			else assert(*it==*next);
		}
		assert(a.size()==values.size()&&h.size()==values.size());
		if(!values.empty()) assert(h.top()==*values.begin());
		if(!(i%100))
		{
			auto copy=*a;
			int j=0;
			for(int v:values)
				assert(copy[j++]==v);
		}
	}
	heap <int> other;
	other.insert(-1);
	merge(h,other);
	assert(h.top()==-1&&other.size()==h.size());
}
void graphs()
{
	for(int t=0;t<100;++t)
	{
		graph <int> g(10);
		for(int i=0;i<25;++i)
			g.add_edge(rng()%10,rng()%10,rng()%12);
		assert((*g).edges_size()==25);
		auto f=ASP_Floyd(g),j=ASP_Johnson(g);
		for(int i=0;i<10;++i)
		{
			auto d=SSP_Dijkstra(g,i),s=SSP_SPFA(g,i);
			for(int k=0;k<10;++k)
				assert(f[i][k]==j[i][k]&&d[k]==s[k]&&s[k]==j[i][k]);
			delete[] d;
			delete[] s;
			delete[] f[i];
			delete[] j[i];
		}
		delete[] f;
		delete[] j;
		assert(SCC(g).size());
	}
	graph <int> g(3);
	g.add_edge(0,1,5);
	g.add_edge(1,2,3);
	auto flow=maximum_flow(g,0,2);
	assert(flow.edges_size()==2&&(*flow[0].begin()).information==3);
	g.add_edge(1,0,5);
	g.add_edge(2,1,3);
	assert(VBC(g).size()==2&&EBC(g,false).size()==3);
	delete[] minimum_spanning_forest(g);
}
void numbers()
{
	inth x=42,y=-x;
	assert(x==42&&y==-42&&-inth(0)==0);
	assert((long long)inth(LLONG_MIN)==LLONG_MIN);
	for(int i=0;i<500;++i)
	{
		long long a=int(rng()),b=int(rng())|1;
		inth u=a,v=b;
		assert(u+v==a+b&&u-v==a-b&&u*v==a*b);
		assert(u/v==a/b&&u%v==a%b);
	}
	assert(fast_pow(9,1,4)==1&&sieve(100)==25);
	matrix <int> a={{1,2},{3,4}};
	assert((a*a).at(0,0)==7&&transpose(a).at(1,0)==2);
	assert(rank(a)==2&&determinant(a)==-2);
	using P=polynomial <998244353>;
	P f={1,2,3},g={2,1};
	assert((f*g)(2)==68&&differentiate(f)(2)==14);
	for(int n:{2,16,17,128,300})
	{
		P u,v;
		for(int i=0;i<n;++i)
			u[i]=rng()%100,v[i]=rng()%100;
		auto w=u*v;
		for(int i=0;i<2*n-1;++i)
		{
			unsigned int sum=0;
			for(int j=std::max(0,i-n+1);j<=std::min(i,n-1);++j)
				sum+=u[j]*v[i-j];
			assert(w[i]==sum);
		}
	}
}
void utilities()
{
	buffer <char> buf;
	assert(fwrite(buf,LLONG_MIN)==20);
	long long v;
	assert(fread(buf,&v)==1&&v==LLONG_MIN);
	assert(display::font_RGB("#10af01").G==175);
}
void extended();
int main()
{
	std::cerr<<"Sequence\n";sequences();
	std::cerr<<"Containers\n";containers();
	std::cerr<<"Graph\n";graphs();
	std::cerr<<"Numbers\n";numbers();
	utilities();
	extended();
}

