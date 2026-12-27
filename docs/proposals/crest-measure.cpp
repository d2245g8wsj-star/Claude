#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "PluginProcessor.h"
#include <iostream>
#include <map>
#include <set>
#include <chrono>
using namespace crest; using Set=std::map<const char*,float>;
constexpr double PI=3.141592653589793;
struct Run { std::vector<double> l,r; double ms=0; int lat=0; };
template<class F> Run run(Set s,F sig,int N,double fs=48000,int settle=32768,std::function<void(CrestProcessor&,int)> hook={}){
  CrestProcessor p; p.setPlayConfigDetails(2,2,fs,256);
  Set d{{pid::os,2},{pid::mode,1},{pid::knee,0},{pid::adapt,0},{pid::bias,0},{pid::colour,0},{pid::sidechain,15},{pid::mix,100},{pid::word,0},{pid::dither,1},{pid::input,0},{pid::ceiling,0},{pid::output,0},{pid::harmonics,0},{pid::series,0},{pid::tpSafe,0},{pid::link,1}};
  for(auto&[k,v]:s)d[k]=v; for(auto&[k,v]:d){auto*q=p.apvts.getParameter(k);q->setValueNotifyingHost(q->convertTo0to1(v));}
  p.prepareToPlay(fs,256); juce::MidiBuffer m; Run o; auto t=std::chrono::steady_clock::now();
  for(int i=0;i<settle+N;i+=256){ if(hook)hook(p,i-settle); juce::AudioBuffer<float> b(2,256); for(int n=0;n<256;++n){auto v=sig(i+n);b.setSample(0,n,(float)v);b.setSample(1,n,(float)v);} p.processBlock(b,m); if(i>=settle)for(int n=0;n<256;++n){o.l.push_back(b.getSample(0,n));o.r.push_back(b.getSample(1,n));}}
  o.ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count(); o.lat=p.getLatencySamples(); return o;}
std::vector<double> spec(const std::vector<double>&x){int N=(int)x.size(),o=(int)std::log2(N);juce::dsp::FFT f(o);std::vector<float>b(2*N);for(int i=0;i<N;++i)b[i]=(float)x[i];f.performFrequencyOnlyForwardTransform(b.data());std::vector<double>m(N/2);for(int i=0;i<N/2;++i)m[i]=b[i]*2.0/N;return m;}
double db(double x){return 20*std::log10(std::max(x,1e-12));}
double tp(const std::vector<double>&x){ // 16x, 64 tap, independent of the plugin
  static std::vector<std::vector<double>> h; if(h.empty())for(int p=0;p<16;++p){std::vector<double>r;double s=0;for(int k=0;k<64;++k){double t=k-31-p/16.0,w=.5+.5*std::cos(PI*t/32.5),v=(std::abs(t)<1e-9?1:std::sin(PI*t)/(PI*t))*w;r.push_back(v);s+=v;}for(auto&v:r)v/=s;h.push_back(r);}
  double m=0;for(size_t n=64;n+1<x.size();++n)for(auto&r:h){double s=0;for(int k=0;k<64;++k)s+=r[k]*x[n-63+k];m=std::max(m,std::abs(s));}return m;}
int main(){ juce::ScopedJuceInitialiser_GUI g; const int N=16384; auto sine=[&](int bin,double a,double ph=0){return [=](int n){return a*std::sin(2*PI*bin*(double)n/N+ph);};};
 auto harm=[&](const std::vector<double>&m,int bin,int k){return db(m[bin*k])-db(m[bin]);};
 std::cout<<"1 BIAS, 220 Hz +6 dB, bias 60, hard corner: H2/H3 dBc\n"; for(int link:{0,1}){auto m=spec(run({{pid::bias,60},{pid::knee,6},{pid::link,(float)link}},sine(75,2),N).l);std::cout<<"  link "<<link<<"  H2 "<<harm(m,75,2)<<"  H3 "<<harm(m,75,3)<<"\n";}
 std::cout<<"2 WORD: smallest step, and noise 1k band / 18k band with silence-level sine\n"; for(int w:{1,2,3}){auto o=run({{pid::word,(float)w},{pid::dither,0},{pid::os,0}},sine(75,.01),N).l;std::set<double>v(o.begin(),o.end());double st=1;double pr=-9;for(double x:v){if(pr>-9)st=std::min(st,x-pr);pr=x;}std::cout<<"  word "<<(w==1?24:w==2?20:16)<<" step 2^"<<std::log2(st)<<" -> "<<1-std::log2(st)<<" bit\n";}
 for(int d:{1,2}){auto m=spec(run({{pid::word,3},{pid::dither,(float)d},{pid::os,0}},[](int){return 0.0;},N).l);auto band=[&](double a,double b){double s=0;for(int i=int(a/48000*N);i<b/48000*N;++i)s+=m[i]*m[i]/2;return 10*std::log10(s);};std::cout<<"  16 bit "<<(d==1?"TPDF  ":"SHAPED")<<" 20-4k "<<band(20,4000)<<"  4-16k "<<band(4000,16000)<<"  16-24k "<<band(16000,24000)<<" dBFS\n";}
 std::cout<<"3 ALIASING, 5 kHz +6 dB hard clip: sum of all that is no harmonic, below 20k, dBc\n"; for(int tps:{0,1}){std::cout<<"  tpsafe "<<tps<<":";for(int os=0;os<5;++os){int b=1709;auto m=spec(run({{pid::os,(float)os},{pid::tpSafe,(float)tps}},sine(b,2),N).l);double s=0;for(int i=8;i<int(20000./48000*N);++i)if(i%b)s+=m[i]*m[i];std::cout<<"  "<<(1<<os)<<"x "<<10*std::log10(s)-db(m[b]);}std::cout<<"\n";}
 std::cout<<"4 TRUE PEAK over a -1 ceiling, drums+noise +6 dB\n"; juce::Random rn(5);std::vector<double>sg(70000);double lp=0;for(size_t i=0;i<sg.size();++i){double t=std::fmod(i/48000.0,.25);lp+=.6*((rn.nextFloat()*2-1)-lp);sg[i]=.9*std::exp(-t*12)*std::sin(2*PI*(55*t+6*(1-std::exp(-t*40))))+.8*std::exp(-t*30)*lp+.25*lp;}
 for(int tps:{0,1}){std::cout<<"  tpsafe "<<tps<<":";for(int os=0;os<5;++os){auto o=run({{pid::os,(float)os},{pid::tpSafe,(float)tps},{pid::ceiling,-1},{pid::input,6}},[&](int n){return sg[(size_t)n];},N,48000,16384).l;double sp=0;for(double v:o)sp=std::max(sp,std::abs(v));std::cout<<"  "<<(1<<os)<<"x sample "<<db(sp)+1<<" true "<<db(tp(o))+1;}std::cout<<"\n";}
 std::cout<<"5 BELOW THE CEILING at the defaults (colour 35, harm 25): 1 kHz\n"; for(double a:{-18.,-12.,-6.}){auto m=spec(run({{pid::colour,35},{pid::harmonics,25},{pid::knee,6},{pid::adapt,25},{pid::mode,0},{pid::ceiling,-.3f},{pid::tpSafe,1}},sine(341,juce::Decibels::decibelsToGain(a)),N).l);std::cout<<"  "<<a<<" dBFS: gain "<<db(m[341])-a<<" H2 "<<harm(m,341,2)<<" H3 "<<harm(m,341,3)<<"\n";}
 {for(int os:{0,2,4}){auto m=spec(run({{pid::colour,35},{pid::os,(float)os}},sine(6144,.01),N).l);std::cout<<"  18 kHz, colour 35, "<<(1<<os)<<"x: "<<db(m[6144])+40<<" dB\n";}}
 std::cout<<"6 MOVING A KNOB: largest jump in the residual (60 Hz sine -> dB re full scale)\n"; for(auto pr:{std::tuple{pid::bias,0.f,80.f},std::tuple{pid::knee,0.f,12.f},std::tuple{pid::colour,0.f,100.f},std::tuple{pid::mode,0.f,3.f},std::tuple{pid::os,2.f,3.f},std::tuple{pid::bypass,0.f,1.f}}){auto [id,a,b]=pr;const char*i2=id;float bb=b;auto f=[&](bool mv){return run({{id,a},{pid::knee,6},{pid::link,0}},sine(20,1.4),N,48000,32768,[&,mv](CrestProcessor&p,int n){if(mv&&n==8192){auto*q=p.apvts.getParameter(i2);q->setValueNotifyingHost(q->convertTo0to1(bb));}}).l;};auto x=f(true);double j=0;for(size_t n=2;n<x.size();++n)j=std::max(j,std::abs(x[n]-2*x[n-1]+x[n-2]));auto y=f(false);double k=0;for(size_t n=2;n<y.size();++n)k=std::max(k,std::abs(y[n]-2*y[n-1]+y[n-2]));std::cout<<"  "<<id<<" "<<db(j)<<" (steady "<<db(k)<<")\n";}
 std::cout<<"7 COST, % of real time at 48k:"; for(int os=0;os<5;++os){auto r=run({{pid::os,(float)os},{pid::colour,35},{pid::harmonics,25},{pid::adapt,25},{pid::knee,6}},sine(75,1.5),N*4);std::cout<<"  "<<(1<<os)<<"x "<<r.ms/((N*4+32768)/48.0)*100<<" lat "<<r.lat;}
 std::cout<<"\n8 IMD 60 Hz + 7 kHz 4:1, +4 dB, knee 12: sidebands dBc by adapt\n"; for(float ad:{0.f,25.f,100.f}){int a=20,b=2389;auto m=spec(run({{pid::knee,12},{pid::adapt,ad},{pid::mode,2}},[&](int n){return 1.25*std::sin(2*PI*a*n/N)+.31*std::sin(2*PI*b*(double)n/N);},N).l);double s=0;for(int k=-6;k<=6;++k)if(k)s+=m[b+k*a]*m[b+k*a];double o=0;for(int i=8;i<400;++i)if(i%a)o+=m[i]*m[i];std::cout<<"  adapt "<<ad<<": "<<10*std::log10(s)-db(m[b])<<"\n";}
}
