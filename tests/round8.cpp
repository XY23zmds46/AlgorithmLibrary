#include <cassert>
#include <random>
#include <set>
#include <thread>
#include <iostream>
#include <graph.h>
#include <heap.h>
#include <inth.h>
#include <polynomial.h>
std::mt19937 rng8(801);
template <typename E,typename F>
void fails8(F run)
{
	try {run();assert(false);}
	catch(const E&) {}
}
graph <int> *current8;
int weight8(const int &x)
{
	assert(current8->vertices_size()==12);
	if(x<0) throw std::runtime_error("weight");
	return x;
}
void paths8()
{
	for(int t=0;t<40;++t)
	{
		graph <int> g(12);
		current8=&g;
		int a[12][12];
		for(int i=0;i<12;++i)
			for(int j=0;j<12;++j)
				a[i][j]=i==j?0:10000;
		for(int k=0;k<t*5;++k)
		{
			int i=rng8()%11,j=rng8()%11,w=rng8()%9;
			a[i][j]=std::min(a[i][j],w);
			g.add_edge(i,j,w);
		}
		for(int k=0;k<12;++k)
			for(int i=0;i<12;++i)
				for(int j=0;j<12;++j)
					a[i][j]=std::min(a[i][j],a[i][k]+a[k][j]);
		int **p=ASP_Johnson(g);
		for(int i=0;i<12;++i)
		{
			std::unique_ptr <int[]> d(SSP_Dijkstra(g,i,weight8));
			for(int j=0;j<12;++j)
				assert(d[j]==(a[i][j]==10000?0:a[i][j])&&p[i][j]==d[j]);
			delete[] p[i];
		}
		delete[] p;
		fails8<std::out_of_range>([&](){delete[] SSP_Dijkstra(g,12);});
		g.add_edge(0,1,-1);
		fails8<std::runtime_error>([&](){delete[] SSP_Dijkstra(g,0,weight8);});
		fails8<std::runtime_error>([&](){maximum_flow(g,0,11,weight8);});
	}
}
void heaps8()
{
	heap <int> a,b;
	std::multiset <int> s;
	std::vector <heap<int>::iterator> v;
	for(int i=0;i<4000;++i)
	{
		int x=rng8()%517;
		v.push_back((i&1?a:b).insert(x));
		s.insert(x);
	}
	fails8<std::invalid_argument>([&](){a.erase(v.front());});
	merge(a,b);
	std::shuffle(v.begin(),v.end(),rng8);
	for(auto &it:v)
	{
		assert(*s.begin()==b.top());
		s.erase(s.find(*it));
		a.erase(it);
		assert(!it);
	}
	assert(b.empty());
	fails8<std::invalid_argument>([&](){b.erase(v.back());});
	std::vector <std::jthread> jobs;
	for(int i=0;i<8;++i)
		jobs.emplace_back([&,i]()
		{
			for(int j=0;j<1000;++j)
			{
				heap <int> c;
				auto it=c.insert(i);
				merge(c,a);
				b.erase(it);
				assert(!it);
			}
		});
	jobs.clear();
	assert(a.empty());
}
std::string product8(std::string a,std::string b)
{
	std::vector <int> c(a.size()+b.size());
	for(int i=0;i<a.size();++i)
		for(int j=0;j<b.size();++j)
			c[i+j+1]+=(a[i]-'0')*(b[j]-'0');
	for(int i=c.size()-1;i;--i)
		c[i-1]+=c[i]/10,c[i]%=10;
	std::string result;
	for(int x:c)
		if(x||result.size()) result+='0'+x;
	return result;
}
void numbers8()
{
	auto number=[](int n)
	{
		std::string s(n,'9');
		for(int i=1;i<n;++i)
			s[i]='0'+rng8()%10;
		return s;
	};
	for(int n:{10,72,81,144,289,567,900,2305,4608})
		for(int m:{10,108,n})
		{
			auto a=number(n),b=number(m);
			inth x=string_conversion(a.c_str()),y=string_conversion(b.c_str());
			inth z=string_conversion(product8(a,b).c_str());
			assert(x*y==z);
			for(int i:{-1,1})
				for(int j:{-1,1})
				{
					inth u=i*(z+7),v=j*y,q=u/v,r=u%v;
					assert(q==i*j*x&&r==i*7&&q*v+r==u);
				}
			inth w=x;
			w*=w;
			assert(w==string_conversion(product8(a,a).c_str())&&x/x==1&&x%x==0);
		}
	fails8<std::domain_error>([](){inth(2)/inth();});
	fails8<std::domain_error>([](){inth(2)%inth();});
}
struct Scalar8
{
	int v;
	Scalar8 operator *(Scalar8 x) const {return {v*x.v};}
	void operator +=(Scalar8 x) {v+=x.v;}
};
void dense8()
{
	std::mt19937 rng(131);
	matrix <double> m(160,160,0.);
	for(int i=0;i<160;++i)
		for(int j=0;j<160;++j)
			m.at(i,j)=(i==j)+0.0001*(int(rng()%61)-30);
	double det=determinant(m);
	assert(std::isfinite(det)&&std::abs(det-1)<0.1);
	std::cout<<"dense determinant "<<det<<'\n';
	for(int n=2;n<=6;++n)
		for(int trial=0;trial<30;++trial)
		{
			matrix <double> a(n,n,0.);
			std::vector <int> p(n);
			std::iota(p.begin(),p.end(),0);
			for(int i=0;i<n;++i)
				for(int j=0;j<n;++j)
					if(trial%2||i<=j) a.at(i,j)=int(rng()%9)-4;
			a.at(0,0)=1;
			double sum=0;
			do
			{
				double term=1;
				for(int i=0;i<n;++i)
				{
					term*=a.at(i,p[i]);
					for(int j=0;j<i;++j)
						if(p[j]>p[i]) term=-term;
				}
				sum+=term;
			}
			while(std::next_permutation(p.begin(),p.end()));
			assert(std::abs(sum-determinant(a))<1e-8);
			std::vector <double> coef;
			charpoly(a,std::back_inserter(coef));
			assert(std::abs(coef.front()-(n&1?-sum:sum))<1e-7);
			matrix <double> h(n,n,0.);
			for(int i=n;~i;--i)
			{
				h=h*a;
				for(int j=0;j<n;++j)
					h.at(j,j)+=coef[i];
			}
			for(int i=0;i<n;++i)
				for(int j=0;j<n;++j)
					assert(std::abs(h.at(i,j))<1e-6);
		}
}
void matrix8()
{
	matrix <Scalar8> c(3,3,Scalar8{2});
	assert((c*c).at(1,2).v==12);
	matrix <double> a(7,129,0.),b(129,301,0.);
	for(int k=0;k<129;++k)
	{
		for(int i=0;i<7;++i)
			a.at(i,k)=(rng8()%17)/19.;
		for(int j=0;j<301;++j)
			b.at(k,j)=(rng8()%31)/13.;
	}
	auto p=a*b;
	double error=0;
	for(int i=0;i<7;++i)
		for(int j=0;j<301;++j)
		{
			double sum=0;
			for(int k=0;k<129;++k)
				sum+=a.at(i,k)*b.at(k,j);
			error=std::max(error,std::abs(sum-p.at(i,j)));
		}
	assert(error<1e-11);
	std::cout<<"product max error "<<error<<'\n';
	fails8<std::logic_error>([&](){a*a;});
	matrix <double> singular={{1.,2.},{2.,4.}};
	fails8<std::invalid_argument>([&](){inverse(singular);});
	assert(!determinant(singular));
	for(int n:{3,31,72})
	{
		matrix <double> m(n,n,0.);
		for(int i=0;i<n;++i)
			for(int j=0;j<n;++j)
				m.at(i,j)=(i==j)+1./256;
		assert(std::abs(determinant(m)-(1+n/256.))<1e-9);
		auto id=m*inverse(m);
		for(int i=0;i<n;++i)
			for(int j=0;j<n;++j)
				assert(std::abs(id.at(i,j)-(i==j))<1e-10);
	}
}
template <unsigned int M>
void series8()
{
	using P=polynomial <M>;
	P f={0,2,3,0,7},a=f;
	a[0]=1;
	for(int n:{2,3,15,47,64,65,117,257,513})
	{
		auto u=inverse(a,n),e=exp(f,n),s=sin(f,n),c=cos(f,n);
		P prefix;
		for(int i=1;i<n;++i)
			prefix[i]=f[i];
		assert(log(e,n)==prefix);
		assert(arctan(tan(f,n),n)==log(e,n)&&arcsin(s,n)==log(e,n));
		for(int i=1;i<n;++i)
		{
			unsigned long long x=0,y=0,z=0,w=0;
			for(int j=1;j<=std::min(i,4);++j)
			{
				x+=1ull*a[j]*u[i-j];
				y+=1ull*j*f[j]*e[i-j];
				z+=1ull*j*f[j]*c[i-j];
				w+=1ull*j*f[j]*s[i-j];
			}
			assert(!((x+u[i])%M)&&y%M==1ull*i*e[i]%M&&z%M==1ull*i*s[i]%M&&!((w+1ull*i*c[i])%M));
		}
	}
	assert(!inverse(f,0).size());
	fails8<std::domain_error>([&](){inverse(f,12);});
	fails8<std::domain_error>([&](){log(f,12);});
	fails8<std::domain_error>([&](){exp(a,12);});
}
int main()
{
	paths8();
	heaps8();
	matrix8();
	dense8();
	numbers8();
	std::jthread a(series8<998244353>),b(series8<469762049>),c(series8<998244353>);
}
