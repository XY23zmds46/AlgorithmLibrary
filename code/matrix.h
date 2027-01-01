#ifndef CUSTOM_MATRIX_H
#define CUSTOM_MATRIX_H
#ifndef floating_eps
#define floating_eps 1e-5
#endif
#include <initializer_list>
#include <utility>
#include <cmath>
#include <algorithm>
#include <type_traits>
#include <stdexcept>
#include <vector>
template <typename T>
class matrix
{
	template <typename S,typename=void>
	struct DereferenceableQ:std::false_type {};
	template <typename S>
	struct DereferenceableQ <S,std::void_t<decltype(*std::declval<S&>())>>:std::true_type{};
	template <typename S>
	friend class matrix;
	template <typename S>
	friend matrix <S> transpose(const matrix <S>&);
	template <typename S>
	friend std::size_t rank(const matrix <S>&);
	template <typename S>
	friend matrix <S> inverse(const matrix <S>&);
	template <typename S>
	friend S determinant(const matrix <S>&);
	template <typename S,typename OutputIterator>
	friend OutputIterator charpoly(const matrix <S>&,OutputIterator);
	private:
		std::vector <std::vector<T>> arr;
	public:
		matrix() {}
		matrix(std::size_t rows_number,std::size_t columns_number)
			:arr(columns_number?rows_number:0,std::vector<T>(columns_number)) {}
		matrix(std::size_t rows_number,std::size_t columns_number,const T &value)
			:arr(columns_number?rows_number:0,std::vector<T>(columns_number,value)) {}
		matrix(const std::initializer_list <T> &init) {arr.emplace_back(init);}
		matrix(const std::initializer_list <std::initializer_list <T>> &init)
		{
			if(!init.size()) return;
			std::size_t CommonLength=init.begin()->size();
			arr.reserve(init.size());
			for(auto &i:init)
			{
				if(i.size()!=CommonLength) throw std::invalid_argument("The initialization list length of matrix is inconsistent.");
				arr.emplace_back(i);
			}
		}
		template <typename S>
		matrix(const matrix <S> &rhs)
		{
			arr.reserve(rhs.arr.size());
			for(auto &i:rhs.arr) arr.emplace_back(i.begin(),i.end());
		}
		template <typename S>
		matrix <T> &operator =(const matrix <S> &rhs)
		{
			arr.clear();
			arr.reserve(rhs.arr.size());
			for(auto &i:rhs.arr) arr.emplace_back(i.begin(),i.end());
			return *this;
		}
		std::size_t rows_size() const {return arr.size();}
		std::size_t columns_size() const {return arr.empty()?0:arr.begin()->size();}
		bool empty() const {return arr.empty();}
		decltype(auto) at(std::size_t x,std::size_t y) const
		{
			if(x>=arr.size()||y>=arr.begin()->size()) throw std::overflow_error("Memory Index Overflow in \"matrix\".");
			return arr[x][y];
		}
		decltype(auto) at(std::size_t x,std::size_t y)
		{
			if(x>=arr.size()||y>=arr.begin()->size()) throw std::overflow_error("Memory Index Overflow in \"matrix\".");
			return arr[x][y];
		}
		void expand_rows(std::size_t number=1)
		{
			if(arr.empty()) throw std::logic_error("Cannot call the default Function \"expand_rows\" when the matrix is empty.");
			std::size_t bef=arr.size(),m=arr.begin()->size();
			arr.resize(bef+number);
			for(std::size_t i=0;i<number;++i) arr[bef+i].resize(m);
		}
		void expand_rows(std::size_t number,const T &value)
		{
			if(arr.empty()) throw std::logic_error("Cannot call the default Function \"expand_rows\" when the matrix is empty.");
			std::size_t bef=arr.size(),m=arr.begin()->size();
			arr.resize(bef+number);
			for(std::size_t i=0;i<number;++i) arr[bef+i].resize(m,value);
		}
		void expand_rows(const std::initializer_list <T> &init)
		{
			if(!arr.empty()&&arr.begin()->size()!=init.size()) throw std::invalid_argument("The length of the inserted row is invalid.");
			arr.emplace_back(init);
		}
		template <typename InputIterator,typename=std::enable_if_t<DereferenceableQ<InputIterator>::value>>
		void expand_rows(InputIterator Begin,InputIterator End)
		{
			arr.emplace_back(Begin,End);
			if((arr.end()-1)->size()!=arr.begin()->size())
			{
				arr.pop_back();
				throw std::invalid_argument("The length of the inserted row is invalid.");
			}
		}
		template <typename S>
		void expand_rows(const matrix <S> &init)
		{
			if(init.arr.empty()) return;
			if(!arr.empty()&&arr.begin()->size()!=init.arr.begin()->size()) throw std::invalid_argument("The length of the inserted rows is invalid.");
			std::size_t n=init.arr.size();
			arr.reserve(arr.size()+n);
			for(std::size_t i=0;i<n;++i)
				arr.emplace_back(init.arr[i].begin(),init.arr[i].end());
		}
		void reduce_rows(std::size_t number=1)
		{
			if(arr.size()<number) throw std::invalid_argument("The number of rows to reduce exceeds the existing number of rows.");
			arr.erase(arr.end()-number,arr.end());
		}
		void expand_columns(std::size_t number=1)
		{
			if(arr.empty()) throw std::logic_error("Cannot call the default Function \"expand_columns\" when the matrix is empty.");
			for(auto &i:arr) i.resize(i.size()+number);
		}
		void expand_columns(std::size_t number,const T &value)
		{
			if(arr.empty()) throw std::logic_error("Cannot call the default Function \"expand_columns\" when the matrix is empty.");
			for(auto &i:arr) i.resize(i.size()+number,value);
		}
		void expand_columns(const std::initializer_list <T> &init)
		{
			if(!arr.empty()&&arr.size()!=init.size()) throw std::invalid_argument("The length of the inserted column is invalid.");
			arr.resize(init.size());
			std::size_t cur=0;
			for(auto &i:init) arr[cur++].emplace_back(i);
		}
		template <typename InputIterator,typename=std::enable_if_t<DereferenceableQ<InputIterator>::value>>
		void expand_columns(InputIterator Begin,InputIterator End)
		{
			if(arr.empty()) while(Begin!=End) arr.emplace_back(),(arr.end()-1)->emplace_back(*Begin),++Begin;
			else
			{
				std::size_t cur=0;
				while(cur<arr.size()&&Begin!=End) arr[cur++].emplace_back(*Begin),++Begin;
				if(cur!=arr.size()||Begin!=End)
				{
					for(std::size_t i=0;i<cur;++i) arr[i].pop_back();
					throw std::invalid_argument("The length of the inserted column is invalid.");
				}
			}
		}
		template <typename S>
		void expand_columns(const matrix <S> &init)
		{
			if(init.arr.empty()) return;
			if(!arr.empty()&&arr.size()!=init.arr.size()) throw std::invalid_argument("The length of the inserted columns is invalid.");
			if constexpr(std::is_same_v<S,T>) if(this==&init) {expand_columns(matrix(init));return;}
			arr.resize(init.arr.size());
			for(std::size_t i=0;i<arr.size();++i)
			{
				arr[i].reserve(arr[i].size()+init.arr[i].size());
				arr[i].insert(arr[i].end(),init.arr[i].begin(),init.arr[i].end());
			}
		}
		void reduce_columns(std::size_t number=1)
		{
			if(!number) return;
			if(arr.empty()||arr.begin()->size()<number) throw std::logic_error("The number of columns to reduce exceeds the existing number of columns.");
			if(arr.begin()->size()==number) {arr.clear();return;}
			for(auto &i:arr) i.erase(i.end()-number,i.end());
		}
		void resize(std::size_t rows_number,std::size_t columns_number)
		{
			if(!rows_number||!columns_number) {arr.clear();return;}
			arr.resize(rows_number);
			for(auto &i:arr) i.resize(columns_number);
		}
		void resize(std::size_t rows_number,std::size_t columns_number,const T &value)
		{
			if(!rows_number||!columns_number) {arr.clear();return;}
			arr.resize(rows_number);
			for(auto &i:arr) i.resize(columns_number,value);
		}
		void shrink_to_fit()
		{
			arr.shrink_to_fit();
			for(auto &i:arr) i.shrink_to_fit();
		}
		matrix <T> submatrix(std::size_t x,std::size_t y,std::size_t xlen,std::size_t ylen) const
		{
			if(!xlen||!ylen) return matrix <T> ();
			if(x>=rows_size()||xlen>rows_size()-x||y>=columns_size()||ylen>columns_size()-y) throw std::invalid_argument("The range for the submatrix to be extracted is invalid.");
			matrix <T> ans;
			ans.arr.reserve(xlen);
			for(std::size_t i=0;i<xlen;++i) ans.arr.emplace_back(arr[i+x].begin()+y,arr[i+x].begin()+y+ylen);
			return ans;
		}
		template <typename S>
		friend bool operator !=(const matrix <S>&,const matrix <S>&);
		matrix <T> &operator +=(const matrix <T> &rhs)
		{
			std::size_t n=rows_size(),m=columns_size();
			if(n!=rhs.rows_size()||m!=rhs.columns_size()) throw std::logic_error("The matrix sizes for matrix addition are invalid.");
			for(std::size_t i=0;i<n;++i)
				for(std::size_t j=0;j<m;++j)
					arr[i][j]+=rhs.arr[i][j];
			return *this;
		}
		matrix <T> &operator -=(const matrix <T> &rhs)
		{
			std::size_t n=rows_size(),m=columns_size();
			if(n!=rhs.rows_size()||m!=rhs.columns_size()) throw std::logic_error("The matrix sizes for matrix subtraction are invalid.");
			for(std::size_t i=0;i<n;++i)
				for(std::size_t j=0;j<m;++j)
					arr[i][j]-=rhs.arr[i][j];
			return *this;
		}
		matrix <T> &operator *=(const T &rhs)
		{
			std::size_t n=rows_size(),m=columns_size();
			for(std::size_t i=0;i<n;++i)
				for(std::size_t j=0;j<m;++j)
					arr[i][j]*=rhs;
			return *this;
		}
		template <typename S>
		friend matrix <S> operator *(const matrix <S>&,const matrix <S>&);
		matrix <T> &operator *=(const matrix <T> &rhs) {return *this=*this*rhs;}
};
template <typename T>
bool operator !=(const matrix <T> &lhs,const matrix <T> &rhs)
{
	std::size_t n=lhs.rows_size(),m=lhs.columns_size();
	if(n!=rhs.rows_size()||m!=rhs.columns_size()) return true;
	for(std::size_t i=0;i<n;++i)
		for(std::size_t j=0;j<m;++j)
			if(lhs.arr[i][j]!=rhs.arr[i][j]) return true;
	return false;
}
template <typename T>
bool operator ==(const matrix <T> &lhs,const matrix <T> &rhs) {return !(lhs!=rhs);}
template <typename T>
matrix <T> operator +(const matrix <T> &lhs,const matrix <T> &rhs) {return matrix(lhs)+=rhs;}
template <typename T>
matrix <T> operator -(const matrix <T> &lhs,const matrix <T> &rhs) {return matrix(lhs)-=rhs;}
template <typename T>
matrix <T> operator *(const matrix <T> &lhs,const T &rhs) {return matrix(lhs)*=rhs;}
template <typename T>
matrix <T> operator *(const T &lhs,const matrix <T> &rhs) {return matrix(rhs)*=lhs;}
template <typename T>
matrix <T> operator *(const matrix <T> &lhs,const matrix <T> &rhs)
{
	std::size_t n=lhs.rows_size(),m=lhs.columns_size(),l=rhs.columns_size();
	if(m!=rhs.rows_size()) throw std::logic_error("The matrix sizes for matrix multiplication are invalid.");
	matrix <T> ans;
	ans.arr.resize(lhs.arr.size());
	for(std::size_t i=0;i<n;++i)
	{
		auto &row=ans.arr[i];
		row.reserve(l);
		for(std::size_t j=0;j<l;++j)
			row.emplace_back(lhs.arr[i][0]*rhs.arr[0][j]);
		for(std::size_t k=1;k<m;++k)
		{
			const auto &value=lhs.arr[i][k];
			if constexpr(std::is_integral_v<T>) if(!value) continue;
			const auto &right=rhs.arr[k];
			std::size_t j=0;
			if constexpr(std::is_arithmetic_v<T>&&!std::is_same_v<T,bool>)
			{
				const T x=value;
				for(;j+4<=l;j+=4)
				{
					row[j]+=x*right[j];
					row[j+1]+=x*right[j+1];
					row[j+2]+=x*right[j+2];
					row[j+3]+=x*right[j+3];
				}
			}
			for(;j<l;++j)
				row[j]+=value*right[j];
		}
	}
	return ans;
}
template <typename T>
matrix <T> transpose(const matrix <T> &src)
{
	std::size_t n=src.rows_size(),m=src.columns_size();
	matrix <T> ans;
	ans.arr.resize(m);
	for(auto &i:ans.arr)
		i.reserve(n);
	for(std::size_t i=0;i<m;++i)
		for(std::size_t j=0;j<n;++j)
			ans.arr[i].emplace_back(src.arr[j][i]);
	return ans;
}
template <typename T>
std::size_t rank(const matrix <T> &src)
{
	if(src.arr.empty()||!src.columns_size()) return 0;
	auto is_equal=[](const T &a,const T &b)
	{
		if constexpr(std::is_floating_point_v<T>) return -floating_eps<a-b&&a-b<floating_eps;
		else return a==b;
	};
	matrix pro=src;
	T zero=pro.arr[0][0];zero-=pro.arr[0][0];
	std::size_t n=pro.arr.size(),m=pro.arr.begin()->size(),ans=0;
	for(std::size_t i=0;i<m;++i)
	{
		std::size_t t=ans;
		while(t<n&&is_equal(pro.arr[t][i],zero)) ++t;
		if(t==n) continue;
		std::size_t s=t;
		while(true)
		{
			do
				s++;
			while(s<n&&is_equal(pro.arr[s][i],zero));
			if(s==n) break;
			while(!is_equal(pro.arr[s][i],zero)&&!is_equal(pro.arr[t][i],zero))
			{
				const T base=pro.arr[t][i]/pro.arr[s][i];
				if(!is_equal(base,zero)) for(std::size_t j=i;j<m;++j) pro.arr[t][j]-=base*pro.arr[s][j];
				std::size_t tmp=t;t=s;s=tmp;
			}
			if(t>s) {std::size_t tmp=t;t=s;s=tmp;}
			if(is_equal(pro.arr[t][i],zero)) t=s;
		}
		if(t!=ans) for(std::size_t j=i+1;j<m;++j) pro.arr[t][j]=pro.arr[ans][j];
		++ans;
	}
	return ans;
}
template <typename T>
matrix <T> inverse(const matrix <T> &src)
{
	if(src.arr.empty()) throw std::invalid_argument("Function \"inverse\" cannot be called on an empty matrix.");
	std::size_t n=src.arr.size();
	if(n!=src.arr.begin()->size()) throw std::invalid_argument("Function \"inverse\" cannot be called on a non-square matrix.");
	auto is_equal=[](const T &a,const T &b)
	{
		if constexpr(std::is_floating_point_v<T>) return -floating_eps<a-b&&a-b<floating_eps;
		else return a==b;
	};
	T zero=src.arr[0][0];zero-=src.arr[0][0];
	T identity=zero;
	for(std::size_t i=0;i<n;++i) if(!is_equal(src.arr[0][i],zero)) {identity=src.arr[0][i]/src.arr[0][i];break;}
	if(is_equal(identity,zero)) throw std::invalid_argument("Function \"inverse\" cannot be called on a non-full-rank matrix.");
	matrix <T> pro;
	pro.resize(n,n,zero);
	for(std::size_t i=0;i<n;++i) pro.arr[i][i]=identity;
	pro.expand_columns(src);
	for(std::size_t i=n-1;~i;--i)
	{
		std::size_t t=i;
		if constexpr(std::is_floating_point_v<T>)
		{
			for(std::size_t j=0;j<i;++j)
				if(std::abs(pro.arr[j][i+n])>std::abs(pro.arr[t][i+n])) t=j;
			if(is_equal(pro.arr[t][i+n],zero)) t=-1;
		}
		else while(~t&&is_equal(pro.arr[t][i+n],zero)) --t;
		if(!~t) throw std::invalid_argument("Function \"inverse\" cannot be called on a non-full-rank matrix.");
		if(t!=i)
		{
			if constexpr(std::is_arithmetic_v<T>) pro.arr[i].swap(pro.arr[t]);
			else for(std::size_t j=0;j<=n+i;++j)
			{
				T tmp=pro.arr[i][j];
				pro.arr[i][j]=pro.arr[t][j];
				pro.arr[t][j]=tmp;
			}
		}
		const T base=pro.arr[i][n+i];
		for(std::size_t j=0;j<n+i;++j) pro.arr[i][j]=pro.arr[i][j]/base;
		for(std::size_t k=0;k<n;++k)
		{
			const T base=pro.arr[k][n+i];
			if(k==i||is_equal(base,zero)) continue;
			auto &row=pro.arr[k],&pivot=pro.arr[i];
			std::size_t j=0;
			if constexpr(std::is_floating_point_v<T>)
				for(;j+4<=n+i;j+=4)
				{
					row[j]-=base*pivot[j];
					row[j+1]-=base*pivot[j+1];
					row[j+2]-=base*pivot[j+2];
					row[j+3]-=base*pivot[j+3];
				}
			for(;j<n+i;++j)
				row[j]-=base*pivot[j];
		}
	}
	pro.reduce_columns(n);
	return pro;
}
template <typename T>
T determinant(const matrix <T> &src)
{
	if(src.arr.empty()) throw std::invalid_argument("Function \"determinant\" cannot be called on an empty matrix.");
	std::size_t n=src.arr.size();
	if(n!=src.arr.begin()->size()) throw std::invalid_argument("Function \"determinant\" cannot be called on a non-square matrix.");
	auto is_equal=[](const T &a,const T &b)
	{
		if constexpr(std::is_floating_point_v<T>) return -floating_eps<a-b&&a-b<floating_eps;
		else return a==b;
	};
	if constexpr(std::is_floating_point_v<T>)
	{
		bool triangular=true;
		for(std::size_t i=1;i<n&&triangular;++i)
			for(std::size_t j=0;j<i;++j)
				if(src.arr[i][j]) {triangular=false;break;}
		if(triangular)
		{
			T product=1;
			for(std::size_t i=0;i<n;++i)
			{
				if(is_equal(src.arr[i][i],T())) return T();
				product*=src.arr[i][i];
			}
			return product;
		}
	}
	matrix pro=src;
	T zero=pro.arr[0][0];zero-=pro.arr[0][0];
	T ans=zero;
	bool power=false;
	if constexpr(std::is_floating_point_v<T>)
	{
		// 浮点消元每列只选一次主元，避免辗转相除放大舍入误差。
		for(std::size_t i=0;i<n;++i)
		{
			std::size_t t=i;
			for(std::size_t k=i+1;k<n;++k)
				if(std::abs(pro.arr[k][i])>std::abs(pro.arr[t][i])) t=k;
			if(is_equal(pro.arr[t][i],zero)) return zero;
			if(t!=i) pro.arr[t].swap(pro.arr[i]),power^=1;
			const auto &pivot=pro.arr[i];
			ans=i?ans*pivot[i]:pivot[i];
			for(std::size_t k=i+1;k<n;++k)
			{
				auto &row=pro.arr[k];
				if(is_equal(row[i],zero)) continue;
				T factor=row[i]/pivot[i];
				for(std::size_t j=i+1;j<n;++j)
					row[j]-=factor*pivot[j];
			}
		}
		return power?-ans:ans;
	}
	for(std::size_t i=0;i<n;++i)
	{
		std::size_t t=i;
		while(t<n&&is_equal(pro.arr[t][i],zero)) ++t;
		if(t==n) return zero;
		std::size_t s=t;
		while(true)
		{
			do
				s++;
			while(s<n&&is_equal(pro.arr[s][i],zero));
			if(s==n) break;
			while(!is_equal(pro.arr[s][i],zero)&&!is_equal(pro.arr[t][i],zero))
			{
				const T base=pro.arr[t][i]/pro.arr[s][i];
				if(!is_equal(base,zero)) for(std::size_t j=i;j<n;++j) pro.arr[t][j]-=base*pro.arr[s][j];
				std::size_t tmp=t;t=s;s=tmp;
			}
			if(t>s) {std::size_t tmp=t;t=s;s=tmp;}
			if(is_equal(pro.arr[t][i],zero)) t=s;
		}
		if(t!=i) {power^=1;for(std::size_t j=i+1;j<n;++j) pro.arr[t][j]=pro.arr[i][j];}
		ans=i?ans*pro.arr[t][i]:pro.arr[t][i]; 
	}
	if(power) {zero-=ans;return zero;}
	else return ans;
}
template <typename T,typename OutputIterator>
OutputIterator charpoly(const matrix <T> &src,OutputIterator res)
{
	if(src.arr.empty()) throw std::invalid_argument("Function \"charpoly\" cannot be called on an empty matrix.");
	std::size_t n=src.arr.size();
	if(n!=src.arr.begin()->size()) throw std::invalid_argument("Function \"charpoly\" cannot be called on a non-square matrix.");
	auto is_equal=[](const T &a,const T &b)
	{
		if constexpr(std::is_floating_point_v<T>) return -floating_eps<a-b&&a-b<floating_eps;
		else return a==b;
	};
	matrix pro=src;
	T zero=pro.arr[0][0];zero-=pro.arr[0][0];
	T identity=zero;
	bool flag=false;
	for(std::size_t i=0;i<n;++i)
	{
		for(std::size_t j=0;j<n;++j)
			if(!is_equal(pro.arr[i][j],zero)) {identity=pro.arr[i][j]/pro.arr[i][j];flag=true;break;}
		if(flag) break;
	}
	if(!flag) throw std::runtime_error("Function \"charpoly\" is unable to extract valid information from the matrix.");
	if constexpr(std::is_floating_point_v<T>)
	{
		bool triangular=true;
		for(std::size_t i=1;i<n&&triangular;++i)
			for(std::size_t j=0;j<i;++j)
				if(pro.arr[i][j]) {triangular=false;break;}
		if(triangular)
		{
			std::vector <T> factors(n+1);
			factors[0]=identity;
			for(std::size_t i=0;i<n;++i)
			{
				for(std::size_t j=i+1;j;--j)
					factors[j]=factors[j-1]-pro.arr[i][i]*factors[j];
				factors[0]=zero-pro.arr[i][i]*factors[0];
			}
			for(auto &x:factors)
				*res++=x;
			return res;
		}
	}
	for(std::size_t i=0;i<n-1;++i)
	{
		std::size_t t=i+1;
		if constexpr(std::is_floating_point_v<T>)
		{
			for(std::size_t j=t+1;j<n;++j)
				if(std::abs(pro.arr[j][i])>std::abs(pro.arr[t][i])) t=j;
			if(is_equal(pro.arr[t][i],zero)) continue;
			if(t!=i+1)
			{
				pro.arr[t].swap(pro.arr[i+1]);
				for(auto &row:pro.arr)
					std::swap(row[t],row[i+1]);
			}
			for(std::size_t j=i+2;j<n;++j)
			{
				if(!pro.arr[j][i]) continue;
				const T factor=pro.arr[j][i]/pro.arr[i+1][i];
				pro.arr[j][i]=zero;
				for(std::size_t k=i+1;k<n;++k)
					pro.arr[j][k]-=factor*pro.arr[i+1][k];
				for(auto &row:pro.arr)
					row[i+1]+=factor*row[j];
			}
			continue;
		}
		while(t<n&&is_equal(pro.arr[t][i],zero)) ++t;
		if(t==n) continue;
		std::size_t s=t;
		while(true)
		{
			do
				s++;
			while(s<n&&is_equal(pro.arr[s][i],zero));
			if(s==n) break;
			while(!is_equal(pro.arr[s][i],zero)&&!is_equal(pro.arr[t][i],zero))
			{
				const T base=pro.arr[t][i]/pro.arr[s][i];
				if(!is_equal(base,zero))
				{
					for(std::size_t j=i;j<n;++j) pro.arr[t][j]-=base*pro.arr[s][j];
					for(std::size_t j=0;j<n;++j) pro.arr[j][s]+=base*pro.arr[j][t];
				}
				std::size_t tmp=t;t=s;s=tmp;
			}
			if(t>s) {std::size_t tmp=t;t=s;s=tmp;}
			if(is_equal(pro.arr[t][i],zero)) t=s;
		}
		if(t!=i+1)
		{
			pro.arr[i+1].swap(pro.arr[t]);
			for(std::size_t j=0;j<n;++j) {T tmp=pro.arr[j][i+1];pro.arr[j][i+1]=pro.arr[j][t];pro.arr[j][t]=tmp;}
		}
	}
	std::vector <std::vector<T>> f(n+1);
	f[0].emplace_back(identity);
	for(std::size_t i=1;i<=n;++i)
	{
		f[i].reserve(i+1);
		f[i].emplace_back(zero);
		f[i].insert(f[i].end(),f[i-1].begin(),f[i-1].end());
		for(std::size_t k=0;k<i;++k) f[i][k]-=pro.arr[i-1][i-1]*f[i-1][k];
		T base=zero;
		for(std::size_t j=1;j<i;++j)
		{
			base=j==1?pro.arr[i-1][i-2]:base*pro.arr[i-j][i-j-1];
			if(base==zero) break;
			if(pro.arr[i-j-1][i-1]==zero) continue;
			T tmp=base*pro.arr[i-j-1][i-1];
			for(std::size_t k=0;k<i-j;++k) f[i][k]-=tmp*f[i-j-1][k];
		}
	}
	for(std::size_t i=0;i<=n;++i) *res++=f[n][i];
	return res;
}
#endif
