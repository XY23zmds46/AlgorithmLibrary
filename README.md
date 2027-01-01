# AlgorithmLibrary · C++20 算法与数据结构库

提供 10 个头文件，覆盖图与网络流、容器、序列处理、高精度计算、矩阵和多项式等。将整个 [code](code/) 目录加入编译器头文件搜索路径，按需包含相应的头文件。

[中文 PDF 接口索引](docs/index.md) · [PDF 总目录](docs/pdf/reference.pdf) · [容器与迭代器约定](docs/pdf/ECSSC.pdf) · [测试和性能结果](results/README.md)

## 快速开始

使用 `MCI` 找到字符串字典序最小的循环移位及其起点。将以下代码保存为项目根目录下的 `main.cpp`。

```cpp
#include <sequence.h>
#include <iostream>
#include <string>
int main()
{
	const std::string s="baba";
	auto it=MCI(s.begin(),s.end());
	std::cout<<it-s.begin()<<' '<<std::string(it,s.end())
		<<std::string(s.begin(),it)<<'\n';
}
```

在项目根目录编译并运行。

```powershell
g++ -std=c++20 -O2 -Icode main.cpp -o mci.exe
./mci.exe
```

输入字符串在示例中设为 `baba`，预期输出为 `1 abab`。详见 [MCI 手册](docs/pdf/sequence/MCI.pdf)。

## 模块

|头文件|用途|
|---|---|
|[display.h](code/display.h)|终端样式|
|[fastio.h](code/fastio.h)|输入输出|
|[graph.h](code/graph.h)|图与网络流|
|[heap.h](code/heap.h)|可合并堆|
|[ordered_array.h](code/ordered_array.h)|有序数组|
|[sequence.h](code/sequence.h)|序列与词典|
|[inth.h](code/inth.h)|高精度整数|
|[maths.h](code/maths.h)|数学算法|
|[matrix.h](code/matrix.h)|矩阵|
|[polynomial.h](code/polynomial.h)|多项式|

## 集成注意事项

- 使用 C++20。图的可选宏 `erase_edge_enable`、`inDegree_counter`、`outDegree_counter` 应在包含头文件前定义。所有翻译单元保持相同配置，更新后统一重新编译。
- 容器返回的迭代器、指针和引用有各自的失效规则。调用方需同步对借出数据的修改，多次操作无法自动组成事务。
- 启用单边删除时，[VBC](docs/pdf/graph/VBC.pdf) 和 [EBC](docs/pdf/graph/EBC.pdf) 在共享锁内复制邻接偏移和终点编号，解锁后遍历。每次调用需要 O(V+E) 辅助空间。默认配置为 O(V)。

## 验证

验证脚本在 Windows 上使用 PowerShell 7.3 以上和 MinGW-w64 GCC。请在项目根目录运行。私有访问测试匹配 GCC 英文诊断，基准测试使用 Windows 性能计数器。

```powershell
pwsh -NoProfile -File ./verify.ps1
pwsh -NoProfile -File ./verify.ps1 -Full
pwsh -NoProfile -File ./benchmark.ps1
```

第一条运行基础回归。第二条包含基础回归，并增加宏组合、调试迭代器与 UBSan 检查。第三条单独计时，建议在机器空闲时运行。[tests/private9.cpp](tests/private9.cpp) 是预期编译失败的访问控制用例，请通过验证脚本运行。各测试程序有独立入口，不能将所有文件链接为同一程序。

脚本生成的可执行文件和复测数据位于 `build/`，保留的发布测量位于 [results](results/)。浏览 GitHub 时请使用 [Markdown 索引](docs/index.md) 直接打开各份 PDF。
