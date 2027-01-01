// Headless mirror of miniproj.cpp. Intentionally preserves the GUI's
// current transformation/state semantics; does not link Qt or modify it.
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif
#ifndef BENCH_SOURCE_COMMIT
#define BENCH_SOURCE_COMMIT "unknown"
#endif
#ifndef BENCH_BUILD_TYPE
#define BENCH_BUILD_TYPE "unknown"
#endif
#ifndef BENCH_COMPILER
#define BENCH_COMPILER "unknown"
#endif
#ifndef BENCH_DEFAULT_OUTPUT
#define BENCH_DEFAULT_OUTPUT "benchmarks"
#endif

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
constexpr int warmups = 20, trials = 200;
constexpr double MB = 1'000'000.0;

enum class Op { Blur, Crop, Grayscale, HFlip, VFlip, Saturation, Hue,
                Brightness, Invert, Gradient, Undo, Redo };
struct Operation { Op op; const char* name; const char* parameter; };
const std::vector<Operation> operations{
    {Op::Blur,"Gaussian blur","31 x 31, sigma=0"},
    {Op::Crop,"Center crop","half width, half height"},
    {Op::Grayscale,"Grayscale","BGR -> gray -> RGB"},
    {Op::HFlip,"Horizontal flip","flipCode=1"},
    {Op::VFlip,"Vertical flip","flipCode=0"},
    {Op::Saturation,"HSV saturation","slider=75 (1.5x)"},
    {Op::Hue,"HSV hue","slider=20"},
    {Op::Brightness,"Brightness","slider=25"},
    {Op::Invert,"Invert","bitwise_not"},
    {Op::Gradient,"Gradient","slider=70"},
    {Op::Undo,"Undo","one valid previous state"},
    {Op::Redo,"Redo","one valid next state"}
};
struct State {
    cv::Mat image, preprocessedImage;
    std::stack<cv::Mat> undoStack, redoStack;
    bool isflipped = false, isgrayscaled = false;
    void load(const cv::Mat& src) {
        image = src.clone();
        // Original fresh browse does not initialize preprocessedImage.
        undoStack = {}; redoStack = {};
        undoStack.push(image.clone());
    }
    void saveCurrentState() {
        undoStack.push(preprocessedImage.clone());
        while (!redoStack.empty()) redoStack.pop();
    }
    void undo() {
        if (undoStack.empty()) return;
        if (!preprocessedImage.empty()) redoStack.push(preprocessedImage.clone());
        preprocessedImage = undoStack.top(); undoStack.pop();
        image = preprocessedImage.clone();
    }
    void redo() {
        if (redoStack.empty()) return;
        if (!preprocessedImage.empty()) undoStack.push(preprocessedImage.clone());
        preprocessedImage = redoStack.top(); redoStack.pop();
        image = preprocessedImage.clone();
    }
    void apply(Op op, int brightness = 25) {
        if (op == Op::Undo) { undo(); return; }
        if (op == Op::Redo) { redo(); return; }
        if (image.empty()) return;
        saveCurrentState();
        switch (op) {
        case Op::Blur: {
            int blurValue = 31;
            int kernelSize = (blurValue % 2 == 0) ? blurValue + 1 : blurValue;
            kernelSize = std::max(1, std::min(kernelSize, 31));
            preprocessedImage = image.clone();
            cv::GaussianBlur(preprocessedImage, preprocessedImage, cv::Size(kernelSize,kernelSize), 0);
            break;
        }
        case Op::Crop: {
            int valuex = image.cols / 2, valuey = image.rows / 2;
            cv::Rect region((image.cols-valuex)/2,(image.rows-valuey)/2,valuex,valuey);
            preprocessedImage = image(region).clone();
            break;
        }
        case Op::Grayscale:
            if (isgrayscaled) { preprocessedImage=image.clone(); isgrayscaled=false; }
            else {
                cv::cvtColor(image,preprocessedImage,cv::COLOR_BGR2GRAY);
                cv::cvtColor(preprocessedImage,preprocessedImage,cv::COLOR_GRAY2RGB);
                isgrayscaled=true;
            } break;
        case Op::HFlip: case Op::VFlip:
            if (isflipped) { preprocessedImage=image.clone(); isflipped=false; }
            else { cv::flip(image,preprocessedImage,op==Op::HFlip?1:0); isflipped=true; }
            break;
        case Op::Saturation: case Op::Hue: {
            cv::Mat hsvImage;
            cv::cvtColor(image,hsvImage,cv::COLOR_BGR2HSV);
            std::vector<cv::Mat> hsvChannels; cv::split(hsvImage,hsvChannels);
            if (op==Op::Saturation) hsvChannels[1]=hsvChannels[1]*(75/50.0);
            else hsvChannels[0]+=20;
            cv::merge(hsvChannels,hsvImage);
            cv::cvtColor(hsvImage,preprocessedImage,cv::COLOR_HSV2BGR);
            break;
        }
        case Op::Brightness:
            preprocessedImage=image.clone();
            preprocessedImage.convertTo(preprocessedImage,-1,1,brightness);
            break;
        case Op::Invert:
            cv::bitwise_not(image,preprocessedImage);
            image=preprocessedImage;
            break;
        case Op::Gradient: {
            preprocessedImage=image.clone();
            int gradientValue=std::clamp(70,0,100);
            for(int y=0;y<image.rows;++y) {
                double alpha=static_cast<double>(y)/image.rows*(gradientValue/100.0);
                for(int x=0;x<image.cols;++x) {
                    cv::Vec3b color=image.at<cv::Vec3b>(y,x);
                    preprocessedImage.at<cv::Vec3b>(y,x)=cv::Vec3b(
                        static_cast<uchar>(color[0]*alpha),
                        static_cast<uchar>(color[1]*alpha),
                        static_cast<uchar>(color[2]*alpha));
                }
            }
            break;
        }
        default: throw std::logic_error("Unexpected operation");
        }
    }
};

cv::Mat synthetic(int w,int h) {
    cv::Mat m(h,w,CV_8UC3);
    cv::RNG rng(0x1A6E2026);
    rng.fill(m,cv::RNG::UNIFORM,0,256);
    return m;
}
std::optional<double> rssMB() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc{};
    if(GetProcessMemoryInfo(GetCurrentProcess(),&pmc,sizeof(pmc)))
        return static_cast<double>(pmc.WorkingSetSize)/MB;
#elif defined(__linux__)
    std::ifstream in("/proc/self/status");
    std::string line;
    while(std::getline(in,line)) if(line.rfind("VmRSS:",0)==0) {
        std::istringstream ss(line.substr(6)); double kB;
        if(ss>>kB) return kB*1024/MB;
    }
#endif
    return std::nullopt;
}
std::string cpuName() {
#ifdef __linux__
    std::ifstream in("/proc/cpuinfo"); std::string line;
    while(std::getline(in,line)) if(line.rfind("model name",0)==0) {
        auto pos=line.find(':'); if(pos!=std::string::npos) return line.substr(pos+2);
    }
#endif
    if(const char* cpu=std::getenv("PROCESSOR_IDENTIFIER")) return cpu;
    return "unknown";
}
const char* osName() {
#if defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#elif defined(__APPLE__)
    return "macOS";
#else
    return "unknown";
#endif
}

struct StackStats { size_t entries=0, empty=0, bytes=0; };
StackStats stackStats(std::stack<cv::Mat> s) {
    // Copy only Mat headers (shallow, ref-counted); do not duplicate pixels.
    StackStats out;
    while(!s.empty()) {
        const auto& m=s.top(); ++out.entries;
        if(m.empty()) ++out.empty;
        out.bytes+=m.total()*m.elemSize();
        s.pop();
    }
    return out;
}
struct MemorySample {
    std::string phase; int step;
    StackStats undo,redo;
    std::optional<double> rss;
    bool imageEmpty;
};
MemorySample sample(const State& s,const std::string& phase,int step) {
    auto u=stackStats(s.undoStack),r=stackStats(s.redoStack);
    return {phase,step,u,r,rssMB(),s.image.empty()};
}
std::vector<MemorySample> measureMemory() {
    // Run before latency tests to reduce contamination from benchmark allocations.
    State s; auto src=synthetic(1920,1080); s.load(src);
    std::vector<MemorySample> out;
    out.push_back(sample(s,"loaded",0));
    for(int i=1;i<=25;++i) {
        s.apply(Op::Brightness,i); // varying values, full-resolution states
        out.push_back(sample(s,"edit",i));
    }
    for(int i=1;i<=25;++i) { s.undo(); out.push_back(sample(s,"undo",i)); }
    for(int i=1;i<=25;++i) { s.redo(); out.push_back(sample(s,"redo",i)); }
    // A new edit after undo should discard redo history.
    s.undo(); out.push_back(sample(s,"branch_undo",1));
    s.apply(Op::Brightness,50); out.push_back(sample(s,"branch_edit",1));
    return out;
}
struct Result {
    int w,h; Operation operation;
    std::vector<double> raw;
    double mean,p50,p95,p99,fps;
};
double percentile(const std::vector<double>& sorted,double p) {
    return sorted.at(static_cast<size_t>(std::ceil(p*sorted.size()))-1);
}
Result benchmark(int w,int h,const cv::Mat& source,Operation op) {
    Result r{}; r.w=w; r.h=h; r.operation=op; r.raw.reserve(trials);
    for(int i=0;i<warmups+trials;++i) {
        // Isolated, representative valid edit state; all setup outside timing.
        State state;
        state.image=source.clone();
        state.preprocessedImage=source.clone();
        if(op.op==Op::Undo) state.undoStack.push(source.clone());
        if(op.op==Op::Redo) state.redoStack.push(source.clone());
        auto start=Clock::now();
        state.apply(op.op);
        auto finish=Clock::now();
        if(i>=warmups)
            r.raw.push_back(std::chrono::duration<double,std::milli>(finish-start).count());
        int expectedW=op.op==Op::Crop?w/2:w, expectedH=op.op==Op::Crop?h/2:h;
        if(state.preprocessedImage.empty() || state.preprocessedImage.cols!=expectedW ||
           state.preprocessedImage.rows!=expectedH || state.preprocessedImage.type()!=CV_8UC3)
            throw std::runtime_error(std::string("Invalid output: ")+op.name);
    }
    auto sorted=r.raw; std::sort(sorted.begin(),sorted.end());
    r.mean=std::accumulate(sorted.begin(),sorted.end(),0.0)/sorted.size();
    r.p50=percentile(sorted,0.50); r.p95=percentile(sorted,0.95); r.p99=percentile(sorted,0.99);
    r.fps=1000.0/r.mean;
    return r;
}

std::string jsonString(const std::string& s) {
    std::ostringstream out; out<<'"';
    for(unsigned char c:s) {
        if(c=='"'||c=='\\') out<<'\\'<<c;
        else if(c=='\n') out<<"\\n";
        else if(c=='\r') out<<"\\r";
        else if(c=='\t') out<<"\\t";
        else if(c<32) out<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<static_cast<int>(c)<<std::dec;
        else out<<c;
    }
    out<<'"'; return out.str();
}
void optJson(std::ostream& out,std::optional<double> v) {
    if(v) out<<*v; else out<<"null";
}
void statsJson(std::ostream& out,const StackStats& s) {
    out<<"{\"entries\":"<<s.entries<<",\"empty_entries\":"<<s.empty
       <<",\"pixel_bytes\":"<<s.bytes<<",\"pixel_MB\":"<<s.bytes/MB<<"}";
}
size_t bytes(const MemorySample& m) { return m.undo.bytes+m.redo.bytes; }
std::optional<double> deltaRSS(const MemorySample& m,const MemorySample& base) {
    if(m.rss&&base.rss) return *m.rss-*base.rss;
    return std::nullopt;
}
void writeJSON(const fs::path& file,const std::vector<Result>& results,const std::vector<MemorySample>& mem) {
    std::ofstream o(file); o.exceptions(std::ios::failbit|std::ios::badbit);
    o<<std::fixed<<std::setprecision(6);
    o<<"{\n  \"metadata\":{\"source_commit\":"<<jsonString(BENCH_SOURCE_COMMIT)
     <<",\"os\":"<<jsonString(osName())<<",\"cpu\":"<<jsonString(cpuName())
     <<",\"compiler\":"<<jsonString(BENCH_COMPILER)<<",\"build_type\":"<<jsonString(BENCH_BUILD_TYPE)
     <<",\"opencv\":"<<jsonString(CV_VERSION)<<",\"opencv_threads\":"<<cv::getNumThreads()
     <<",\"opencl_used\":false,\"seed\":\"0x1A6E2026\",\"image_type\":\"CV_8UC3 BGR\""
     <<",\"warmups\":"<<warmups<<",\"trials_per_operation\":"<<trials
     <<",\"percentile_method\":\"nearest rank\",\"fps_definition\":\"1000 / mean_ms\""
     <<",\"scope\":\"Original CPU transform and history logic mirrored; excludes Qt, image IO, setup and cleanup\"},\n";
    o<<"  \"latency\":[\n";
    for(size_t i=0;i<results.size();++i) {
        const auto& r=results[i];
        o<<"    {\"width\":"<<r.w<<",\"height\":"<<r.h<<",\"operation\":"<<jsonString(r.operation.name)
         <<",\"parameters\":"<<jsonString(r.operation.parameter)<<",\"mean_ms\":"<<r.mean
         <<",\"p50_ms\":"<<r.p50<<",\"p95_ms\":"<<r.p95<<",\"p99_ms\":"<<r.p99
         <<",\"effective_fps\":"<<r.fps<<",\"raw_ms\":[";
        for(size_t j=0;j<r.raw.size();++j) { if(j) o<<','; o<<r.raw[j]; }
        o<<"]}"<<(i+1<results.size()?",":"")<<"\n";
    }
    o<<"  ],\n  \"memory\":{\"width\":1920,\"height\":1080,\"operations\":25,\"unit\":\"MB (decimal, 1000000 bytes)\","
      "\"method\":\"Pixel payload of stack entries; RSS is whole process and allocator dependent\",\"samples\":[\n";
    for(size_t i=0;i<mem.size();++i) {
        const auto& m=mem[i];
        o<<"    {\"phase\":"<<jsonString(m.phase)<<",\"step\":"<<m.step<<",\"undo\":";
        statsJson(o,m.undo); o<<",\"redo\":"; statsJson(o,m.redo);
        o<<",\"stack_total_MB\":"<<bytes(m)/MB
         <<",\"stack_growth_MB\":"<<(static_cast<double>(bytes(m))-bytes(mem.front()))/MB
         <<",\"rss_MB\":"; optJson(o,m.rss); o<<",\"rss_growth_MB\":"; optJson(o,deltaRSS(m,mem.front()));
        o<<",\"image_empty\":"<<(m.imageEmpty?"true":"false")<<"}"<<(i+1<mem.size()?",":"")<<"\n";
    }
    o<<"  ]}\n}\n";
}
void writeMarkdown(const fs::path& file,const std::vector<Result>& results,const std::vector<MemorySample>& mem) {
    std::ofstream o(file); o.exceptions(std::ios::failbit|std::ios::badbit);
    o<<std::fixed<<std::setprecision(3);
    o<<"# Image Voyager — standalone CPU pipeline benchmark\n\n"
     <<"- Source commit: `"<<BENCH_SOURCE_COMMIT<<"` (GUI source mirrored, not modified)\n"
     <<"- "<<osName()<<"; "<<cpuName()<<"; "<<BENCH_COMPILER<<"; "<<BENCH_BUILD_TYPE<<"\n"
     <<"- OpenCV "<<CV_VERSION<<"; "<<cv::getNumThreads()<<" OpenCV threads; CPU Mat operations\n"
     <<"- "<<warmups<<" warmups + "<<trials<<" timed trials per operation and resolution; seed `0x1A6E2026`.\n"
     <<"- Steady clock; nearest-rank percentiles; effective FPS = 1000 / mean latency (serial throughput, not GUI frame rate).\n"
     <<"- Includes history clone and core transformation; excludes Qt, event latency, disk I/O, source preparation, and state destruction.\n"
     <<"- Each timed call begins with a valid independent image and previous snapshot; undo/redo start with a valid populated stack.\n\n";
    for(int width:{1280,1920,3840}) {
        const auto first=std::find_if(results.begin(),results.end(),[&](auto& r){return r.w==width;});
        o<<"## "<<width<<" x "<<first->h<<"\n\n| Operation | Parameters | Mean ms | P50 ms | P95 ms | P99 ms | Effective FPS |\n"
         <<"|---|---|---:|---:|---:|---:|---:|\n";
        for(const auto& r:results) if(r.w==width)
            o<<"| "<<r.operation.name<<" | "<<r.operation.parameter<<" | "<<r.mean<<" | "<<r.p50<<" | "<<r.p95<<" | "<<r.p99<<" | "<<r.fps<<" |\n";
        o<<"\n";
    }
    o<<"## Undo/redo memory (1080p)\n\n"
     <<"25 consecutive brightness operations (values 1–25), then 25 undo, 25 redo, and a branch edit. "
       "Stack pixel payload is exact (MB = 1,000,000 bytes); excludes container/header/allocator overhead and active image buffers. "
       "RSS is whole-process working set, not stack-only memory; allocator reuse may prevent RSS dropping. Baseline is immediately after fresh load. "
       "All 78 samples are in results.json.\n\n"
     <<"| Phase | Step | Undo entries | Redo entries | Empty entries | Undo MB | Redo MB | Total MB | Growth MB | RSS MB | RSS growth MB | Empty current image |\n"
     <<"|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|\n";
    for(const auto& m:mem) {
        if(m.phase!="loaded"&&m.phase!="branch_undo"&&m.phase!="branch_edit"&&m.step!=1&&m.step%5!=0) continue;
        o<<"| "<<m.phase<<" | "<<m.step<<" | "<<m.undo.entries<<" | "<<m.redo.entries<<" | "<<m.undo.empty+m.redo.empty
         <<" | "<<m.undo.bytes/MB<<" | "<<m.redo.bytes/MB<<" | "<<bytes(m)/MB
         <<" | "<<(static_cast<double>(bytes(m))-bytes(mem.front()))/MB<<" | ";
        if(m.rss) o<<*m.rss; else o<<"N/A"; o<<" | ";
        if(auto d=deltaRSS(m,mem.front())) o<<*d; else o<<"N/A";
        o<<" | "<<(m.imageEmpty?"yes":"no")<<" |\n";
    }
    o<<"\n## Source audit / interpretation\n\n"
       "- Ten transformation handlers plus undo/redo are mirrored from miniproj.cpp; inversion has no matching GUI button. "
       "Load/save/metadata and Qt preview are excluded.\n"
       "- The original browse handler pushes the base image but does not initialize preprocessedImage. "
       "The first edit therefore pushes an empty snapshot; undo can restore an empty image. "
       "The memory trace intentionally retains this bug.\n"
       "- Most operations use the base image, not the preceding result; filters are not fully composable. "
       "The horizontal and vertical flip share one flag; flags are not stored in history. "
       "No history cap exists. HSV hue uses the original saturating addition rather than circular wrap.\n"
       "- These are sandbox CPU measurements, not end-to-end GUI latency or results on the original Windows laptop. "
       "High percentiles and FPS are workload/environment specific.\n";
}
int main(int argc,char** argv) {
    try {
        const fs::path output=argc>1?fs::path(argv[1]):fs::path(BENCH_DEFAULT_OUTPUT);
        fs::create_directories(output);
        auto mem=measureMemory();
        if(mem.size()!=78 || !mem.at(50).imageEmpty || mem.back().redo.entries!=0)
            throw std::runtime_error("Unexpected history trace");
        std::cout<<"Memory trace done ("<<mem.size()<<" samples). OpenCV "<<CV_VERSION
                 <<", threads "<<cv::getNumThreads()<<std::endl;
        std::vector<Result> results;
        for(auto sz:{cv::Size(1280,720),cv::Size(1920,1080),cv::Size(3840,2160)}) {
            auto src=synthetic(sz.width,sz.height);
            for(const auto& op:operations) {
                results.push_back(benchmark(sz.width,sz.height,src,op));
                const auto& r=results.back();
                std::cout<<r.w<<"x"<<r.h<<" "<<op.name<<" P95="<<r.p95<<" ms"<<std::endl;
            }
        }
        writeJSON(output/"results.json",results,mem);
        writeMarkdown(output/"RESULTS.md",results,mem);
        std::cout<<"Results saved to "<<output<<std::endl;
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
