// GPL-3.0-or-later. Explicit instrumentation canary; negative modes intentionally fail.
#include <climits>
#include <string>
int main(int argc,char** argv){
    const std::string mode=argc>1?argv[1]:"ok";
    if(mode=="ub"){volatile int n=INT_MAX;return n+1;}
    if(mode=="leak"){volatile int* p=new int[100];*p=17;return 0;}
    int* p=new int[4]{0,1,2,3};volatile int i=mode=="overflow"?5:1;
    const int value=p[i];delete[] p;return value==1?0:1;
}
