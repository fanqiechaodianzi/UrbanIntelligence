//成员五负责-声明本地网页接口
#pragma once
#include "App.h"
namespace weekend {
void serveLocal(const POIRepository& repo,const AvlSpatialIndex& tree,unsigned short port);
}
