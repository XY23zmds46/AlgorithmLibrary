# C++20 算法库接口索引

按头文件和限定名查找接口，点击名称打开 PDF。同一作用域的重载合并在一起。也可打开 [PDF 总目录](pdf/reference.pdf)。

## display.h · 终端样式

- [`set_color`](pdf/display/set_color.pdf) 使用 Windows 控制台属性设置前景色和背景色
- [`operator<<`](pdf/display/operator_stream.pdf) 把样式对象插入输出流，写出对应的 ANSI 转义序列并返回原流
- [`display::reset`](pdf/display/display/reset.pdf)
- [`display::bold_on`](pdf/display/display/bold_on.pdf)
- [`display::faint_on`](pdf/display/display/faint_on.pdf)
- [`display::italic_on`](pdf/display/display/italic_on.pdf)
- [`display::underline_on`](pdf/display/display/underline_on.pdf)
- [`display::blink_on`](pdf/display/display/blink_on.pdf)
- [`display::hide_on`](pdf/display/display/hide_on.pdf)
- [`display::strike_on`](pdf/display/display/strike_on.pdf)
- [`display::weight_off`](pdf/display/display/weight_off.pdf)
- [`display::italic_off`](pdf/display/display/italic_off.pdf)
- [`display::underline_off`](pdf/display/display/underline_off.pdf)
- [`display::blink_off`](pdf/display/display/blink_off.pdf)
- [`display::hide_off`](pdf/display/display/hide_off.pdf)
- [`display::strike_off`](pdf/display/display/strike_off.pdf)
- [`display::background_RGB::background_RGB`](pdf/display/display/background_RGB/background_RGB.pdf)
- [`display::font_RGB::font_RGB`](pdf/display/display/font_RGB/font_RGB.pdf)

## fastio.h · 输入输出

- [`buffer`](pdf/fastio/buffer/overview.pdf) 输入输出类型及使用约定
- [`fwrite`](pdf/fastio/fwrite.pdf) 向指定文件流或缓冲区写出数据，返回写出的字符数
- [`GETC`](pdf/fastio/GETC.pdf) 使用内部缓冲区读取一个字节，耗尽时返回 EOF
- [`UNGETC`](pdf/fastio/UNGETC.pdf) 将 0 至 255 范围内的字节放回内部缓冲区
- [`fread`](pdf/fastio/fread.pdf) 从指定文件流或缓冲区读取数据
- [`read`](pdf/fastio/read.pdf) 从标准输入读取数据
- [`write`](pdf/fastio/write.pdf) 向标准输出写出给定的值，返回写出的字符数
- [`buffer::operator*`](pdf/fastio/buffer/operator_times.pdf)
- [`buffer::emplace`](pdf/fastio/buffer/emplace.pdf)
- [`buffer::get`](pdf/fastio/buffer/get.pdf)
- [`buffer::unget`](pdf/fastio/buffer/unget.pdf)

## graph.h · 图与网络流

- [`graph`](pdf/graph/graph/overview.pdf) 图与网络流类型及使用约定
- [`SSP_Dijkstra`](pdf/graph/SSP_Dijkstra.pdf) 非负权图的单源最短路径
- [`SSP_SPFA`](pdf/graph/SSP_SPFA.pdf) 允许负边权的单源最短路径
- [`ASP_Floyd`](pdf/graph/ASP_Floyd.pdf) 使用 Floyd 算法计算全源最短路径
- [`ASP_Johnson`](pdf/graph/ASP_Johnson.pdf) 使用 Johnson 算法计算全源最短路径
- [`minimum_spanning_forest`](pdf/graph/minimum_spanning_forest.pdf) 无向图求最小生成森林
- [`maximum_flow`](pdf/graph/maximum_flow.pdf) 有向图求最大流
- [`bound_minimum_flow`](pdf/graph/bound_minimum_flow.pdf) 在边流量上下界约束下求从源点到汇点的最小可行流
- [`bound_maximum_flow`](pdf/graph/bound_maximum_flow.pdf) 在边流量上下界约束下求从源点到汇点的最大可行流
- [`SCC`](pdf/graph/SCC.pdf) 有向图求强连通分量
- [`VBC`](pdf/graph/VBC.pdf) 无向图求点双连通分量
- [`EBC`](pdf/graph/EBC.pdf) 无向图求边双连通分量
- [`graph::graph`](pdf/graph/graph/graph.pdf)
- [`graph::operator*`](pdf/graph/graph/operator_times.pdf)
- [`graph::vertices_size`](pdf/graph/graph/vertices_size.pdf)
- [`graph::edges_size`](pdf/graph/graph/edges_size.pdf)
- [`graph::resize`](pdf/graph/graph/resize.pdf)
- [`graph::add_edge`](pdf/graph/graph/add_edge.pdf)
- [`graph::erase_edge`](pdf/graph/graph/erase_edge.pdf)
- [`graph::operator[]`](pdf/graph/graph/operator_index.pdf)
- [`graph::inDegree`](pdf/graph/graph/inDegree.pdf)
- [`graph::outDegree`](pdf/graph/graph/outDegree.pdf)
- [`graph::edge::edge`](pdf/graph/graph/edge/edge.pdf)
- [`graph::edge_iterator::edge_iterator`](pdf/graph/graph/edge_iterator/edge_iterator.pdf)
- [`graph::edge_iterator::~edge_iterator`](pdf/graph/graph/edge_iterator/destroy_edge_iterator.pdf)
- [`graph::edge_iterator::operator=`](pdf/graph/graph/edge_iterator/operator_assign.pdf)
- [`graph::edge_iterator::operator bool`](pdf/graph/graph/edge_iterator/operator_bool.pdf)
- [`graph::edge_iterator::operator++`](pdf/graph/graph/edge_iterator/operator_increment.pdf)
- [`graph::edge_iterator::operator!=`](pdf/graph/graph/edge_iterator/operator_unequal.pdf)
- [`graph::edge_iterator::operator==`](pdf/graph/graph/edge_iterator/operator_equal.pdf)
- [`graph::edge_iterator::operator->`](pdf/graph/graph/edge_iterator/operator_arrow.pdf)
- [`graph::edge_iterator::operator*`](pdf/graph/graph/edge_iterator/operator_times.pdf)

## heap.h · 可合并堆

- [`heap`](pdf/heap/heap/overview.pdf) 可合并堆类型及使用约定
- [`merge`](pdf/heap/merge.pdf) 合并两个小根堆，两个句柄随后指向同一个合并结果
- [`heap::heap`](pdf/heap/heap/heap.pdf)
- [`heap::operator*`](pdf/heap/heap/operator_times.pdf)
- [`heap::size`](pdf/heap/heap/size.pdf)
- [`heap::empty`](pdf/heap/heap/empty.pdf)
- [`heap::peak`](pdf/heap/heap/peak.pdf)
- [`heap::top`](pdf/heap/heap/top.pdf)
- [`heap::insert`](pdf/heap/heap/insert.pdf)
- [`heap::erase`](pdf/heap/heap/erase.pdf)
- [`heap::iterator::iterator`](pdf/heap/heap/iterator/iterator.pdf)
- [`heap::iterator::~iterator`](pdf/heap/heap/iterator/destroy_iterator.pdf)
- [`heap::iterator::operator=`](pdf/heap/heap/iterator/operator_assign.pdf)
- [`heap::iterator::operator bool`](pdf/heap/heap/iterator/operator_bool.pdf)
- [`heap::iterator::operator!=`](pdf/heap/heap/iterator/operator_unequal.pdf)
- [`heap::iterator::operator==`](pdf/heap/heap/iterator/operator_equal.pdf)
- [`heap::iterator::operator->`](pdf/heap/heap/iterator/operator_arrow.pdf)
- [`heap::iterator::operator*`](pdf/heap/heap/iterator/operator_times.pdf)

## ordered_array.h · 有序数组

- [`ordered_array`](pdf/ordered_array/ordered_array/overview.pdf) 有序数组类型及使用约定
- [`ordered_array::ordered_array`](pdf/ordered_array/ordered_array/ordered_array.pdf)
- [`ordered_array::operator*`](pdf/ordered_array/ordered_array/operator_times.pdf)
- [`ordered_array::size`](pdf/ordered_array/ordered_array/size.pdf)
- [`ordered_array::empty`](pdf/ordered_array/ordered_array/empty.pdf)
- [`ordered_array::begin`](pdf/ordered_array/ordered_array/begin.pdf)
- [`ordered_array::end`](pdf/ordered_array/ordered_array/end.pdf)
- [`ordered_array::insert`](pdf/ordered_array/ordered_array/insert.pdf)
- [`ordered_array::erase`](pdf/ordered_array/ordered_array/erase.pdf)
- [`ordered_array::lower_bound`](pdf/ordered_array/ordered_array/lower_bound.pdf)
- [`ordered_array::upper_bound`](pdf/ordered_array/ordered_array/upper_bound.pdf)
- [`ordered_array::operator[]`](pdf/ordered_array/ordered_array/operator_index.pdf)
- [`ordered_array::iterator::iterator`](pdf/ordered_array/ordered_array/iterator/iterator.pdf)
- [`ordered_array::iterator::~iterator`](pdf/ordered_array/ordered_array/iterator/destroy_iterator.pdf)
- [`ordered_array::iterator::operator=`](pdf/ordered_array/ordered_array/iterator/operator_assign.pdf)
- [`ordered_array::iterator::operator bool`](pdf/ordered_array/ordered_array/iterator/operator_bool.pdf)
- [`ordered_array::iterator::operator+=`](pdf/ordered_array/ordered_array/iterator/operator_add_assign.pdf)
- [`ordered_array::iterator::operator-=`](pdf/ordered_array/ordered_array/iterator/operator_sub_assign.pdf)
- [`ordered_array::iterator::operator++`](pdf/ordered_array/ordered_array/iterator/operator_increment.pdf)
- [`ordered_array::iterator::operator--`](pdf/ordered_array/ordered_array/iterator/operator_decrement.pdf)
- [`ordered_array::iterator::operator+`](pdf/ordered_array/ordered_array/iterator/operator_plus.pdf)
- [`ordered_array::iterator::operator-`](pdf/ordered_array/ordered_array/iterator/operator_minus.pdf)
- [`ordered_array::iterator::operator!=`](pdf/ordered_array/ordered_array/iterator/operator_unequal.pdf)
- [`ordered_array::iterator::operator==`](pdf/ordered_array/ordered_array/iterator/operator_equal.pdf)
- [`ordered_array::iterator::operator<`](pdf/ordered_array/ordered_array/iterator/operator_less.pdf)
- [`ordered_array::iterator::operator>`](pdf/ordered_array/ordered_array/iterator/operator_greater.pdf)
- [`ordered_array::iterator::operator<=`](pdf/ordered_array/ordered_array/iterator/operator_less_equal.pdf)
- [`ordered_array::iterator::operator>=`](pdf/ordered_array/ordered_array/iterator/operator_greater_equal.pdf)
- [`ordered_array::iterator::operator->`](pdf/ordered_array/ordered_array/iterator/operator_arrow.pdf)
- [`ordered_array::iterator::operator*`](pdf/ordered_array/ordered_array/iterator/operator_times.pdf)

## sequence.h · 序列与词典

- [`dictionary`](pdf/sequence/dictionary/overview.pdf) 序列与词典类型及使用约定
- [`border`](pdf/sequence/border.pdf) 计算每个前缀的最长相等真前后缀长度
- [`match`](pdf/sequence/match.pdf) 在文本中查找模式的所有出现，包含重叠匹配
- [`LPS`](pdf/sequence/LPS.pdf) 查找最长回文子串
- [`MCI`](pdf/sequence/MCI.pdf) 返回字典序最小循环移位的最早起点
- [`dictionary::dictionary`](pdf/sequence/dictionary/dictionary.pdf)
- [`dictionary::operator*`](pdf/sequence/dictionary/operator_times.pdf)
- [`dictionary::size`](pdf/sequence/dictionary/size.pdf)
- [`dictionary::empty`](pdf/sequence/dictionary/empty.pdf)
- [`dictionary::begin`](pdf/sequence/dictionary/begin.pdf)
- [`dictionary::end`](pdf/sequence/dictionary/end.pdf)
- [`dictionary::insert`](pdf/sequence/dictionary/insert.pdf)
- [`dictionary::erase`](pdf/sequence/dictionary/erase.pdf)
- [`dictionary::lower_bound`](pdf/sequence/dictionary/lower_bound.pdf)
- [`dictionary::upper_bound`](pdf/sequence/dictionary/upper_bound.pdf)
- [`dictionary::get`](pdf/sequence/dictionary/get.pdf)
- [`dictionary::query`](pdf/sequence/dictionary/query.pdf)
- [`dictionary::clear_record`](pdf/sequence/dictionary/clear_record.pdf)
- [`dictionary::process`](pdf/sequence/dictionary/process.pdf)
- [`dictionary::transfer`](pdf/sequence/dictionary/transfer.pdf)
- [`dictionary::terminate`](pdf/sequence/dictionary/terminate.pdf)
- [`dictionary::iterator::iterator`](pdf/sequence/dictionary/iterator/iterator.pdf)
- [`dictionary::iterator::~iterator`](pdf/sequence/dictionary/iterator/destroy_iterator.pdf)
- [`dictionary::iterator::operator=`](pdf/sequence/dictionary/iterator/operator_assign.pdf)
- [`dictionary::iterator::operator bool`](pdf/sequence/dictionary/iterator/operator_bool.pdf)
- [`dictionary::iterator::operator+=`](pdf/sequence/dictionary/iterator/operator_add_assign.pdf)
- [`dictionary::iterator::operator-=`](pdf/sequence/dictionary/iterator/operator_sub_assign.pdf)
- [`dictionary::iterator::operator++`](pdf/sequence/dictionary/iterator/operator_increment.pdf)
- [`dictionary::iterator::operator--`](pdf/sequence/dictionary/iterator/operator_decrement.pdf)
- [`dictionary::iterator::operator+`](pdf/sequence/dictionary/iterator/operator_plus.pdf)
- [`dictionary::iterator::operator-`](pdf/sequence/dictionary/iterator/operator_minus.pdf)
- [`dictionary::iterator::operator!=`](pdf/sequence/dictionary/iterator/operator_unequal.pdf)
- [`dictionary::iterator::operator==`](pdf/sequence/dictionary/iterator/operator_equal.pdf)
- [`dictionary::iterator::operator<`](pdf/sequence/dictionary/iterator/operator_less.pdf)
- [`dictionary::iterator::operator>`](pdf/sequence/dictionary/iterator/operator_greater.pdf)
- [`dictionary::iterator::operator<=`](pdf/sequence/dictionary/iterator/operator_less_equal.pdf)
- [`dictionary::iterator::operator>=`](pdf/sequence/dictionary/iterator/operator_greater_equal.pdf)
- [`dictionary::iterator::operator->`](pdf/sequence/dictionary/iterator/operator_arrow.pdf)
- [`dictionary::iterator::operator*`](pdf/sequence/dictionary/iterator/operator_times.pdf)

## inth.h · 高精度整数

- [`inth`](pdf/inth/inth/overview.pdf) 高精度整数类型及使用约定
- [`operator<`](pdf/inth/operator_less.pdf) 对两个高精度整数对象进行小于比较，返回 bool
- [`operator>`](pdf/inth/operator_greater.pdf) 对两个高精度整数对象进行大于比较，返回 bool
- [`operator<=`](pdf/inth/operator_less_equal.pdf) 对两个高精度整数对象进行小于等于比较，返回 bool
- [`operator>=`](pdf/inth/operator_greater_equal.pdf) 对两个高精度整数对象进行大于等于比较，返回 bool
- [`operator!=`](pdf/inth/operator_unequal.pdf) 对两个高精度整数对象进行不等比较，返回 bool
- [`operator==`](pdf/inth/operator_equal.pdf) 对两个高精度整数对象进行相等比较，返回 bool
- [`operator+`](pdf/inth/operator_plus.pdf) 执行高精度整数加法
- [`operator-`](pdf/inth/operator_minus.pdf) 执行高精度整数减法
- [`operator*`](pdf/inth/operator_times.pdf) 执行高精度整数乘法
- [`operator/`](pdf/inth/operator_divide.pdf) 执行高精度整数除法
- [`operator%`](pdf/inth/operator_remainder.pdf) 执行高精度整数求余
- [`fread`](pdf/inth/fread.pdf) 从指定文件流或缓冲区读取数据
- [`read`](pdf/inth/read.pdf) 从标准输入读取数据
- [`fwrite`](pdf/inth/fwrite.pdf) 向指定文件流或缓冲区写出数据，返回写出的字符数
- [`write`](pdf/inth/write.pdf) 向标准输出写出给定的值，返回写出的字符数
- [`to_string`](pdf/inth/to_string.pdf) 高精度整型传字符串
- [`string_conversion`](pdf/inth/string_conversion.pdf) 字符串传高精度整型
- [`pow`](pdf/inth/pow.pdf) 高精度整数乘方
- [`exrt`](pdf/inth/exrt.pdf) 求高精度整数的整数次方根
- [`base_conversion`](pdf/inth/base_conversion.pdf) 进制转换
- [`inth::inth`](pdf/inth/inth/inth.pdf)
- [`inth::operator IntType`](pdf/inth/inth/operator_integer.pdf)
- [`inth::operator+`](pdf/inth/inth/operator_plus.pdf)
- [`inth::operator-`](pdf/inth/inth/operator_minus.pdf)
- [`inth::operator+=`](pdf/inth/inth/operator_add_assign.pdf)
- [`inth::operator-=`](pdf/inth/inth/operator_sub_assign.pdf)
- [`inth::operator*=`](pdf/inth/inth/operator_mul_assign.pdf)
- [`inth::operator/=`](pdf/inth/inth/operator_div_assign.pdf)
- [`inth::operator%=`](pdf/inth/inth/operator_mod_assign.pdf)
- [`inth::operator++`](pdf/inth/inth/operator_increment.pdf)
- [`inth::operator--`](pdf/inth/inth/operator_decrement.pdf)

## maths.h · 数学算法

- [`linear_recurrence`](pdf/maths/linear_recurrence/overview.pdf) 数学算法类型及使用约定
- [`fast_pow`](pdf/maths/fast_pow.pdf) 快速幂
- [`is_prime`](pdf/maths/is_prime.pdf) 判断质数
- [`gcd`](pdf/maths/gcd.pdf) 扩展最大公因数（扩展欧几里得）
- [`sieve`](pdf/maths/sieve.pdf) 数论筛
- [`order`](pdf/maths/order.pdf) 返回 a 在模 mod 下的乘法阶
- [`quadratic_residue`](pdf/maths/quadratic_residue.pdf) 模奇素数二次剩余
- [`primitive_root`](pdf/maths/primitive_root.pdf) 原根
- [`NT_log`](pdf/maths/NT_log.pdf) 数论对数
- [`NT_sqrt`](pdf/maths/NT_sqrt.pdf) 数论开根
- [`NTT`](pdf/maths/NTT.pdf) 快速数论变换
- [`integrate`](pdf/maths/integrate.pdf) 积分
- [`sliding_multiply`](pdf/maths/sliding_multiply.pdf) 矩阵滑动点积
- [`linear_recurrence::linear_recurrence`](pdf/maths/linear_recurrence/linear_recurrence.pdf)
- [`linear_recurrence::size`](pdf/maths/linear_recurrence/size.pdf)
- [`linear_recurrence::length`](pdf/maths/linear_recurrence/length.pdf)
- [`linear_recurrence::operator[]`](pdf/maths/linear_recurrence/operator_index.pdf)
- [`linear_recurrence::operator()`](pdf/maths/linear_recurrence/operator_call.pdf)
- [`linear_recurrence::get`](pdf/maths/linear_recurrence/get.pdf)
- [`linear_recurrence::push`](pdf/maths/linear_recurrence/push.pdf)

## matrix.h · 矩阵

- [`matrix`](pdf/matrix/matrix/overview.pdf) 矩阵类型及使用约定
- [`operator!=`](pdf/matrix/operator_unequal.pdf) 对两个矩阵对象进行不等比较，返回 bool
- [`operator==`](pdf/matrix/operator_equal.pdf) 对两个矩阵对象进行相等比较，返回 bool
- [`operator+`](pdf/matrix/operator_plus.pdf) 执行矩阵加法
- [`operator-`](pdf/matrix/operator_minus.pdf) 执行矩阵减法
- [`operator*`](pdf/matrix/operator_times.pdf) 执行矩阵乘法
- [`transpose`](pdf/matrix/transpose.pdf) 矩阵转置
- [`rank`](pdf/matrix/rank.pdf) 矩阵求秩
- [`inverse`](pdf/matrix/inverse.pdf) 矩阵求逆
- [`determinant`](pdf/matrix/determinant.pdf) 矩阵求行列式
- [`charpoly`](pdf/matrix/charpoly.pdf) 矩阵求特征多项式
- [`matrix::matrix`](pdf/matrix/matrix/matrix.pdf)
- [`matrix::operator=`](pdf/matrix/matrix/operator_assign.pdf)
- [`matrix::rows_size`](pdf/matrix/matrix/rows_size.pdf)
- [`matrix::columns_size`](pdf/matrix/matrix/columns_size.pdf)
- [`matrix::empty`](pdf/matrix/matrix/empty.pdf)
- [`matrix::at`](pdf/matrix/matrix/at.pdf)
- [`matrix::expand_rows`](pdf/matrix/matrix/expand_rows.pdf)
- [`matrix::reduce_rows`](pdf/matrix/matrix/reduce_rows.pdf)
- [`matrix::expand_columns`](pdf/matrix/matrix/expand_columns.pdf)
- [`matrix::reduce_columns`](pdf/matrix/matrix/reduce_columns.pdf)
- [`matrix::resize`](pdf/matrix/matrix/resize.pdf)
- [`matrix::shrink_to_fit`](pdf/matrix/matrix/shrink_to_fit.pdf)
- [`matrix::submatrix`](pdf/matrix/matrix/submatrix.pdf)
- [`matrix::operator+=`](pdf/matrix/matrix/operator_add_assign.pdf)
- [`matrix::operator-=`](pdf/matrix/matrix/operator_sub_assign.pdf)
- [`matrix::operator*=`](pdf/matrix/matrix/operator_mul_assign.pdf)

## polynomial.h · 多项式

- [`polynomial`](pdf/polynomial/polynomial/overview.pdf) 多项式类型及使用约定
- [`multiply`](pdf/polynomial/multiply.pdf) 多项式乘法
- [`operator!=`](pdf/polynomial/operator_unequal.pdf) 对两个多项式对象进行不等比较，返回 bool
- [`operator==`](pdf/polynomial/operator_equal.pdf) 对两个多项式对象进行相等比较，返回 bool
- [`operator+`](pdf/polynomial/operator_plus.pdf) 执行多项式加法
- [`operator-`](pdf/polynomial/operator_minus.pdf) 执行多项式减法
- [`operator*`](pdf/polynomial/operator_times.pdf) 执行多项式乘法
- [`operator/`](pdf/polynomial/operator_divide.pdf) 执行多项式除法
- [`operator%`](pdf/polynomial/operator_remainder.pdf) 执行多项式求余
- [`differentiate`](pdf/polynomial/differentiate.pdf) 多项式求导
- [`integrate`](pdf/polynomial/integrate.pdf) 多项式积分
- [`inverse`](pdf/polynomial/inverse.pdf) 多项式求逆
- [`log`](pdf/polynomial/log.pdf) 多项式对数
- [`exp`](pdf/polynomial/exp.pdf) 多项式指数
- [`sin`](pdf/polynomial/sin.pdf) 多项式正弦
- [`cos`](pdf/polynomial/cos.pdf) 多项式余弦
- [`tan`](pdf/polynomial/tan.pdf) 多项式正切
- [`arcsin`](pdf/polynomial/arcsin.pdf) 多项式反正余弦
- [`arctan`](pdf/polynomial/arctan.pdf) 多项式反正切
- [`multipoint_evaluation`](pdf/polynomial/multipoint_evaluation.pdf) 多项式多点求值
- [`interpolate`](pdf/polynomial/interpolate.pdf) 多项式插值
- [`polynomial::polynomial`](pdf/polynomial/polynomial/polynomial.pdf)
- [`polynomial::size`](pdf/polynomial/polynomial/size.pdf)
- [`polynomial::clear`](pdf/polynomial/polynomial/clear.pdf)
- [`polynomial::reform`](pdf/polynomial/polynomial/reform.pdf)
- [`polynomial::operator[]`](pdf/polynomial/polynomial/operator_index.pdf)
- [`polynomial::operator()`](pdf/polynomial/polynomial/operator_call.pdf)
- [`polynomial::operator+`](pdf/polynomial/polynomial/operator_plus.pdf)
- [`polynomial::operator-`](pdf/polynomial/polynomial/operator_minus.pdf)
- [`polynomial::operator+=`](pdf/polynomial/polynomial/operator_add_assign.pdf)
- [`polynomial::operator-=`](pdf/polynomial/polynomial/operator_sub_assign.pdf)
- [`polynomial::operator*=`](pdf/polynomial/polynomial/operator_mul_assign.pdf)
- [`polynomial::operator/=`](pdf/polynomial/polynomial/operator_div_assign.pdf)
- [`polynomial::operator%=`](pdf/polynomial/polynomial/operator_mod_assign.pdf)

## 公共约定

- [ECSSC 容器与迭代器约定](pdf/ECSSC.pdf)

