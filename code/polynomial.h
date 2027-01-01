#ifndef CUSTOM_POLYNOMIAL_H
#define CUSTOM_POLYNOMIAL_H
#include "maths.h"
#include <memory>
#include <mutex>
#include <shared_mutex>
template <unsigned int modulus>
class polynomial;
template <typename T> struct get_modulus;
template <unsigned int modulus> struct get_modulus <polynomial<modulus>> {static constexpr unsigned int value=modulus;};
template <typename T> struct get_modulus <const T>:get_modulus<T> {};
template <typename T> struct get_modulus <volatile T>:get_modulus<T> {};
template <typename T> struct get_modulus <T&>:get_modulus<T> {};
template <typename T> struct get_modulus <T&&>:get_modulus<T> {};
template <typename T> struct get_modulus <T*>:get_modulus<T> {};
template <typename ForwardIterator,unsigned int modulus=get_modulus<typename std::iterator_traits<ForwardIterator>::value_type>::value>
polynomial <modulus> multiply(ForwardIterator,ForwardIterator);
template <unsigned int modulus>
class polynomial
{
	template <unsigned int _modulus,typename... Args>
	friend polynomial <_modulus> multiply(const polynomial <_modulus>&,const Args&...);
	template <typename ForwardIterator,unsigned int _modulus>
	friend polynomial <_modulus> multiply(ForwardIterator,ForwardIterator);
	template <unsigned int _modulus>
	friend polynomial <_modulus> differentiate(const polynomial <_modulus>&);
	template <unsigned int _modulus>
	friend polynomial <_modulus> integrate(const polynomial <_modulus>&);
	template <unsigned int _modulus>
	friend polynomial <_modulus> inverse(const polynomial <_modulus>&,std::size_t);
	template <unsigned int _modulus>
	friend polynomial <_modulus> log(const polynomial <_modulus>&,std::size_t);
	template <unsigned int _modulus>
	friend polynomial <_modulus> exp(const polynomial <_modulus>&,std::size_t);
	template <unsigned int _modulus>
	friend polynomial <_modulus> sin(const polynomial <_modulus>&,std::size_t);
	template <unsigned int _modulus>
	friend polynomial <_modulus> cos(const polynomial <_modulus>&,std::size_t);
	template <unsigned int _modulus>
	friend polynomial <_modulus> tan(const polynomial <_modulus>&,std::size_t);
	template <unsigned int _modulus>
	friend polynomial <_modulus> arcsin(const polynomial <_modulus>&,std::size_t);
	template <unsigned int _modulus>
	friend polynomial <_modulus> arctan(const polynomial <_modulus>&,std::size_t);
	template <unsigned int _modulus,typename RandomAccessIterator>
	friend void multipoint_evaluation(const polynomial <_modulus>&,RandomAccessIterator,RandomAccessIterator);
	template <unsigned int _modulus,typename InputIterator1,typename InputIterator2>
	friend polynomial <_modulus> interpolate(InputIterator1 Begin1,InputIterator1 End1,InputIterator2 Begin2,InputIterator2 End2);
	private:
		inline static unsigned int PrimitiveRoot;
		inline static unsigned int root[33],rinv[33];
		inline static std::vector <unsigned int> rot,rat;
		inline static std::size_t powerM,powerR;
		inline static std::shared_mutex sync;
		struct initializer
		{
			initializer()
			{
				static_assert(modulus!=2&&is_prime(modulus),"modulus must be an odd prime number.");
				PrimitiveRoot=primitive_root(modulus);powerM=powerR=1;
				unsigned int c=modulus;
				while(!((c>>=1)&1)) ++powerM;
				root[powerM]=fast_pow(PrimitiveRoot,c,modulus);
				for(std::size_t i=powerM-1;~i;--i) root[i]=1ull*root[i+1]*root[i+1]%modulus;
				rinv[powerM]=fast_pow(root[powerM],modulus-2,modulus);
				for(std::size_t i=powerM-1;~i;--i) rinv[i]=1ull*rinv[i+1]*rinv[i+1]%modulus;
			}
		};
		inline static initializer _;
		static constexpr inline std::size_t bit_width(std::size_t x) {return x?64-__builtin_clzll(x):0;}
		static void updateNTTparameter(std::size_t power)
		{
			std::lock_guard lock(sync);
			if(power>powerM) throw std::overflow_error("Polynomial Multiplication Length Limit Exceeded.");
			if(powerR>=power) return;
			rot.resize(std::size_t(1)<<power-1);
			rat.resize(std::size_t(1)<<power-1);
			rot[0]=rat[0]=1;
			for(std::size_t i=powerR-1;i<power-1;++i) rot[1<<i]=root[i+2];
			for(std::size_t i=1<<powerR-1;i<1<<power-1;++i) rot[i]=1ull*rot[i&i-1]*rot[i&-i]%modulus;
			for(std::size_t i=powerR-1;i<power-1;++i) rat[1<<i]=rinv[i+2];
			for(std::size_t i=1<<powerR-1;i<1<<power-1;++i) rat[i]=1ull*rat[i&i-1]*rat[i&-i]%modulus;
			powerR=power;
		}
		static void NTT(std::vector <unsigned int> &a,std::size_t power)
		{
			std::shared_lock lock(sync);
			a.resize(1<<power);
			for(std::size_t i=a.size()>>1;i;i>>=1)
				for(std::size_t j=0,cur=0;j<a.size();j+=i<<1,++cur)
					for(std::size_t k=0;k<i;++k)
					{
						unsigned long long v=1ull*rot[cur]*a[j+k+i];
						a[j+k+i]=modulus-(v+modulus-a[j+k])%modulus,a[j+k]=(a[j+k]+v)%modulus;
					}
		}
		static void iNTT(std::vector <unsigned int> &a,std::size_t power)
		{
			std::shared_lock lock(sync);
			for(std::size_t i=1;i<a.size();i<<=1)
				for(std::size_t j=0,cur=0;j<a.size();j+=i<<1,++cur)
					for(std::size_t k=0;k<i;++k)
					{
						unsigned long long v=a[j+k+i];
						a[j+k+i]=(a[j+k]-v+(a[j+k]<v?modulus:0))*rat[cur]%modulus,a[j+k]=(a[j+k]+v)%modulus;
					}
			for(std::size_t i=0,inv=modulus-(modulus>>power);i<a.size();++i) a[i]=1ull*a[i]*inv%modulus;
		}
		static void overview(std::size_t &deg,std::size_t &cnt) {}
		template <typename... Args>
		static void overview(std::size_t &deg,std::size_t &cnt,const polynomial <modulus> &a,const Args&... args)
		{
			if(!a.arr.size()) {deg=-1;return;}
			deg+=a.arr.size()-1,cnt+=a.arr.size()!=1;
			overview(deg,cnt,args...);
		}
		static void pure_multiply(std::vector <unsigned int> &ans,unsigned int &c) {if(!ans.size()) ans.emplace_back(1);}
		template <typename... Args>
		static void pure_multiply(std::vector <unsigned int> &ans,unsigned int &c,const polynomial <modulus> &a,const Args&... args)
		{
			if(a.arr.size()==1) c=1ull*c*a.arr[0]%modulus;
			else ans=a.arr;
			pure_multiply(ans,c,args...);
		}
		static void NTT_multiply(std::vector <unsigned int> &ans,unsigned int &c,std::size_t power) {}
		template <typename... Args>
		static void NTT_multiply(std::vector <unsigned int> &ans,unsigned int &c,std::size_t power,const polynomial <modulus> &a,const Args&... args)
		{
			if(a.arr.size()==1) c=1ull*c*a.arr[0]%modulus;
			else
			{
				polynomial <modulus> b=a;b.reform();
				NTT(b.arr,power);
				for(std::size_t i=0;i<1<<power;++i) ans[i]=1ull*ans[i]*b.arr[i]%modulus;
			}
			NTT_multiply(ans,c,power,args...);
		}
		static std::size_t get_inverse(const std::vector <unsigned int> &a,std::size_t n,std::vector <unsigned int> &tmp,std::vector <unsigned int> &ans)
		{
			if(n<=64)
			{
				ans[0]=fast_pow(a[0],modulus-2,modulus);
				for(std::size_t i=1;i<n;++i)
				{
					unsigned long long sum=0;
					for(std::size_t j=1;j<=i;++j)
						sum+=1ull*a[j]*ans[i-j]%modulus;
					ans[i]=1ull*(modulus-sum%modulus)*ans[0]%modulus;
				}
				return 0;
			}
			std::size_t m=n+1>>1,power=bit_width((m<<1)+n-3),powerL=get_inverse(a,m,tmp,ans);
			std::vector <unsigned int>::iterator tmpL=std::copy_n(a.begin(),n,tmp.begin());
			if(n<1<<powerL) std::fill(tmpL,tmp.begin()+(1<<powerL),0);
			std::fill_n(ans.begin()+m,m-2+(m&1),0);
			NTT(tmp,power);NTT(ans,power);
			for(std::size_t i=0;i<1<<power;++i) ans[i]=(modulus-(1ull*tmp[i]*ans[i]+modulus-2)%modulus)*ans[i]%modulus;
			iNTT(ans,power);
			return power;
		}
		static void get_exp(const std::vector <unsigned int> &a,std::size_t n,polynomial <modulus> &ans)
		{
			if(n==1) {ans.arr.emplace_back(1);return;}
			// 用 i*b[i]=sum(j*a[j]*b[i-j]) 启动 Newton 迭代。
			if(n<=64&&powerM>=7)
			{
				unsigned int inv[64]={0,1},d[64];
				ans.arr.resize(n);
				ans.arr[0]=1;
				for(std::size_t i=1;i<n;++i)
				{
					if(i>1) inv[i]=modulus-1ull*(modulus/i)*inv[modulus%i]%modulus;
					d[i]=i<a.size()?1ull*i*a[i]%modulus:0;
					unsigned long long sum=0;
					for(std::size_t j=1;j<=i;++j)
						sum+=1ull*d[j]*ans.arr[i-j]%modulus;
					ans.arr[i]=sum%modulus*inv[i]%modulus;
				}
				return;
			}
			get_exp(a,n+1>>1,ans);
			polynomial <modulus> tmp=log(ans,n);
			tmp.arr.resize(n);tmp.arr[0]=1;
			for(std::size_t i=1;i<n;++i) tmp.arr[i]=(0ull+(i<a.size()?a[i]:0)+modulus-tmp.arr[i])%modulus;
			ans*=tmp;ans.arr.resize(n);
		}
		static void get_len(std::size_t L,std::size_t R,std::size_t rt,std::size_t &len)
		{
			if(L==R) {if(len<rt) len=rt;return;}
			std::size_t mid=L+R>>1;
			get_len(L,mid,rt<<1,len);
			get_len(mid+1,R,rt<<1|1,len);
		}
		static void get_denominator(std::size_t L,std::size_t R,std::size_t rt,std::vector <unsigned int>::iterator a,polynomial <modulus> *Q)
		{
			if(L==R)
			{
				if(a[L]%=modulus) Q[rt]={1,modulus-a[L]};
				else Q[rt]={1};
				return;
			}
			std::size_t mid=L+R>>1,ls=rt<<1,rs=ls|1;
			get_denominator(L,mid,ls,a,Q);
			get_denominator(mid+1,R,rs,a,Q);
			Q[rt]=Q[ls]*Q[rs];
			std::reverse(Q[ls].arr.begin(),Q[ls].arr.end());
			std::reverse(Q[rs].arr.begin(),Q[rs].arr.end());
		}
		static void divide_evaluation(std::size_t L,std::size_t R,std::size_t rt,std::vector <unsigned int>::iterator a,polynomial <modulus> *Q,polynomial <modulus> &f)
		{
			if(L==R) {a[L]=f.arr.empty()?0:f.arr[0];return;}
			std::size_t mid=L+R>>1,ls=rt<<1,rs=ls|1,lsize=Q[ls].arr.size(),rsize=Q[rs].arr.size(),power=bit_width(f.arr.size()+std::max(lsize,rsize)-2);
			if(R-L<32&&power<=powerM)
			{
				// 只计算两侧递归实际读取的中间系数，省去小节点的五次变换。
				auto middle=[&](polynomial &q,std::size_t count)
				{
					unsigned int data[32];
					auto width=q.arr.size();
					for(std::size_t i=0;i<count;++i)
					{
						unsigned long long sum=0;
						for(std::size_t j=0;j<width&&i+j<f.arr.size();++j)
							sum+=1ull*f.arr[i+j]*q.arr[width-1-j]%modulus;
						data[i]=sum%modulus;
					}
					q.arr.assign(data,data+count);
				};
				middle(Q[rs],mid-L+1);
				middle(Q[ls],R-mid);
				divide_evaluation(L,mid,ls,a,Q,Q[rs]);
				divide_evaluation(mid+1,R,rs,a,Q,Q[ls]);
				return;
			}
			if(power<=1) Q[ls]*=f,Q[rs]*=f;
			else
			{
				NTT(f.arr,power);NTT(Q[ls].arr,power);NTT(Q[rs].arr,power);
				for(std::size_t i=0;i<1<<power;++i) Q[ls].arr[i]=1ull*f.arr[i]*Q[ls].arr[i]%modulus;
				for(std::size_t i=0;i<1<<power;++i) Q[rs].arr[i]=1ull*f.arr[i]*Q[rs].arr[i]%modulus;
				iNTT(Q[ls].arr,power);iNTT(Q[rs].arr,power);
			}
			Q[rs].arr.assign(Q[rs].arr.begin()+std::min(rsize-1,Q[rs].arr.size()),Q[rs].arr.begin()+std::min(rsize+mid-L,Q[rs].arr.size()));
			Q[ls].arr.assign(Q[ls].arr.begin()+std::min(lsize-1,Q[ls].arr.size()),Q[ls].arr.begin()+std::min(lsize-1+R-mid,Q[ls].arr.size()));
			divide_evaluation(L,mid,ls,a,Q,Q[rs]);
			divide_evaluation(mid+1,R,rs,a,Q,Q[ls]);
		}
		static void get_evaluation(std::vector <unsigned int>::iterator f,std::vector <unsigned int>::iterator a,std::size_t n,const polynomial *factors=nullptr)
		{
			bool flag=false;
			for(std::size_t i=0;i<n;++i) if(flag=f[i]) break;
			if(!flag) {for(std::size_t i=0;i<n;++i) a[i]=0;return;}
			std::size_t len=0;
			get_len(0,n-1,1,len);
			auto Q_storage=std::make_unique<polynomial<modulus>[]>(len+1);
			auto *Q=Q_storage.get();
			if(factors)
			{
				// 插值已建立乘积树。根取倒序，其余节点略去零点产生的 x 因子。
				Q[1].arr.assign(factors[1].arr.rbegin(),factors[1].arr.rend());
				for(std::size_t i=2;i<=len;++i)
				{
					const auto &row=factors[i].arr;
					auto it=row.begin();
					while(it!=row.end()&&!(*it%modulus)) ++it;
					Q[i].arr.assign(it,row.end());
				}
			}
			else get_denominator(0,n-1,1,a,Q);
			Q[1]=inverse(Q[1],n+1);
			std::reverse(Q[1].arr.begin(),Q[1].arr.end());
			polynomial <modulus> F(f,f+n);
			F*=Q[1];F.arr.erase(F.arr.begin(),F.arr.begin()+(Q[1].arr.size()-1));
			divide_evaluation(0,n-1,1,a,Q,F);
		}
		static void initialize_evaluation(std::vector <unsigned int>::iterator fBegin,std::vector <unsigned int>::iterator fEnd,std::vector <unsigned int>::iterator aBegin,std::vector <unsigned int>::iterator aEnd)
		{
			std::size_t n=fEnd-fBegin,m=aEnd-aBegin;
			if(1ull*n*m<=65536||(powerM>=10&&std::min(n,m)<=128))
			{
				for(std::vector <unsigned int>::iterator p=aBegin;p!=aEnd;++p)
				{
					unsigned int ans=0;
					for(std::vector <unsigned int>::iterator q=fEnd;q!=fBegin;--q) ans=(1ull*ans**p+*(q-1))%modulus;
					*p=ans;
				}
				return;
			}
			if(m<n)
			{
				std::vector <unsigned int> ans(m),base;base.reserve(m);
				std::vector <unsigned int>::iterator q=fEnd;
				for(std::vector <unsigned int>::iterator p=aBegin;p!=aEnd;++p) base.emplace_back(fast_pow(*p,m,modulus));
				for(;q-fBegin>=m;q-=m)
				{
					std::vector <unsigned int> tmp(aBegin,aEnd);
					get_evaluation(q-m,tmp.begin(),m);
					for(std::size_t i=0;i<m;++i) ans[i]=(1ull*ans[i]*base[i]+tmp[i])%modulus;
				}
				if(q!=fBegin)
				{
					for(std::size_t i=0;i<m;++i) base[i]=fast_pow(aBegin[i],q-fBegin,modulus);
					initialize_evaluation(fBegin,q,aBegin,aEnd);
					for(std::size_t i=0;i<m;++i) ans[i]=(1ull*ans[i]*base[i]+aBegin[i])%modulus;
				}
				std::copy(ans.begin(),ans.end(),aBegin);
			}
			else
			{
				std::vector <unsigned int>::iterator p=aBegin;
				for(;aEnd-p>=n;p+=n) get_evaluation(fBegin,p,n);
				if(p!=aEnd) initialize_evaluation(fBegin,fEnd,p,aEnd);
			}
		}
		static void get_coefficient(std::size_t L,std::size_t R,std::size_t rt,const std::vector <unsigned int> &a,polynomial <modulus> *F)
		{
			if(L==R) {F[rt]={modulus-a[L]%modulus,1};return;}
			std::size_t mid=L+R>>1,ls=rt<<1,rs=ls|1;
			get_coefficient(L,mid,ls,a,F);
			get_coefficient(mid+1,R,rs,a,F);
			F[rt]=F[ls]*F[rs];
		}
		static polynomial <modulus> get_interpolation(std::size_t L,std::size_t R,std::size_t rt,const std::vector <unsigned int> &a,polynomial <modulus> *F)
		{
			if(L==R) return {a[L]};
			std::size_t mid=L+R>>1,ls=rt<<1,rs=ls|1;
			return get_interpolation(L,mid,ls,a,F)*F[rs]+get_interpolation(mid+1,R,rs,a,F)*F[ls];
		}
		std::vector <unsigned int> arr;
	public:
		polynomial() {(void)_;}
		polynomial(std::initializer_list <unsigned int> init):arr(init) {(void)_;}
		template <typename InputIterator>
		polynomial(InputIterator Begin,InputIterator End):arr(Begin,End) {(void)_;}
		std::size_t size() const {return arr.size();}
		void clear() {arr.clear();}
		void reform()
		{
			for(unsigned int &i:arr) i%=modulus;
			std::size_t size=arr.size();
			while(size&&!arr[size-1]) --size;
			arr.resize(size);
		}
		unsigned int operator [](std::size_t index) const
		{
			if(arr.size()<=index) throw std::overflow_error("Memory Index Overflow in \"const polynomial\".");
			return arr[index];
		}
		unsigned int &operator [](std::size_t index) {if(arr.size()<=index) arr.resize(index+1);return arr[index];}
		unsigned int operator ()(std::size_t x) const
		{
			unsigned int ans=0;
			x%=modulus;
			for(auto p=arr.rbegin();p!=arr.rend();++p) ans=(1ull*ans*x+*p)%modulus;
			return ans;
		}
		template <unsigned int _modulus>
		friend bool operator !=(const polynomial <_modulus>&,const polynomial <_modulus>&);
		polynomial operator +() const {return *this;}
		polynomial operator -() const
		{
			polynomial <modulus> ans=*this;
			for(std::size_t i=0;i<arr.size();++i) ans.arr[i]=(ans.arr[i]%=modulus)?modulus-ans.arr[i]:0;
			std::size_t size=ans.arr.size();
			while(size&&!ans.arr[size-1]) --size;
			ans.arr.resize(size);
			return ans;
		}
		polynomial &operator +=(const polynomial &rhs)
		{
			arr.resize(std::max(arr.size(),rhs.arr.size()));
			for(std::size_t i=0;i<rhs.arr.size();++i) arr[i]=(0ull+arr[i]+rhs.arr[i])%modulus;
			std::size_t size=arr.size();
			while(size&&!arr[size-1]) --size;
			arr.resize(size);
			return *this;
		}
		polynomial &operator -=(const polynomial &rhs)
		{
			arr.resize(std::max(arr.size(),rhs.arr.size()));
			for(std::size_t i=0;i<rhs.arr.size();++i) arr[i]=(0ull+arr[i]+modulus-rhs.arr[i]%modulus)%modulus;
			std::size_t size=arr.size();
			while(size&&!arr[size-1]) --size;
			arr.resize(size);
			return *this;
		}
		polynomial &operator *=(const polynomial &rhs)
		{
			polynomial <modulus> tmp=rhs;reform();tmp.reform();
			if(!arr.size()) return *this;
			if(!tmp.arr.size()) return *this=polynomial <modulus>();
			if(tmp.arr.size()==1)
			{
				for(std::size_t i=0;i<arr.size();++i) arr[i]=1ull*arr[i]*tmp.arr[0]%modulus;
				return *this;
			}
			if(arr.size()==1)
			{
				std::size_t c=arr[0];arr.swap(tmp.arr);
				for(std::size_t i=0;i<arr.size();++i) arr[i]=1ull*arr[i]*c%modulus;
				return *this;
			}
			if(arr.size()<=256/tmp.arr.size()||
				(std::min(arr.size(),tmp.arr.size())<=12||arr.size()<=1024/tmp.arr.size())&&bit_width(arr.size()+tmp.arr.size()-2)<=powerM)
			{
				std::vector <unsigned int> product(arr.size()+tmp.arr.size()-1);
				for(std::size_t i=0;i<arr.size();++i)
					for(std::size_t j=0;j<tmp.arr.size();++j)
						product[i+j]=(product[i+j]+1ull*arr[i]*tmp.arr[j])%modulus;
				arr.swap(product);
				return *this;
			}
			std::size_t power=bit_width(arr.size()+tmp.arr.size()-2);
			bool square=this==&rhs||arr==tmp.arr;
			updateNTTparameter(power);NTT(arr,power);
			if(!square) NTT(tmp.arr,power);
			const auto &right=square?arr:tmp.arr;
			for(std::size_t i=0;i<arr.size();++i)
				arr[i]=1ull*arr[i]*right[i]%modulus;
			iNTT(arr,power);
			std::size_t size=arr.size();
			while(size&&!arr[size-1]) --size;
			arr.resize(size);
			return *this;
		}
		polynomial &operator /=(const polynomial &rhs)
		{
			polynomial <modulus> tmp=rhs;tmp.reform();
			if(tmp.arr.empty()) throw std::domain_error("Division by 0 in polynomial.");
			reform();
			if(arr.size()<tmp.arr.size()) arr.clear();
			else
			{
				std::size_t size=arr.size()-tmp.arr.size()+1;
				std::reverse(arr.begin(),arr.end());
				std::reverse(tmp.arr.begin(),tmp.arr.end());
				*this*=inverse(tmp,size);
				std::reverse(arr.begin(),arr.begin()+size);
				while(size&&!arr[size-1]) --size;
				arr.resize(size);
			}
			return *this;
		}
		polynomial &operator %=(const polynomial &rhs) {polynomial <modulus> tmp=*this/rhs;tmp*=rhs;return *this-=tmp;}
};
template <unsigned int modulus>
bool operator !=(const polynomial <modulus> &lhs,const polynomial <modulus> &rhs)
{
	std::size_t size;
	if(lhs.arr.size()<rhs.arr.size())
	{
		for(std::size_t i=lhs.arr.size();i<rhs.arr.size();++i) if(rhs.arr[i]%modulus) return true;
		size=lhs.arr.size();
	}
	else
	{
		for(std::size_t i=rhs.arr.size();i<lhs.arr.size();++i) if(lhs.arr[i]%modulus) return true;
		size=rhs.arr.size();
	}
	for(std::size_t i=0;i<size;++i) if(lhs.arr[i]%modulus!=rhs.arr[i]%modulus) return true;
	return false;
}
template <unsigned int modulus>
bool operator ==(const polynomial <modulus> &lhs,const polynomial <modulus> &rhs) {return !(lhs!=rhs);}
template <unsigned int modulus>
polynomial <modulus> operator +(const polynomial <modulus> &lhs,const polynomial <modulus> &rhs) {return polynomial(lhs)+=rhs;}
template <unsigned int modulus>
polynomial <modulus> operator -(const polynomial <modulus> &lhs,const polynomial <modulus> &rhs) {return polynomial(lhs)-=rhs;}
template <unsigned int modulus>
polynomial <modulus> operator *(const polynomial <modulus> &lhs,const polynomial <modulus> &rhs) {return polynomial(lhs)*=rhs;}
template <unsigned int modulus>
polynomial <modulus> operator /(const polynomial <modulus> &lhs,const polynomial <modulus> &rhs) {return polynomial(lhs)/=rhs;}
template <unsigned int modulus>
polynomial <modulus> operator %(const polynomial <modulus> &lhs,const polynomial <modulus> &rhs) {return polynomial(lhs)%=rhs;}
template <unsigned int modulus,typename... Args>
polynomial <modulus> multiply(const polynomial <modulus> &a,const Args&... args)
{
	std::size_t deg=0,cnt=0;
	unsigned int c=1;
	polynomial <modulus>::overview(deg,cnt,a,args...);
	if(!~deg) return polynomial <modulus>();
	polynomial <modulus> ans;
	if(cnt<=1) polynomial <modulus>::pure_multiply(ans.arr,c,a,args...);
	else
	{
		std::size_t power=polynomial <modulus>::bit_width(deg);
		polynomial <modulus>::updateNTTparameter(power);
		ans.arr.resize(1<<power,1);
		polynomial <modulus>::NTT_multiply(ans.arr,c,power,a,args...);
		polynomial <modulus>::iNTT(ans.arr,power);
	}
	for(std::size_t i=0;i<ans.arr.size();++i) ans.arr[i]=1ull*ans.arr[i]*c%modulus;
	std::size_t size=ans.arr.size();
	while(size&&!ans.arr[size-1]) --size;
	ans.arr.resize(size);
	return ans;
}
template <typename ForwardIterator,unsigned int modulus>
polynomial <modulus> multiply(ForwardIterator Begin,ForwardIterator End)
{
	std::size_t deg=0,cnt=0;
	unsigned int c=1;
	for(ForwardIterator i=Begin;i!=End;++i)
		if(i->arr.size()) deg+=i->arr.size()-1,cnt+=i->arr.size()!=1;
		else {deg=-1;break;}
	if(!~deg) return polynomial <modulus>();
	polynomial <modulus> ans;
	if(cnt>=8&&polynomial <modulus>::bit_width(deg)<=polynomial <modulus>::powerM)
	{
		// 每层只保存一个部分积，避免将每个短因子都补齐到最终长度。
		std::vector <polynomial<modulus>> partial;
		std::size_t total=0;
		for(auto it=Begin;it!=End;++it)
		{
			if(it->arr.size()==1) {c=1ull*c*it->arr[0]%modulus;continue;}
			polynomial <modulus> term=*it;
			std::size_t level=0;
			for(auto mask=total++;mask&1;mask>>=1,++level)
				term*=partial[level];
			if(level==partial.size()) partial.emplace_back();
			partial[level]=std::move(term);
		}
		ans.arr.push_back(c);
		for(std::size_t i=0;total;++i,total>>=1)
			if(total&1) ans*=partial[i];
		return ans;
	}
	if(cnt<=1)
	{
		for(ForwardIterator i=Begin;i!=End;++i)
			if(i->arr.size()==1) c=1ull*c*i->arr[0]%modulus;
			else ans=*i;
		if(!ans.arr.size()) ans.arr.emplace_back(1);
	}
	else
	{
		std::size_t power=polynomial <modulus>::bit_width(deg);
		polynomial <modulus>::updateNTTparameter(power);
		ans.arr.resize(1<<power,1);
		for(ForwardIterator i=Begin;i!=End;++i)
			if(i->arr.size()==1) c=1ull*c*i->arr[0]%modulus;
			else
			{
				polynomial <modulus> a=*i;a.reform();
				polynomial <modulus>::NTT(a.arr,power);
				for(std::size_t j=0;j<1<<power;++j) ans.arr[j]=1ull*ans.arr[j]*a.arr[j]%modulus;
			}
		polynomial <modulus>::iNTT(ans.arr,power);
	}
	for(std::size_t i=0;i<ans.arr.size();++i) ans.arr[i]=1ull*ans.arr[i]*c%modulus;
	std::size_t size=ans.arr.size();
	while(size&&!ans.arr[size-1]) --size;
	ans.arr.resize(size);
	return ans;
}
template <unsigned int modulus>
polynomial <modulus> differentiate(const polynomial <modulus> &a)
{
	if(!a.arr.size()) return polynomial <modulus>();
	polynomial <modulus> b;b.arr.reserve(a.arr.size()-1);
	for(std::size_t i=1;i<a.arr.size();++i) b.arr.emplace_back(1ull*i*a.arr[i]%modulus);
	std::size_t size=b.arr.size();
	while(size&&!b.arr[size-1]) --size;
	b.arr.resize(size);
	return b;
}
template <unsigned int modulus>
polynomial <modulus> integrate(const polynomial <modulus> &a)
{
	if(a.size()>=modulus) throw std::domain_error("Non-invertible integration denominator.");
	polynomial <modulus> b;
	b.arr.resize(a.size()+1);
	if(a.size()) b.arr[1]=1;
	for(std::size_t i=2;i<=a.size();++i)
		b.arr[i]=modulus-1ull*(modulus/i)*b.arr[modulus%i]%modulus;
	for(std::size_t i=1;i<=a.size();++i)
		b.arr[i]=1ull*b.arr[i]*a.arr[i-1]%modulus;
	std::size_t size=b.arr.size();
	while(size&&!b.arr[size-1]) --size;
	b.arr.resize(size);
	return b;
}
template <unsigned int modulus>
polynomial <modulus> inverse(const polynomial <modulus> &a,std::size_t n)
{
	if(!n) return polynomial <modulus>();
	if(!a.arr.size()||!(a.arr[0]%modulus)) throw std::domain_error("There exists no inverse for this polynomial.");
	if(n==1) return polynomial <modulus>({fast_pow(a.arr[0],modulus-2,modulus)});
	std::size_t power=polynomial <modulus>::bit_width((n+1>>1<<1)+n-3);
	polynomial <modulus> ans;
	std::vector <unsigned int> _a(a.arr.begin(),a.arr.begin()+std::min(n,a.arr.size())),tmp(1<<power);
	for(std::size_t i=0;i<_a.size();++i) _a[i]%=modulus;
	_a.resize(n);ans.arr.resize(1<<power);
	polynomial <modulus>::updateNTTparameter(power);
	polynomial <modulus>::get_inverse(_a,n,tmp,ans.arr);
	while(n&&!ans.arr[n-1]) --n;
	ans.arr.resize(n);
	return ans;
}
template <unsigned int modulus>
polynomial <modulus> log(const polynomial <modulus> &a,std::size_t n)
{
	if(n>modulus) throw std::domain_error("Cannot define logarithm for this degree.");
	if(!n) return polynomial <modulus>();
	if(!a.arr.size()||a.arr[0]%modulus!=1) throw std::domain_error("There exists no logarithm for this polynomial.");
	if(n==1||a.arr.size()<2) return polynomial <modulus>();
	polynomial <modulus> d;
	d.arr.resize(std::min(n,a.arr.size())-1);
	for(std::size_t i=0;i<d.arr.size();++i)
		d.arr[i]=1ull*(i+1)*a.arr[i+1]%modulus;
	while(!d.arr.empty()&&!d.arr.back()) d.arr.pop_back();
	if(d.arr.empty()) return d;
	d*=inverse(a,n-1);
	if(d.size()>=n) d.arr.resize(n-1);
	return integrate(d);
}
template <unsigned int modulus>
polynomial <modulus> exp(const polynomial <modulus> &a,std::size_t n)
{
	if(n>modulus) throw std::domain_error("Cannot define exponent for this degree.");
	if(!n) return polynomial <modulus>();
	if(!a.arr.size()) return polynomial <modulus>({1});
	if(a.arr[0]%modulus) throw std::domain_error("There exists no exponent for this polynomial.");
	polynomial <modulus> ans;
	polynomial <modulus>::get_exp(a.arr,n,ans);
	while(n&&!ans.arr[n-1]) --n;
	ans.arr.resize(n);
	return ans;
}
template <unsigned int modulus>
polynomial <modulus> sin(const polynomial <modulus> &a,std::size_t n)
{
	if(n>modulus) throw std::domain_error("Cannot define sine for this degree.");
	if(!n||!a.arr.size()) return polynomial <modulus>();
	if(a.arr[0]%modulus) throw std::domain_error("There exists no sine for this polynomial.");
	if(modulus>>1&1) throw std::overflow_error("Polynomial Multiplication Length Limit Exceeded.");
	static unsigned int I=fast_pow(polynomial <modulus>::PrimitiveRoot,modulus>>2,modulus);
	polynomial <modulus> u,v;
	std::size_t size=a.arr.size()<n?a.arr.size():n;
	u.arr.reserve(size),v.arr.reserve(size);
	for(std::size_t i=0;i<size;++i) u.arr.emplace_back(1ull*I*a.arr[i]%modulus),v.arr.emplace_back(modulus-u.arr[i]);
	u=exp(u,n);u-=exp(v,n);
	for(std::size_t i=0;i<u.arr.size();++i)
	{
		static unsigned int inv=fast_pow(2ull*I%modulus,modulus-2,modulus);
		u.arr[i]=1ull*inv*u.arr[i]%modulus;
	}
	return u;
}
template <unsigned int modulus>
polynomial <modulus> cos(const polynomial <modulus> &a,std::size_t n)
{
	if(n>modulus+1) throw std::domain_error("Cannot define cosine for this degree.");
	if(!n) return polynomial <modulus>();
	if(!a.arr.size()) return polynomial <modulus>({1});
	if(a.arr[0]%modulus) throw std::domain_error("There exists no cosine for this polynomial.");
	if(modulus>>1&1) throw std::overflow_error("Polynomial Multiplication Length Limit Exceeded.");
	static unsigned int I=fast_pow(polynomial <modulus>::PrimitiveRoot,modulus>>2,modulus);
	polynomial <modulus> u,v;
	std::size_t size=a.arr.size()<n?a.arr.size():n;
	u.arr.reserve(size),v.arr.reserve(size);
	for(std::size_t i=0;i<size;++i) u.arr.emplace_back(1ull*I*a.arr[i]%modulus),v.arr.emplace_back(modulus-u.arr[i]);
	u=exp(u,n);u+=exp(v,n);
	for(std::size_t i=0;i<u.arr.size();++i)
	{
		static unsigned int inv=fast_pow(2,modulus-2,modulus);
		u.arr[i]=1ull*inv*u.arr[i]%modulus;
	}
	return u;
}
template <unsigned int modulus>
polynomial <modulus> tan(const polynomial <modulus> &a,std::size_t n)
{
	if(n>modulus) throw std::domain_error("Cannot define tangent for this degree.");
	if(!n||!a.arr.size()) return polynomial <modulus>();
	if(a.arr[0]%modulus) throw std::domain_error("There exists no tangent for this polynomial.");
	if(modulus>>1&1) throw std::overflow_error("Polynomial Multiplication Length Limit Exceeded.");
	static unsigned int I=fast_pow(polynomial <modulus>::PrimitiveRoot,modulus>>2,modulus);
	polynomial <modulus> u,v;
	std::size_t size=a.arr.size()<n?a.arr.size():n;
	u.arr.reserve(size),v.arr.reserve(size);
	for(std::size_t i=0;i<size;++i) u.arr.emplace_back(1ull*I*a.arr[i]%modulus),v.arr.emplace_back(modulus-u.arr[i]);
	u=exp(u,n),v=exp(v,n);
	u=(v-u)*inverse(u+v,n);
	if(n>u.arr.size()) n=u.arr.size();
	while(n&&!u.arr[n-1]) --n;
	u.arr.resize(n);
	for(std::size_t i=0;i<n;++i) u.arr[i]=1ull*I*u.arr[i]%modulus;
	return u;
}
template <unsigned int modulus>
polynomial <modulus> arcsin(const polynomial <modulus> &a,std::size_t n)
{
	if(n>modulus) throw std::domain_error("Cannot define arcsine for this degree.");
	if(!n||!a.arr.size()) return polynomial <modulus>();
	if(a.arr[0]%modulus) throw std::domain_error("There exists no arcsine for this polynomial.");
	polynomial <modulus> prefix;
	prefix.arr.assign(a.arr.begin(),a.arr.begin()+std::min(n,a.arr.size()));
	polynomial <modulus> tmp=prefix*prefix;
	if(!tmp.arr.size()) return polynomial <modulus>();
	tmp.arr[0]=1;
	for(std::size_t i=2;i<tmp.arr.size();++i) tmp.arr[i]=modulus-tmp.arr[i];
	tmp=log(tmp,n);
	for(std::size_t i=1;i<tmp.arr.size();++i)
	{
		static unsigned int inv=fast_pow(modulus-2,modulus-2,modulus);
		tmp.arr[i]=1ull*inv*tmp.arr[i]%modulus;
	}
	tmp=exp(tmp,n);tmp*=differentiate(prefix);
	n=tmp.arr.size()<n-1?tmp.arr.size():n-1;
	while(n&&!tmp.arr[n-1]) --n;
	tmp.arr.resize(n);
	return integrate(tmp);
}
template <unsigned int modulus>
polynomial <modulus> arctan(const polynomial <modulus> &a,std::size_t n)
{
	if(n>modulus) throw std::domain_error("Cannot define arctangent for this degree.");
	if(!n||!a.arr.size()) return polynomial <modulus>();
	if(a.arr[0]%modulus) throw std::domain_error("There exists no arctangent for this polynomial.");
	polynomial <modulus> prefix;
	prefix.arr.assign(a.arr.begin(),a.arr.begin()+std::min(n,a.arr.size()));
	polynomial <modulus> tmp=prefix*prefix;
	if(!tmp.arr.size()) return polynomial <modulus>();
	tmp.arr[0]=1;
	tmp=inverse(tmp,n);tmp*=differentiate(prefix);
	n=tmp.arr.size()<n-1?tmp.arr.size():n-1;
	while(n&&!tmp.arr[n-1]) --n;
	tmp.arr.resize(n);
	return integrate(tmp);
}
template <unsigned int modulus,typename ForwardIterator>
void multipoint_evaluation(const polynomial <modulus> &a,ForwardIterator Begin,ForwardIterator End)
{
	if(Begin==End) return;
	polynomial <modulus> f=a;f.reform();
	if(f.arr.empty()) {for(ForwardIterator i=Begin;i!=End;++i) *i=0;return;}
	std::vector <unsigned int> tmp(Begin,End);
	polynomial <modulus>::initialize_evaluation(f.arr.begin(),f.arr.end(),tmp.begin(),tmp.end());
	std::vector <unsigned int>::iterator it=tmp.begin();
	for(ForwardIterator i=Begin;i!=End;++i,++it) *i=*it;
}
template <unsigned int modulus,typename InputIterator1,typename InputIterator2>
polynomial <modulus> interpolate(InputIterator1 Begin1,InputIterator1 End1,InputIterator2 Begin2,InputIterator2 End2)
{
	if(Begin1==End1&&Begin2==End2) return polynomial <modulus>();
	if(Begin1==End1||Begin2==End2) throw std::invalid_argument("The two sequences passed in are of unequal length.");
	std::vector <unsigned int> c(Begin1,End1);
	std::size_t len=0;
	polynomial <modulus>::get_len(0,c.size()-1,1,len);
	auto F_storage=std::make_unique<polynomial<modulus>[]>(len+1);
	auto *F=F_storage.get();
	polynomial <modulus>::get_coefficient(0,c.size()-1,1,c,F);
	auto derivative=differentiate(F[1]);
	if(c.size()>256&&derivative.size()==c.size())
		polynomial <modulus>::get_evaluation(derivative.arr.begin(),c.begin(),c.size(),F);
	else multipoint_evaluation(derivative,c.begin(),c.end());
	std::vector <unsigned int> prefix(c.size()+1,1);
	for(std::size_t i=0;i<c.size();++i)
	{
		if(!c[i]) throw std::invalid_argument("Duplicate independent variables are not allowed in \"interpolate\".");
		prefix[i+1]=1ull*prefix[i]*c[i]%modulus;
	}
	unsigned int inv=fast_pow(prefix.back(),modulus-2,modulus);
	for(std::size_t i=c.size();i;)
	{
		--i;
		unsigned int next=1ull*inv*c[i]%modulus;
		c[i]=1ull*inv*prefix[i]%modulus;
		inv=next;
	}
	std::size_t index=0;
	for(;Begin2!=End2&&index<c.size();++Begin2,++index)
		c[index]=1ull**Begin2*c[index]%modulus;
	if(index!=c.size()||Begin2!=End2) throw std::invalid_argument("The two sequences passed in are of unequal length.");
	return polynomial <modulus>::get_interpolation(0,c.size()-1,1,c,F);
}
#endif
