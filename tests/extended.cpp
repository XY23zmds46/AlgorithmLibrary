#include <cassert>
#include <cmath>
#include <random>
#include <string>
#include <vector>
#include <fastio.h>
#include <inth.h>
#include <graph.h>
#include <polynomial.h>
#include <sequence.h>
#include <ordered_array.h>
#include <heap.h>
#include <display.h>
void check_series()
{
	using P=polynomial <998244353>;
	P x={0,1},unit={1,1};
	for(unsigned int n=2;n<=40;++n)
	{
		auto a=inverse(unit,n)*unit;
		assert(a[0]==1);
		for(unsigned int i=1;i<n;++i)
			assert(!a[i]);
		assert(log(exp(x,n),n)==x);
		auto b=sin(x,n),c=cos(x,n);
		auto sum=b*b+c*c;
		assert(sum[0]==1);
		for(unsigned int i=1;i<n;++i)
			assert(!sum[i]);
	}
	std::vector <unsigned int> keys={1,2,3,4},values=keys;
	P f={1,3,1};
	multipoint_evaluation(f,values.begin(),values.end());
	assert(interpolate<998244353>(keys.begin(),keys.end(),values.begin(),values.end())==f);
}
void check_matrix()
{
	matrix <unsigned int> m={{1,2,3},{4,5,6}},kernel={{2,1},{1,2}};
	auto product=sliding_multiply(m,kernel,998244353);
	assert(product.at(0,0)==18&&product.at(0,1)==24);
	matrix <double> a={{0.,2.},{1.,3.}};
	auto b=a*inverse(a);
	assert(std::abs(b.at(0,0)-1)<1e-8&&std::abs(b.at(1,0))<1e-8);
	std::vector <double> p;
	charpoly(a,std::back_inserter(p));
	assert(p.size()==3&&p[0]==-2&&p[1]==-3&&p[2]==1);
	assert(std::abs(integrate([](double x){return x*x;},0,1,1e-9)-1./3)<1e-9);
}
void check_graph()
{
	std::mt19937 rng(21);
	for(int i=0;i<300;++i)
	{
		graph <int> g(6);
		for(int j=0;j<20;++j)
			g.add_edge(rng()%6,rng()%6,rng()%10);
		int best=INT_MAX;
		for(int mask=1;mask<32;mask+=2)
		{
			int sum=0;
			for(int j=0;j<6;++j)
				if(mask>>j&1)
					for(const auto &e:g[j])
						if(!(mask>>e.to&1)) sum+=e.information;
			best=std::min(best,sum);
		}
		auto flow=maximum_flow(g,0,5);
		int balance[6]={};
		for(int j=0;j<6;++j)
			for(const auto &e:flow[j])
				balance[j]-=e.information,balance[e.to]+=e.information;
		assert(balance[5]==best&&balance[0]==-best);
		for(int j=1;j<5;++j)
			assert(!balance[j]);
	}
	graph <int> chain(50000);
	for(int i=1;i<50000;++i)
		chain.add_edge(i-1,i,1);
	assert(SCC(chain).size()==50000);
	graph <int> g(4);
	g.add_edge(0,1,-3);
	g.add_edge(1,2,1);
	auto a=ASP_Johnson(g);
	assert(a[0][2]==-2&&a[3][2]==0);
	for(int i=0;i<4;++i)
		delete[] a[i];
	delete[] a;
	g.add_edge(2,0,0);
	assert(!ASP_Johnson(g)&&!ASP_Floyd(g)&&!SSP_SPFA(g,0));
	graph <int> h(3);
	h.add_edge(0,1,3);
	h.add_edge(1,2,5);
	auto low=+[](const int&){return 1;};
	auto high=+[](const int &x){return x;};
	auto lower=bound_minimum_flow(h,0,2,low,high);
	auto upper=bound_maximum_flow(h,0,2,low,high);
	assert(lower[0].begin()->information==1&&upper[0].begin()->information==3);
}
void check_io()
{
	buffer <char> b;
	for(char c:std::string("-0x7f 0b11 0o17 1.25e+2 -9223372036854775808"))
		b.emplace(c);
	int x,y,z;
	long long t;
	double f;
	assert(fread(b,&x,&y,&z,&f,&t)==5);
	assert(x==-127&&y==3&&z==15&&f==125&&t==LLONG_MIN);
	assert(string_conversion("-000")==0);
	inth value;
	for(char c:std::string("1234567890123 5"))
		b.emplace(c);
	assert(fread(b,&value,&x)==2&&value==1234567890123ll&&x==5);
	int primes[100],values[100];
	bool mark[100];
	std::fill_n(mark,100,true);
	auto divisor_count=+[](unsigned int p,unsigned int k){return p<=1?int(p):int(k+1);};
	assert(sieve(100,primes,mark,divisor_count,values)==25);
	assert(primes[24]==97&&!mark[97]&&mark[99]&&values[60]==12);
	assert(pow(inth(2),5,inth(7))==4);
	assert(exrt(inth(1000),3)==10);
	for(int i=0;i<10000;++i)
	{
		unsigned long long a=123456789012345ull*(i+1),b=1000000001ull+i*100003ull;
		assert(inth(a)/inth(b)==a/b&&inth(a)%inth(b)==a%b);
	}
	for(int n=1;n<=64;++n)
	{
		std::vector <unsigned int> a(n,9),b,c;
		base_conversion(10,a.begin(),a.end(),2,std::back_inserter(b));
		base_conversion(2,b.begin(),b.end(),10,std::back_inserter(c));
		assert(a==c);
	}
	std::string s(500,'9'),r;
	auto n=string_conversion(s.begin(),s.end());
	to_string(n+1,std::back_inserter(r));
	assert(r=="1"+std::string(500,'0'));
}
void extended()
{
	std::cerr<<"IO\n";check_io();
	std::cerr<<"Matrix\n";check_matrix();
	std::cerr<<"Series\n";check_series();
	std::cerr<<"Flow\n";check_graph();
}
