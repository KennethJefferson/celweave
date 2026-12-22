#pragma once
#include "model.h"
#include <atomic>
namespace cw {
enum class Task { Text, Ref, Directions, Inpaint, Motion, Fit, Inbetween, Video, Pixels };
struct Request {
    Task kind=Task::Text;
    Name prompt, checkpoint;
    int port=8188;
    int seed=431;
    Path source;
    int layer=0,clip=0,frame=0,dir=0;
};
struct Operation {
    std::atomic<bool> stop{false};
    std::atomic<int> done{0},total{1};
};
Image pixelize(const Image& im,int w,int h,bool quantize=true);
Project runAssist(Project p,const Request& request,Operation& progress);
void fitOutfit(Project& p,int layer,int m,int f,int d);
}
