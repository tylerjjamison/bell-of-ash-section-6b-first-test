#pragma once
// Just enough of Unreal's types to run the drawing code in film.cpp
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <fstream>
#include <sstream>
#define TEXT(x) x
#define UE_PI 3.14159265f
#define UE_TWO_PI 6.2831853f
#define UE_HALF_PI 1.5707963f
using TCHAR=char; using int32=int; using uint8=unsigned char;
struct FVector{double X=0,Y=0,Z=0;FVector(){}FVector(double a,double b,double c):X(a),Y(b),Z(c){} static const FVector ZeroVector;
 FVector operator+(FVector o)const{return{X+o.X,Y+o.Y,Z+o.Z};}FVector operator-(FVector o)const{return{X-o.X,Y-o.Y,Z-o.Z};}FVector operator*(double k)const{return{X*k,Y*k,Z*k};}FVector operator/(double k)const{return{X/k,Y/k,Z/k};}FVector operator-()const{return{-X,-Y,-Z};}FVector&operator+=(FVector o){return*this=*this+o;}double Size()const{return std::sqrt(X*X+Y*Y+Z*Z);}};
inline const FVector FVector::ZeroVector; inline FVector operator*(double k,FVector v){return v*k;}
struct FVector2D{double X,Y;FVector2D(double a,double b):X(a),Y(b){}double Size()const{return std::sqrt(X*X+Y*Y);}};
struct FVector4{double X,Y,Z,W;FVector4(double a=0,double b=0,double c=0,double d=0):X(a),Y(b),Z(c),W(d){}};
struct FRotator{double Pitch,Yaw,Roll;FRotator(double p,double y,double r):Pitch(p),Yaw(y),Roll(r){}};
struct FLinearColor{float R=0,G=0,B=0,A=1;FLinearColor(){}FLinearColor(float r,float g,float b,float a=1):R(r),G(g),B(b),A(a){}static const FLinearColor White;bool operator==(const FLinearColor&o)const{return R==o.R&&G==o.G&&B==o.B&&A==o.A;}
 FLinearColor operator+(FLinearColor o)const{return{R+o.R,G+o.G,B+o.B,A+o.A};}FLinearColor operator-(FLinearColor o)const{return{R-o.R,G-o.G,B-o.B,A-o.A};}FLinearColor operator*(float k)const{return{R*k,G*k,B*k,A*k};}};
inline const FLinearColor FLinearColor::White{1,1,1,1};
struct FMath{static float CeilToFloat(float x){return std::ceil(x);}static inline unsigned S=12345;static float FRand(){S=S*1664525u+1013904223u;return float(S>>8)/16777216.f;}static float FRandRange(float a,float b){return a+(b-a)*FRand();}
 static FVector VRand(){for(;;){double x=FRand()*2-1,y=FRand()*2-1,z=FRand()*2-1,l=x*x+y*y+z*z;if(l<1&&l>1e-4){l=std::sqrt(l);return{x/l,y/l,z/l};}}}
 static float Frac(double x){return float(x-std::floor(x));}static float Pow(double x,double y){return float(std::pow(x,y));}static float Sin(double x){return float(std::sin(x));}static float Cos(double x){return float(std::cos(x));}static float Asin(double x){return float(std::asin(x));}static float Atan2(double y,double x){return float(std::atan2(y,x));}static float Exp(double x){return float(std::exp(x));}static float Sqrt(double x){return float(std::sqrt(x));}static float Fmod(double a,double b){return float(std::fmod(a,b));}static float Abs(double a){return float(std::fabs(a));}
 template<class T>static T Max(T a,T b){return a>b?a:b;}template<class T>static T Min(T a,T b){return a<b?a:b;}template<class T>static T Clamp(T v,T a,T b){return v<a?a:v>b?b:v;}
 static double Max(double a,double b){return a>b?a:b;} static double Min(double a,double b){return a<b?a:b;}
 template<class T>static T Lerp(T a,T b,double k){return a+(b-a)*k;}static float Lerp(float a,float b,float k){return a+(b-a)*k;}
 static float RadiansToDegrees(double x){return float(x*57.29577951);}static float DegreesToRadians(double x){return float(x/57.29577951);}static int FloorToInt32(float x){return int(std::floor(x));}static int RoundToInt32(double x){return int(std::lround(x));}};
struct FRandomStream{mutable unsigned S;FRandomStream(int s):S(unsigned(s)){}float FRand()const{S=S*196314165u+907633515u;return float(S>>8)/16777216.f;}};
template<class T>struct TArray{std::vector<T> V;int Num()const{return int(V.size());}void Add(T x){V.push_back(std::move(x));}void RemoveAt(int i){V.erase(V.begin()+i);}void Reset(){V.clear();}T&operator[](int i){return V[size_t(i)];}const T&operator[](int i)const{return V[size_t(i)];}auto begin(){return V.begin();}auto end(){return V.end();}};
struct FString{std::string S;bool operator==(const char*c)const{return S==c;}FString(){}FString(const char*c):S(c){}FString(std::string c):S(c){}const char*operator*()const{return S.c_str();}bool IsEmpty()const{return S.empty();}static FString Printf(const char*f,...){char b[600];va_list a;va_start(a,f);vsnprintf(b,600,f,a);va_end(a);return FString(b);}};
struct FName{std::string S;FName(){}FName(const char*c):S(c){}bool operator==(const char*c)const{return S==c;}FString ToString()const{return FString(S);}};
#define TCHAR_TO_UTF8(x) (x)
#define UTF8_TO_TCHAR(x) (x)
#include "EvoScene.h"
enum class EEvoSound : uint8 { Whack, Clang, Bell, Stone, Wet, Bone, Bronze, Cloth, Steel, Wood, Flood };
#include "BoaTesters.h"
