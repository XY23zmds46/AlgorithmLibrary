#include <cassert>
#include <cmath>
#include <random>
#include <string>
#include <thread>
#include <functional>
#include <graph.h>
#include <heap.h>
#include <sequence.h>
#include <ordered_array.h>
#include <inth.h>
#include <polynomial.h>
std::mt19937 engine3(731);
using U=unsigned int;
void division3()
{
	for(int i=0;i<10000;++i)
	{
		unsigned long long a=1ull*engine3()*engine3(),b=1000000000ull+engine3();
		assert(inth(a)/inth(b)==a/b&&inth(a)%inth(b)==a%b);
	}
	for(int n:{2,3,16,31,32,33,63,64,65,96,140})
		for(int k:{1,2,15,17,36,70})
			for(int pass=0;pass<6;++pass)
			{
				auto number=[&](int len)
				{
					std::string s(len*9,'0');
					for(char &c:s)
						c+=engine3()%10;
					s[0]='1'+engine3()%9;
					if(!pass) s="1"+std::string(len*9-1,'0');
					if(pass==1) s=std::string(len*9,'9');
					return string_conversion(s.c_str());
				};
				auto d=number(n),q=number(k);
				inth r=pass%2?d-1:0,a=q*d+r;
				assert(a/d==q&&(-a)/d==-q&&a%d==r);
			}
	for(U k=2;k<=60;++k)
		for(unsigned long long a:{1ull,2ull,63ull,64ull,65ull,999999999999999999ull})
		{
			auto x=exrt(inth(a),k);
			assert(pow(x,k,0)<=a&&a<pow(x+1,k,0));
		}
	assert(exrt(pow(inth(1234567890123456789ll),3,0),3)==1234567890123456789ll);
}
void radix3()
{
	for(U a:{2,8,10,16,256,99991})
		for(U b:{2,3,10,16,256,65536})
			for(int n:{1,2,15,16,17,31,32,33,97})
			{
				std::vector <U> input(n),out,ref;
				for(auto &x:input)
					x=engine3()%a;
				base_conversion(a,input.begin(),input.end(),b,std::back_inserter(out));
				for(auto it=input.rbegin();it!=input.rend();++it)
				{
					unsigned long long c=*it;
					for(auto &x:ref)
					{
						c+=1ull*x*a;
						x=c%b,c/=b;
					}
					while(c) ref.push_back(c%b),c/=b;
				}
				assert(ref==out);
			}
}
void flows3()
{
	struct Arc {int u,v,l,r;};
	auto low=+[](const Arc &a){return a.l;};
	auto high=+[](const Arc &a){return a.r;};
	for(int trial=0;trial<1200;++trial)
	{
		graph <Arc> g(4);
		std::vector <Arc> arcs;
		int lower[4][4]={},upper[4][4]={};
		for(int i=0;i<7;++i)
		{
			int u=engine3()%3,v=1+engine3()%3;
			if(u==v) continue;
			int l=int(engine3()%3)-1,r=std::max(0,l)+engine3()%3;
			arcs.push_back({u,v,l,r});
		}
		if(!trial) arcs={{0,3,-1,2}};
		if(trial==1) arcs={{0,3,2,4},{3,0,0,1}};
		for(auto a:arcs)
		{
			g.add_edge(a.u,a.v,a);
			lower[a.u][a.v]+=std::max(0,a.l);
			upper[a.u][a.v]+=a.r;
		}
		int best=100,worst=-1,net[4]={};
		auto enumerate=[&](auto &self,std::size_t i)->void
		{
			if(i==arcs.size())
			{
				if(!net[1]&&!net[2]) best=std::min(best,net[3]),worst=std::max(worst,net[3]);
				return;
			}
			auto [u,v,l,r]=arcs[i];
			for(int x=std::max(0,l);x<=r;++x)
			{
				net[u]-=x,net[v]+=x;
				self(self,i+1);
				net[u]+=x,net[v]-=x;
			}
		};
		enumerate(enumerate,0);
		for(bool maximum:{false,true})
			try
			{
				auto f=maximum?bound_maximum_flow(g,0,3,low,high):bound_minimum_flow(g,0,3,low,high);
				int flow[4][4]={},balance[4]={};
				for(int u=0;u<4;++u)
					for(auto &e:f[u])
					{
						flow[u][e.to]+=e.information;
						balance[u]-=e.information,balance[e.to]+=e.information;
					}
				for(int u=0;u<4;++u)
					for(int v=0;v<4;++v)
						assert(lower[u][v]<=flow[u][v]&&flow[u][v]<=upper[u][v]);
				assert(!balance[1]&&!balance[2]&&balance[3]==(maximum?worst:best));
			}
			catch(const std::runtime_error&) {assert(worst<0);}
	}
}
void series3()
{
	using P=polynomial <998244353>;
	for(int n:{7,8,9,16,63,128})
	{
		std::vector <P> v(n);
		P expected={1};
		for(int i=0;i<n;++i)
		{
			v[i]={U(i+1),1};
			expected*=v[i];
		}
		v.push_back({23});
		assert(multiply(v.begin(),v.end())==expected*P({23}));
	}
	P a={1,3,4},b=a;
	b[50000]=5;
	assert(inverse(b,64)==inverse(a,64)&&log(b,64)==log(a,64));
	for(int n:{1,2,12,33,100})
	{
		P f;
		std::vector <U> x(n),y(n);
		for(int i=0;i<n;++i)
			f[i]=engine3()%9000,x[i]=i+1;
		for(int i=0;i<n;++i)
			y[i]=f(x[i]);
		assert(interpolate<998244353>(x.begin(),x.end(),y.begin(),y.end())==f);
	}
	for(int n=2;n<=7;++n)
		for(int trial=0;trial<16;++trial)
		{
			matrix <double> m(n,n,0.);
			for(int i=0;i<n;++i)
				for(int j=0;j<n;++j)
					m.at(i,j)=int(engine3()%7)-3;
			m.at(0,0)=1;
			std::vector <double> c;
			charpoly(m,std::back_inserter(c));
			for(int t=-3;t<=3;++t)
			{
				double y=0;
				for(int i=n;i>=0;--i)
					y=y*t+c[i];
				std::vector <int> p(n);
				std::iota(p.begin(),p.end(),0);
				double det=0;
				do
				{
					double term=1;
					for(int i=0;i<n;++i)
					{
						term*=t*(i==p[i])-m.at(i,p[i]);
						for(int j=0;j<i;++j)
							if(p[j]>p[i]) term=-term;
					}
					det+=term;
				}
				while(std::next_permutation(p.begin(),p.end()));
				assert(std::abs(y-det)<1e-6);
			}
		}
}
struct Callback
{
	std::function <void()> f;
	explicit Callback(std::function <void()> fn):f(fn) {}
	~Callback() {f();}
	bool operator <(const Callback&) const {return false;}
};
void containers3()
{
	heap <Callback> h;
	ordered_array <Callback> a;
	dictionary <char,Callback> d;
	int calls=0;
	h.erase(h.insert([&](){assert(h.empty());++calls;}));
	a.erase(a.insert([&](){assert(a.empty());++calls;}));
	d.erase(d.insert("word",[&](){assert(d.empty());++calls;}));
	assert(calls==3);
	dictionary <char> deep;
	std::string word(50000,'a');
	deep.insert(word.c_str());
	auto copied=*deep;
	assert(copied.size()==1&&copied.lower_bound(word.c_str())==copied.begin());
	heap <int> left,right;
	auto it=left.insert(-1);
	std::jthread writer([&]()
	{
		for(int i=0;i<4000;++i)
			left.erase(left.insert(i));
	});
	for(int i=0;i<4000;++i)
		try {right.erase(it);assert(false);}
		catch(const std::invalid_argument&) {}
	writer.join();
	merge(left,right);
	left=heap<int>();
	right.erase(it);
	assert(!it&&right.empty());
	for(int i=0;i<20000;++i)
	{
		heap <int> next;
		merge(next,right);
	}
	assert(right.empty());
	graph <int>::edge_iterator saved;
	{
		graph <int> g(3);
		saved=g.add_edge(0,1,-1);
		auto *p=&*saved;
		std::jthread add([&]()
		{
			for(int i=0;i<10000;++i)
			{
				g.add_edge(0,2,i);
				if(i%100==0) g.resize(i+4);
			}
		});
		for(int j=0;j<40;++j)
		{
			int last=10000;
			for(auto &edge:g[0])
			{
				assert(edge.information==last-1||last==10000);
				last=edge.information;
			}
			assert(last==-1);
		}
		add.join();
		assert(p==&*saved&&g.edges_size()==10001);
		auto clone=*g;
		saved->information=42;
		auto x=clone[0].begin();
		for(int i=9999;i>=-1;--i,++x)
			assert(x->information==i);
		assert(!x);
	}
	assert(!saved);
	try {(void)*saved;assert(false);}
	catch(const std::invalid_argument&) {}
}
void bytes3()
{
	assert(sieve(3000000)==216816);
	std::vector <U> overlap={1,2,3};
	overlap.resize(24);
	auto last=base_conversion(256,overlap.begin(),overlap.begin()+3,2,overlap.begin());
	assert(last-overlap.begin()==18&&overlap[0]&&overlap[9]&&overlap[16]&&overlap[17]);
	buffer <char> b;
	FILE *f=std::tmpfile();
	assert(f);
	for(char c:std::string("-1.25e2 .125 0e9999 3e-2!"))
		b.emplace(c),std::fputc(c,f);
	std::rewind(f);
	for(double expected:{-125.,.125,0.,.03})
	{
		double x,y;
		assert(fread(b,&x)==1&&fread(f,&y)==1&&x==y&&std::abs(x-expected)<1e-12);
	}
	char ch;
	assert(b.get(ch)&&ch=='!'&&std::fgetc(f)=='!');
	std::fclose(f);
}
int main()
{
	division3();
	radix3();
	flows3();
	series3();
	containers3();
	bytes3();
}
