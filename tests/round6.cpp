#include <cassert>
#include <climits>
#include <iostream>
#include <random>
#include <thread>
#include <maths.h>
using U=unsigned int;
using W=unsigned long long;
static_assert(fast_pow(UINT_MAX-1,ULLONG_MAX,UINT_MAX)==UINT_MAX-1);
static_assert(::gcd(0ull,1ull<<63)==1ull<<63&&::gcd(-9,6)==-3);
static_assert(::gcd(1u,0)==1&&::gcd(256,65536)==256);
U power6(U a,W b,U m)
{
	U x=1%m;
	for(W mask=1ull<<63;mask;mask>>=1)
	{
		x=1ull*x*x%m;
		if(mask&b) x=1ull*x*a%m;
	}
	return x;
}
long long reference6(long long a,long long b,long long &x,long long &y)
{
	if(!b) {x=1;y=0;return a;}
	if(b==-1||a%b==0) {x=0;y=1;return b;}
	long long d=reference6(b,a%b,y,x);
	y-=a/b*x;
	return d;
}
template <typename T>
void check6(T a,T b)
{
	long long x,y,d=reference6(a,b,x,y);
	T u,v;
	assert(::gcd(a,b)==d);
	assert(::gcd(a,b,&u,&v)==d&&u==x&&v==y);
	assert(::gcd(a,b,&v)==d&&v==x);
	assert(::gcd(a,b,nullptr,&u)==d&&u==y);
}
void worker6(int id)
{
	std::mt19937_64 gen(634+id);
	for(int i=0;i<30000;++i)
	{
		W a=gen(),b=gen();
		U m=gen();
		if(!m) m=1;
		assert(fast_pow(a,b,m)==power6(a,b,m));
		assert(fast_pow(a,b,998244353)==power6(a,b,998244353));
		assert(fast_pow(a,b,UINT_MAX)==power6(a,b,UINT_MAX));
		assert(::gcd(a,b)==std::gcd(a,b));
		assert(::gcd(U(a),U(b))==std::gcd(U(a),U(b)));
		U x,y;
		long long r,s;
		long long d=reference6(U(a),U(b),r,s);
		assert(::gcd(U(a),U(b),&x,&y)==d&&x==U(r)&&y==U(s));
		assert(::gcd(int(a),U(b))==std::gcd(U(a),U(b)));
		check6(int(a),int(b));
		check6((long long)a,(long long)b);
	}
}
int main()
{
	for(U m:{1u,2u,3u,4u,65535u,65536u,65537u,1u<<31,(1u<<31)+1,UINT_MAX-1,UINT_MAX})
		for(U a:{0u,1u,2u,m-1,m,m+1,UINT_MAX})
			for(W b:{0ull,1ull,2ull,255ull,256ull,257ull,65535ull,65536ull,65537ull,1ull<<63,ULLONG_MAX})
			{
				assert(fast_pow(a,b,m)==power6(a,b,m));
				assert(fast_pow(a,b,998244353)==power6(a,b,998244353));
				assert(fast_pow(a,b,UINT_MAX)==power6(a,b,UINT_MAX));
			}
	try {fast_pow(1,0,0);assert(false);}
	catch(const std::domain_error &) {}
	for(int a=-128;a<128;++a)
		for(int b=-128;b<128;++b)
		{
			check6((signed char)a,(signed char)b);
			assert(::gcd((unsigned char)a,(unsigned char)b)==std::gcd((unsigned char)a,(unsigned char)b));
		}
	for(long long a:{LLONG_MIN,LLONG_MIN+1,-1ll,0ll,1ll,LLONG_MAX})
		for(long long b:{LLONG_MIN,-2ll,-1ll,0ll,1ll,2ll,LLONG_MAX})
			check6(a,b);
	std::thread workers[4];
	for(int i=0;i<4;++i)
		workers[i]=std::thread(worker6,i);
	for(auto &t:workers)
		t.join();
	std::cout<<"Round 6 passed\n";
}
