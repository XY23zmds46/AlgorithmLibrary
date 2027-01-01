#ifndef CUSTOM_DISPLAY_H
#define CUSTOM_DISPLAY_H
#include <iostream>
#include <charconv>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
inline bool set_color(bool fR,bool fG,bool fB,bool fI,bool bR,bool bG,bool bB,bool bI)
{
	HANDLE hConsole=GetStdHandle(STD_OUTPUT_HANDLE);
	if(!hConsole||hConsole==INVALID_HANDLE_VALUE) return false;
	return SetConsoleTextAttribute(hConsole,bI<<7|bR<<6|bG<<5|bB<<4|fI<<3|fR<<2|fG<<1|fB);
}
#endif
namespace display
{
	struct reset{};
	struct bold_on{};
	struct faint_on{};
	struct italic_on{};
	struct underline_on{};
	struct blink_on{};
	struct hide_on{};
	struct strike_on{};
	struct weight_off{};
	struct italic_off{};
	struct underline_off{};
	struct blink_off{};
	struct hide_off{};
	struct strike_off{};
	struct font_RGB
	{
		unsigned char R,G,B;
		font_RGB(unsigned char _R,unsigned char _G,unsigned char _B):R(_R),G(_G),B(_B) {}
		font_RGB(const char *s)
		{
			if(!s||s[0]!='#') throw std::invalid_argument("Unrecognized RGB color string.");
			char a[6];
			for(int i=1;i<=6;++i)
			{
				if('0'<=s[i]&&s[i]<='9') a[i-1]=s[i]-'0';
				else if('A'<=s[i]&&s[i]<='F') a[i-1]=s[i]-'A'+10;
				else if('a'<=s[i]&&s[i]<='f') a[i-1]=s[i]-'a'+10;
				else throw std::invalid_argument("Unrecognized RGB color string.");
			}
			if(s[7]) throw std::invalid_argument("Unrecognized RGB color string.");
			R=a[0]<<4|a[1];G=a[2]<<4|a[3];B=a[4]<<4|a[5];
		}
	};
	struct background_RGB
	{
		unsigned char R,G,B;
		background_RGB(unsigned char _R,unsigned char _G,unsigned char _B):R(_R),G(_G),B(_B) {}
		background_RGB(const char *s)
		{
			font_RGB color(s);
			R=color.R,G=color.G,B=color.B;
		}
	};
}
class PrivateDisplayContent
{
	PrivateDisplayContent()=delete;
	friend std::ostream &operator <<(std::ostream&,const display::font_RGB&);
	friend std::ostream &operator <<(std::ostream&,const display::background_RGB&);
	static std::ostream &rgb(std::ostream &os,char layer,unsigned char r,unsigned char g,unsigned char b)
	{
		char text[20]={'\033','[',layer,'8',';','2',';'};
		char *p=text+7;
		for(unsigned char c:{r,g,b})
		{
			p=std::to_chars(p,text+sizeof(text),c).ptr;
			*p++=';';
		}
		p[-1]='m';
		return os.write(text,p-text);
	}
};
inline std::ostream &operator <<(std::ostream &os,const display::reset&) {return os<<"\033[0m";}
inline std::ostream &operator <<(std::ostream &os,const display::bold_on&) {return os<<"\033[1m";}
inline std::ostream &operator <<(std::ostream &os,const display::faint_on&) {return os<<"\033[2m";}
inline std::ostream &operator <<(std::ostream &os,const display::italic_on&) {return os<<"\033[3m";}
inline std::ostream &operator <<(std::ostream &os,const display::underline_on&) {return os<<"\033[4m";}
inline std::ostream &operator <<(std::ostream &os,const display::blink_on&) {return os<<"\033[5m";}
inline std::ostream &operator <<(std::ostream &os,const display::hide_on&) {return os<<"\033[8m";}
inline std::ostream &operator <<(std::ostream &os,const display::strike_on&) {return os<<"\033[9m";}
inline std::ostream &operator <<(std::ostream &os,const display::weight_off&) {return os<<"\033[22m";}
inline std::ostream &operator <<(std::ostream &os,const display::italic_off&) {return os<<"\033[23m";}
inline std::ostream &operator <<(std::ostream &os,const display::underline_off&) {return os<<"\033[24m";}
inline std::ostream &operator <<(std::ostream &os,const display::blink_off&) {return os<<"\033[25m";}
inline std::ostream &operator <<(std::ostream &os,const display::hide_off&) {return os<<"\033[28m";}
inline std::ostream &operator <<(std::ostream &os,const display::strike_off&) {return os<<"\033[29m";}
inline std::ostream &operator <<(std::ostream &os,const display::font_RGB &s) {return PrivateDisplayContent::rgb(os,'3',s.R,s.G,s.B);}
inline std::ostream &operator <<(std::ostream &os,const display::background_RGB &s) {return PrivateDisplayContent::rgb(os,'4',s.R,s.G,s.B);}
#endif
