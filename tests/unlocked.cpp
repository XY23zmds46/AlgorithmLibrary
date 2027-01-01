#define unlock_fastio 4
#include <fastio.h>
#include <cassert>
int main()
{
	FILE *file=std::tmpfile();
	assert(file);
	std::fputc(255,file);
	std::fputs("123 -12345 0X7E",file);
	std::rewind(file);
	assert(GETC(file)==255);
	int a,b,c;
	assert(fread(file,&a,&b,&c)==3&&a==123&&b==-12345&&c==126);
	assert(!fread(file,&a));
	std::fclose(file);
}
