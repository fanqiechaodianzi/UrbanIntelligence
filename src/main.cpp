// 成员5：程序入口
#include "App.h"
#include "RequestIO.h"
#include "Session.h"
#include "LocalServer.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc,char* argv[]) {
    using namespace weekend;
    if (argc<3 || argc>4) {
        std::cerr<<"WeekendExplorer <CSV> <request.json | - | --session | --serve [port]>\n";
        return 1;
    }
    POIRepository repo;
    try {
        repo.loadCSV(argv[1]);
        if(repo.all().empty()) throw std::runtime_error("地点数据为空。");
        AvlSpatialIndex tree(repo.all());
        const std::string mode=argv[2];
        if(argc==4 && mode!="--serve") throw std::invalid_argument("多余的命令行参数。");
        if(mode=="--serve") {
            std::size_t used=0;
            std::string number=argc==4 ? argv[3] : "8787";
            const int port=std::stoi(number,&used);
            if(used!=number.size() || port<1 || port>65535) throw std::invalid_argument("端口无效。");
            serveLocal(repo,tree,static_cast<unsigned short>(port));
        } else if(mode=="--session") {
            ItineraryEditor editor(repo,tree);
            std::string line;
            while(std::getline(std::cin,line))
                std::cout<<executeCommand(editor,line)<<std::endl;
        } else {
            // 只有标准输出写结果，方便重定向到 JSON 文件。
            std::ifstream file;
            if(mode!="-") {
                file.open(mode);
                if(!file) throw std::runtime_error("无法打开请求文件。");
            }
            TravelSettings travel;
            auto request=readRequestJson(mode=="-" ? std::cin : file,travel);
            TravelModeScope scope(travel);
            auto result=runPlanning(request,repo,tree);
            writeResultJson(std::cout,result,repo);
            return result.success ? 0 : 2;
        }
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<e.what()<<'\n';
        PlanResult error;
        error.warnings.push_back(e.what());
        writeResultJson(std::cout,error,repo);
        return 1;
    }
}
