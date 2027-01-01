#ifndef CUSTOM_FASTIO_H
#define CUSTOM_FASTIO_H
#include <atomic>
#include <limits>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <deque>
#include <stdexcept>
#include <iostream>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <type_traits>
class inth;
class PrivateFastioInput;
inline bool readSeparator[256]={0,0,0,0,0,0,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1};
template <typename T>
class buffer
{
	friend class PrivateFastioInput;
	template <typename U>
	friend std::size_t fwrite(buffer <U>&,const inth&);
	template <typename S,typename U,typename>
	friend std::size_t fwrite(buffer<S>&,U);
private:
	struct control_block
	{
		std::deque <T> data;
		std::size_t consumed=0;
		std::shared_mutex sync;
	};
	std::atomic <std::shared_ptr<control_block>> state;
public:
	buffer():state(std::make_shared<control_block>()) {}
	buffer(const buffer &rhs) noexcept:state(rhs.state.load()) {}
	buffer &operator =(const buffer &rhs) noexcept
	{
		if(this!=&rhs) state.store(rhs.state.load());
		return *this;
	}
	buffer <T> operator *() const
	{
		auto CB=state.load();
		std::shared_lock lock(CB->sync);
		buffer <T> ans;
		ans.state.load()->data=CB->data;
		ans.state.load()->consumed=CB->consumed;
		return ans;
	}
	template <typename... Args>
	void emplace(Args &&...args)
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		CB->data.emplace_back(std::forward<Args>(args)...);
	}
	template <typename S>
	bool get(S &value)
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		if(CB->data.empty()) return false;
		value=std::move(CB->data.front());
		CB->data.pop_front();
		++CB->consumed;
		return true;
	}
	template <typename... Args>
	bool unget(Args &&...args)
	{
		auto CB=state.load();
		std::lock_guard lock(CB->sync);
		if(!CB->consumed) return false;
		CB->data.emplace_front(std::forward<Args>(args)...);
		--CB->consumed;
		return true;
	}
};
template <typename T,typename=std::enable_if_t<std::is_integral_v<T>>>
std::size_t fwrite(FILE*,T);
template <typename S,typename T,typename=std::enable_if_t<std::is_integral_v<T>>>
std::size_t fwrite(buffer <S>&,T);
class PrivateFastioContent
{
	template <typename T,typename>
	friend std::size_t fwrite(FILE*,T);
	template <typename S,typename T,typename>
	friend std::size_t fwrite(buffer<S>&,T);
	#ifdef unlock_fastio
	friend int GETC(FILE*);
	friend int UNGETC(int,FILE*);
	inline static char buf[unlock_fastio],*L,*R;
	inline static FILE *fileR;
	#endif
	template <typename T,bool>
	struct MakeUnsigned {using type=T;};
	template <typename T>
	struct MakeUnsigned <T,false> {using type=std::make_unsigned_t<T>;};
	template <typename T,typename Emit>
	static std::size_t emit_number(T value,Emit emit)
	{
		using U=typename MakeUnsigned<T,std::is_same_v<T,bool>>::type;
		U x=value;
		bool negative=value<0;
		if(negative) x=U(0)-x;
		char digits[3*sizeof(T)+1];
		std::size_t n=0;
		do
		{
			digits[n++]='0'+x%10;
			x/=10;
		}
		while(x);
		if(negative) digits[n++]='-';
		std::size_t size=n;
		while(n) emit(digits[--n]);
		return size;
	}
};
#ifdef unlock_fastio
#if unlock_fastio<=0
#error "unlock_fastio" must be a positive integer.
#endif
inline int GETC(FILE *file)
{
	if(!PrivateFastioContent::fileR) PrivateFastioContent::fileR=file;
	if(PrivateFastioContent::fileR!=file) throw std::invalid_argument("<fastio.h> has been unlocked, so the input file cannot be changed.");
	if(PrivateFastioContent::L==PrivateFastioContent::R) PrivateFastioContent::R=(PrivateFastioContent::L=PrivateFastioContent::buf)+fread(PrivateFastioContent::buf,1,unlock_fastio,file);
	return PrivateFastioContent::L==PrivateFastioContent::R?EOF:(unsigned char)*PrivateFastioContent::L++;
}
#define getc GETC
#define fgetc GETC
inline int UNGETC(int ch,FILE *file)
{
	if(ch<0||ch>255||PrivateFastioContent::L==PrivateFastioContent::buf) return EOF;
	if(PrivateFastioContent::fileR!=file) throw std::invalid_argument("<fastio.h> has been unlocked, so the input file cannot be changed.");
	*--PrivateFastioContent::L=ch;
	return ch;
}
#define ungetc UNGETC
#endif
template <typename T,typename... Args,
typename=std::enable_if_t<std::is_same_v<T,char*>||std::is_same_v<T,signed char*>||std::is_same_v<T,unsigned char*>
||std::is_pointer_v<T>&&std::is_integral_v<std::remove_pointer_t<T>>||std::is_pointer_v<T>&&std::is_floating_point_v<std::remove_pointer_t<T>>
||std::is_same_v<T,inth*>
>>
inline std::size_t fread(FILE *file,T ptr,Args... args);
template <typename S,typename T,typename... Args,
typename=std::enable_if_t<std::is_same_v<T,char*>||std::is_same_v<T,signed char*>||std::is_same_v<T,unsigned char*>
||std::is_pointer_v<T>&&std::is_integral_v<std::remove_pointer_t<T>>||std::is_pointer_v<T>&&std::is_floating_point_v<std::remove_pointer_t<T>>
||std::is_same_v<T,inth*>
>>
inline std::size_t fread(buffer <S> &buf,T ptr,Args... args);
class PrivateFastioInput
{
	PrivateFastioInput()=delete;
	template <typename T,typename... Args,typename>
	friend std::size_t fread(FILE*,T,Args...);
	template <typename S,typename T,typename... Args,typename>
	friend std::size_t fread(buffer<S>&,T,Args...);
	template <typename T,typename Next>
	static bool read_integer(T &result,int &ch,Next next)
	{
		bool negative=false;
		while(ch<'0'||ch>'9'||readSeparator[ch])
		{
			if(ch==EOF) return false;
			negative=ch=='-'&&!readSeparator[ch];
			ch=next();
		}
		unsigned long long value=ch-'0';
		unsigned int base=10;
		ch=next();
		if(!value&&ch!=EOF&&!readSeparator[(unsigned char)ch])
		{
			if(ch=='x'||ch=='X') base=16;
			else if(ch=='b'||ch=='B') base=2;
			else if(ch=='o'||ch=='O') base=8;
			if(base!=10) ch=next();
		}
		while(ch!=EOF&&!readSeparator[(unsigned char)ch])
		{
			unsigned int digit;
			if('0'<=ch&&ch<='9') digit=ch-'0';
			else if('a'<=ch&&ch<='f') digit=ch-'a'+10;
			else if('A'<=ch&&ch<='F') digit=ch-'A'+10;
			else break;
			if(digit>=base) break;
			value=value*base+digit;
			ch=next();
		}
		result=negative?0ull-value:value;
		return true;
	}
	template <typename T,typename Next>
	static bool read_float(T &value,int &ch,Next next)
	{
		bool sym=false;
		while(ch<'0'||ch>'9'||readSeparator[(unsigned char)ch])
		{
			if(ch==EOF) return false;
			if(ch=='.'&&!readSeparator[(unsigned char)ch]) break;
			sym=ch=='-'&&!readSeparator[(unsigned char)ch];
			ch=next();
		}
		value=0;
		while('0'<=ch&&ch<='9'&&!readSeparator[(unsigned char)ch]) value=value*10+(sym?'0'-ch:ch-'0'),ch=next();
		if(ch=='.'&&!readSeparator[(unsigned char)ch])
		{
			ch=next();
			auto base=value;base=0.1;
			while('0'<=ch&&ch<='9'&&!readSeparator[(unsigned char)ch]) value+=base*(sym?'0'-ch:ch-'0'),base/=10,ch=next();
		}
		if((ch=='E'||ch=='e')&&!readSeparator[(unsigned char)ch])
		{
			ch=next();
			unsigned int power=0;
			auto base=value;base=10;
			if(ch=='-'&&!readSeparator[(unsigned char)ch]) base=0.1,ch=next();
			else if(ch=='+'&&!readSeparator[ch]) ch=next();
			while('0'<=ch&&ch<='9'&&!readSeparator[(unsigned char)ch])
			{
				unsigned int digit=ch-'0',limit=std::numeric_limits<unsigned int>::max();
				power=power>(limit-digit)/10?limit:power*10+digit;
				ch=next();
			}
			while(power&&value)
			{
				if(power&1) value*=base;
				power>>=1,base*=base;
			}
		}
		return true;
	}
	template <typename S,typename T>
	static bool read(buffer <S> &buf,T &value)
	{
		auto CB=buf.state.load();
		std::lock_guard lock(CB->sync);
		auto &data=CB->data;
		auto it=data.begin();
		auto next=[&]()->int {return it==data.end()?EOF:(unsigned char)*it++;};
		int ch=next();
		bool ok;
		if constexpr(std::is_floating_point_v<T>) ok=read_float(value,ch,next);
		else ok=read_integer(value,ch,next);
		if(ch!=EOF) --it;
		CB->consumed+=it-data.begin();
		data.erase(data.begin(),it);
		return ok;
	}
};
inline std::size_t fread(FILE*) {return 0;}
template <typename T,typename... Args,typename>
inline std::size_t fread(FILE *file,T ptr,Args... args)
{
	int ch=getc(file);
	bool ifread=false;
	if constexpr(std::is_same_v<T,char*>||std::is_same_v<T,signed char*>||std::is_same_v<T,unsigned char*>)
	{
		while(ch!=EOF&&readSeparator[(unsigned char)ch]) ch=getc(file);
		if(ch==EOF) return 0;
		while(ch!=EOF&&!readSeparator[(unsigned char)ch]) *ptr=ch,++ptr,ch=getc(file);
		*ptr='\0';
		ifread=true;
	}
	else if constexpr(std::is_pointer_v<T>&&std::is_integral_v<std::remove_pointer_t<T>>)
	{
		if(!PrivateFastioInput::read_integer(*ptr,ch,[&](){return getc(file);})) return 0;
		if(ch==EOF) return 1;
		ifread=true;
	}
	else if constexpr(std::is_pointer_v<T>&&std::is_floating_point_v<std::remove_pointer_t<T>>)
	{
		if(!PrivateFastioInput::read_float(*ptr,ch,[&](){return getc(file);})) return 0;
		ifread=true;
	}
	else if constexpr(std::is_same_v<T,inth*>)
	{
		ungetc(ch,file);
		ifread=fread(file,ptr);
		ch=getc(file);
	}
	if(ch==EOF) return ifread;
	ungetc(ch,file);
	return fread(file,args...)+ifread;
}
template <typename... Args>
std::size_t read(Args... args) {return fread(stdin,args...);}
template <typename S>
std::size_t fread(buffer <S> &buf) {return 0;}
template <typename S,typename T,typename... Args,typename>
inline std::size_t fread(buffer <S> &buf,T ptr,Args... args)
{
	constexpr bool integer=std::is_integral_v<std::remove_pointer_t<T>>&&!std::is_same_v<T,char*>&&!std::is_same_v<T,signed char*>&&!std::is_same_v<T,unsigned char*>;
	if constexpr((integer||std::is_floating_point_v<std::remove_pointer_t<T>>)&&std::is_integral_v<S>)
	{
		if(!PrivateFastioInput::read(buf,*ptr)) return 0;
		return 1+fread(buf,args...);
	}
	int ch;
	if(!buf.get(ch)) return 0;
	bool ifread=false,over=false;
	if constexpr(std::is_same_v<T,char*>||std::is_same_v<T,signed char*>||std::is_same_v<T,unsigned char*>)
	{
		while(readSeparator[(unsigned char)ch]) if(!buf.get(ch)) return 0;
		while(!readSeparator[(unsigned char)ch])
		{
			*ptr=ch,++ptr;
			if(!buf.get(ch)) {over=true;break;}
		}
		*ptr='\0';
		ifread=true;
	}
	else if constexpr(std::is_pointer_v<T>&&std::is_integral_v<std::remove_pointer_t<T>>)
	{
		ch=(unsigned char)ch;
		if(!PrivateFastioInput::read_integer(*ptr,ch,[&](){int c;return buf.get(c)?(int)(unsigned char)c:EOF;})) return 0;
		if(ch==EOF) return 1;
		ifread=true;
	}
	else if constexpr(std::is_pointer_v<T>&&std::is_floating_point_v<std::remove_pointer_t<T>>)
	{
		ch=(unsigned char)ch;
		if(!PrivateFastioInput::read_float(*ptr,ch,[&](){int c;return buf.get(c)?(int)(unsigned char)c:EOF;})) return 0;
		if(ch==EOF) return 1;
		ifread=true;
	}
	else if constexpr(std::is_same_v<T,inth*>)
	{
		buf.unget(ch);
		ifread=fread(buf,ptr);
		if(!buf.get(ch)) return ifread;
	}
	if(over) return ifread;
	buf.unget(ch);
	return fread(buf,args...)+ifread;
}
template <typename T,typename>
std::size_t fwrite(FILE *file,T ready_put)
{
	return PrivateFastioContent::emit_number(ready_put,[&](char c){fputc(c,file);});
}
template <typename S,typename T,typename>
std::size_t fwrite(buffer <S> &buf,T ready_put)
{
	auto CB=buf.state.load();
	std::lock_guard lock(CB->sync);
	return PrivateFastioContent::emit_number(ready_put,[&](char c){CB->data.emplace_back(c);});
}
template <typename T>
std::size_t write(T ready_put) {return fwrite(stdout,ready_put);}
#ifdef unlock_fastio
#define disableSTDistream static_assert(false,"<fastio.h> has been unlocked, so the input stream in std is disabled.");
#define getchar disableSTDistream
#define fgets disableSTDistream
#define gets disableSTDistream
#define fscanf disableSTDistream
#define scanf disableSTDistream
#define vfscanf disableSTDistream
#define vscanf disableSTDistream
#define pread disableSTDistream
#define istream disableSTDistream
#define ifstream disableSTDistream
#define fstream disableSTDistream
#define stringstream disableSTDistream
#define wistream disableSTDistream
#define wifstream disableSTDistream
#define cin disableSTDistream
#define wcin disableSTDistream
#define getline disableSTDistream
#endif
#endif
