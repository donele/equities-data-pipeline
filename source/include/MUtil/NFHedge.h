#ifndef __NFHedge__
#define __NFHedge__

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC NFHedge {
public:
	NFHedge(){}

	//void beginDay(int idate);


private:



};

#endif