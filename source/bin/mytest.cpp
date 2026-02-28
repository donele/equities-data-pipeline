#include <cstdio>
#include <chrono>
#include <vector>
#include <iostream>
#include <algorithm>
using namespace std;

class TestClass {
	public:
		TestClass(int n);
		int& val(int i);
		void print();
	private:
		vector<int> v;
};

TestClass::TestClass(int n)
{
	v = vector<int>(n);
}

int& TestClass::val(int i)
{
	return v[i];
}

void TestClass::print()
{
	for_each(begin(v), end(v), [](int i) {cout << i << "\t";});
}

int main() {

	TestClass t(10);
	t.val(0) = 9;
	t.print();

	return 0;
}
