#include <display.h>
#include <fastio.h>
#include <graph.h>
#include <maths.h>
#include <sequence.h>
// 反向编译测试。五条调用都必须因访问权限而失败。
void denied9()
{
	PrivateGraphContent::blocks<true>(graph<int>(1),true);
	PrivateSequenceContent::palindrome("a","a"+1,[](const auto&,std::size_t){});
	PrivateMathsContent::odd_sieve(5,nullptr);
	PrivateDisplayContent::rgb(std::cout,'3',1,2,3);
	int value=0,ch=0;
	PrivateFastioInput::read_integer(value,ch,[](){return EOF;});
}
