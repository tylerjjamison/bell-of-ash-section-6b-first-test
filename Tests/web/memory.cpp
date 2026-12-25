#include "play.cpp"
int main(){ Journey(0,0,0,0,0,0,0,0); Start(0,3,1,0,-1,3,0,7,1); puts("start"); for(int I=0;I<300;++I){Input(1,0,0,0,0,I%40?0:1,1920,0);Frame(.0166f,1.7f,1);} puts("frames"); for(int W:{0,1,2,300,301,302,303,304,203,100,101,119}){printf("shape %d\n",W);fflush(stdout);MakeShape(W,1);ShapeDone();} puts("fine"); }
